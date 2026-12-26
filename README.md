# mojibaked

A tiny, dependency-free C11 library for detecting and repairing common UTF-8 / Windows-1252 mojibake.

## Cause

Add this repository to your `Cause.toml`:

```toml
[dependencies]
mojibaked = { git = "https://github.com/havaianasdestruido/mojibaked.git", tag = "v0.1.0" }
```

The `repository` field and URL above are placeholders; replace them with your actual Git remote. Cause is decentralized, so this package does not require a central registry.

After `cause install`, include the header from the dependency directory:

```c
#include "mojibaked.h"
```

For example, configure your compiler's include path to include `cause_modules/mojibaked/include`.

## API

- `mojibaked_score_utf8(text)` counts common mojibake marker sequences.
- `mojibaked_looks_mojibake(text)` returns nonzero when at least one marker is found.
- `mojibaked_fix_utf8(src, dst, capacity)` attempts to repair one common UTF-8/Windows-1252 mojibake layer.

`mojibaked_fix_utf8` returns the required output size excluding the NUL terminator. Query the size with `dst = NULL, capacity = 0`, allocate `size + 1` bytes, then call it again. If the output buffer is too small, it is left untouched.

## Limitations

Mojibake detection is heuristic. The repair function targets common cases where UTF-8 bytes were interpreted as Windows-1252 and then encoded as UTF-8 again. It is not a general-purpose encoding detector, and ambiguous text may not be repairable automatically.

## Build and test

The library itself is a single C source file and header. These commands are for maintainers/tests, not Cause commands:

```sh
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/mojibaked.c tests/test_moji.c -o test_moji
./test_moji
cc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/mojibaked.c examples/basic.c -o mojibaked_example
./mojibaked_example
```

## License

MIT. See `LICENSE`.
