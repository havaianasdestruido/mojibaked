#include "mojibaked.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct mojibaked_buf {
    char *data;
    size_t len;
    size_t cap;
} mojibaked_buf;

static int mojibaked_reserve(mojibaked_buf *b, size_t extra)
{
    size_t need;
    size_t cap;
    char *p;

    if (extra > (size_t)-1 - b->len - 1)
        return 0;
    need = b->len + extra + 1;
    if (need <= b->cap)
        return 1;

    cap = b->cap ? b->cap : 32;
    while (cap < need) {
        if (cap > (size_t)-1 / 2) {
            cap = need;
            break;
        }
        cap *= 2;
    }

    p = (char *)realloc(b->data, cap);
    if (!p)
        return 0;
    b->data = p;
    b->cap = cap;
    return 1;
}

static int mojibaked_append(mojibaked_buf *b, const char *s, size_t n)
{
    if (!mojibaked_reserve(b, n))
        return 0;
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
    return 1;
}

static int utf8_decode_one(const unsigned char *s, size_t n,
                           uint32_t *cp, size_t *used)
{
    unsigned char a;

    if (!n)
        return 0;
    a = s[0];

    if (a <= 0x7f) {
        *cp = a;
        *used = 1;
        return 1;
    }

    if (a >= 0xc2 && a <= 0xdf && n >= 2 &&
        (s[1] & 0xc0) == 0x80) {
        *cp = ((uint32_t)(a & 0x1f) << 6) | (uint32_t)(s[1] & 0x3f);
        *used = 2;
        return 1;
    }

    if (a >= 0xe0 && a <= 0xef && n >= 3 &&
        (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80) {
        if ((a == 0xe0 && s[1] < 0xa0) ||
            (a == 0xed && s[1] >= 0xa0))
            return 0;
        *cp = ((uint32_t)(a & 0x0f) << 12) |
              ((uint32_t)(s[1] & 0x3f) << 6) |
              (uint32_t)(s[2] & 0x3f);
        *used = 3;
        return 1;
    }

    if (a >= 0xf0 && a <= 0xf4 && n >= 4 &&
        (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80 &&
        (s[3] & 0xc0) == 0x80) {
        if ((a == 0xf0 && s[1] < 0x90) ||
            (a == 0xf4 && s[1] >= 0x90))
            return 0;
        *cp = ((uint32_t)(a & 0x07) << 18) |
              ((uint32_t)(s[1] & 0x3f) << 12) |
              ((uint32_t)(s[2] & 0x3f) << 6) |
              (uint32_t)(s[3] & 0x3f);
        *used = 4;
        return 1;
    }

    return 0;
}

static size_t utf8_encode(uint32_t cp, char out[4])
{
    if (cp <= 0x7f) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp <= 0x7ff) {
        out[0] = (char)(0xc0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3f));
        return 2;
    }
    if (cp <= 0xffff) {
        out[0] = (char)(0xe0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3f));
        out[2] = (char)(0x80 | (cp & 0x3f));
        return 3;
    }
    out[0] = (char)(0xf0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3f));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3f));
    out[3] = (char)(0x80 | (cp & 0x3f));
    return 4;
}

