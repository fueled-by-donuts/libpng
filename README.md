# Measurements for "Add SSE2 code for filtering rows on write"

`run.sh` makes the numbers in the pull request. What it printed is in `raw/`.

| File | What it does |
| --- | --- |
| `part.c`, `part.py` | time the choice and application of the filters alone inside a normal write, old and new library in turn |
| `resize.c`, `ab.py` | time a whole resize (load, shrink, save) with libvips linked with the old and the new library |
| `unit.c`, `fdiff.c` | give rows to the old and the new `png_write_find_filter()`, next to unreadable pages, and compare what reaches zlib |
| `wr.c` | rewrites images with many settings and hashes each file; run with both libraries |
| `images.sh` | downloads the test images: the Kodak suite (released for unrestricted use) and a NASA photo (public domain) |

Each timing alternates old and new, starts a fresh process for each run, stays on one CPU, and checks the hash of the output every time.

`san.sh` (sanitizers) and `m32.sh` (32-bit build, with `fdiff.sh` and `huge.c`) are the scripts behind `raw/sanitizers-and-32-bit.txt`. They hold the paths of the container they ran in: `base` is the original library, `new` the changed one.
