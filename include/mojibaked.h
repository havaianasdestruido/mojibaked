#ifndef MOJIBAKED_H
#define MOJIBAKED_H

/*
 * mojibaked - small, dependency-free mojibake utilities for C11.
 *
 * Scope:
 *   - Detect common UTF-8 text that was mis-decoded as Windows-1252 and
 *     then re-encoded as UTF-8 (e.g. "cafÃ©" -> "café").
 *   - Repair that specific common case.
 *
 * This is heuristic: not every suspicious string is mojibake, and this
 * does not attempt general-purpose character-set detection.
 *
 * API:
 *   mojibaked_score_utf8() estimates how many common mojibake markers occur.
 *   mojibaked_looks_mojibake() returns nonzero when the score reaches a threshold.
 *   mojibaked_fix_utf8() repairs one common mojibake layer into a caller buffer.
 *
 * Return values:
 *   mojibaked_fix_utf8() returns the required output size excluding the NUL byte.
 *   If dst_cap > required size, the result is NUL-terminated in dst.
 *   If dst is NULL or dst_cap is too small, no output is written.
 *   Returns MOJIBAKED_SIZE_ERROR on invalid input or size overflow.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MOJIBAKED_SIZE_ERROR ((size_t)-1)

/* Count common UTF-8 mojibake marker sequences in text. */
size_t mojibaked_score_utf8(const char *text);

/* Return 1 if text contains enough common markers to look like mojibake. */
int mojibaked_looks_mojibake(const char *text);

/*
 * Repair common UTF-8/Windows-1252 mojibake.
 *
 * Example: "cafÃ©" -> "café"
 *
 * Returns output bytes required, excluding NUL. On success, writes dst
 * only when dst is non-NULL and dst_cap is strictly greater than the
 * returned size. Otherwise dst is left untouched.
 *
 * Invalid UTF-8 input returns MOJIBAKED_SIZE_ERROR.
 */
size_t mojibaked_fix_utf8(const char *src, char *dst, size_t dst_cap);

#ifdef __cplusplus
}
#endif

#endif /* MOJIBAKED_H */