/* Map bytes produced by decoding UTF-8 as Windows-1252 back to Unicode. */
/* Convert UTF-8 code points to their Windows-1252 byte interpretation. */
static int mojibake_to_bytes(const char *src, mojibaked_buf *bytes)
{
    const unsigned char *p = (const unsigned char *)src;
    size_t left = strlen(src);

    while (left) {
        uint32_t cp;
        size_t used;
        unsigned char c;

        if (!utf8_decode_one(p, left, &cp, &used))
            return 0;

        if (cp <= 0xff) {
            c = (unsigned char)cp;
        } else if (cp >= 0x20ac && cp <= 0x2122) {
            /* Reverse-map the Windows-1252 punctuation block. */
            static const struct { uint32_t cp; unsigned char byte; } reverse[] = {
                {0x20ac,0x80},{0x201a,0x82},{0x0192,0x83},{0x201e,0x84},
                {0x2026,0x85},{0x2020,0x86},{0x2021,0x87},{0x02c6,0x88},
                {0x2030,0x89},{0x0160,0x8a},{0x2039,0x8b},{0x0152,0x8c},
                {0x017d,0x8e},{0x2018,0x91},{0x2019,0x92},{0x201c,0x93},
                {0x201d,0x94},{0x2022,0x95},{0x2013,0x96},{0x2014,0x97},
                {0x02dc,0x98},{0x2122,0x99},{0x0161,0x9a},{0x203a,0x9b},
                {0x0153,0x9c},{0x017e,0x9e},{0x0178,0x9f}
            };
            size_t i;
            int found = 0;
            for (i = 0; i < sizeof reverse / sizeof reverse[0]; ++i) {
                if (reverse[i].cp == cp) {
                    c = reverse[i].byte;
                    found = 1;
                    break;
                }
            }
            if (!found)
                return 0;
        } else {
            return 0;
        }

        if (!mojibaked_append(bytes, (const char *)&c, 1))
            return 0;
        p += used;
        left -= used;
    }
    return 1;
}

size_t mojibaked_score_utf8(const char *text)
{
    static const char *markers[] = {
        "\xc3\x83", /* Ã */
        "\xc3\x82", /* Â */
        "\xc3\xa2\xe2\x82\xac", /* â€ */
        "\xc3\xa2\xe2\x80", /* common â€… prefixes */
        "\xc3\xa2\xc2\x80", /* â\x80 */
        "\xc3\x83\xc2\xa2", /* Ã¢ */
        "\xef\xbf\xbd" /* replacement character */
    };
    size_t score = 0;
    size_t i;

    if (!text)
        return 0;

    for (i = 0; i < sizeof markers / sizeof markers[0]; ++i) {
        const char *p = text;
        size_t n = strlen(markers[i]);
        while ((p = strstr(p, markers[i])) != NULL) {
            ++score;
            p += n;
        }
    }
    return score;
}

int mojibaked_looks_mojibake(const char *text)
{
    return mojibaked_score_utf8(text) != 0;
}

size_t mojibaked_fix_utf8(const char *src, char *dst, size_t dst_cap)
{
    mojibaked_buf bytes = {0};
    mojibaked_buf repaired = {0};
    size_t i = 0;
    size_t len;
    const unsigned char *p;
    int changed = 0;

    if (!src)
        return MOJIBAKED_SIZE_ERROR;

    if (!mojibake_to_bytes(src, &bytes)) {
        free(bytes.data);
        return MOJIBAKED_SIZE_ERROR;
    }

    /*
     * Interpret the recovered byte sequence as UTF-8. If it is invalid,
     * return the original text unchanged; this prevents destructive fixes
     * when a Windows-1252 character was not part of UTF-8 mojibake.
     */
    len = bytes.len;
    p = (const unsigned char *)bytes.data;
    while (i < len) {
        uint32_t cp;
        size_t used;
        if (!utf8_decode_one(p + i, len - i, &cp, &used)) {
            free(bytes.data);
            bytes.data = NULL;
            bytes.len = 0;
            if (!mojibaked_append(&bytes, src, strlen(src)))
                return MOJIBAKED_SIZE_ERROR;
            break;
        }
        i += used;
        changed = 1;
    }

    if (changed) {
        if (!mojibaked_append(&repaired, bytes.data ? bytes.data : "", bytes.len)) {
            free(bytes.data);
            free(repaired.data);
            return MOJIBAKED_SIZE_ERROR;
        }
    } else {
        if (!mojibaked_append(&repaired, src, strlen(src))) {
            free(bytes.data);
            free(repaired.data);
            return MOJIBAKED_SIZE_ERROR;
        }
    }

    free(bytes.data);
    len = repaired.len;
    if (dst && dst_cap > len) {
        memcpy(dst, repaired.data, len + 1);
    }
    free(repaired.data);
    return len;
}
