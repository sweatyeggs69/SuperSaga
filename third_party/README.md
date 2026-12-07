# Third-party scalers

Pixel-art upscaling filters for Settings > Display > Smoothing filter.

- `xbrz/`: xBRZ 1.9 by Zenju, GPL-3.0 (see `xbrz/License.txt`), from
  https://sourceforge.net/projects/xbrz/files/xBRZ/ (xBRZ_1.9.zip). One change: `xbrz.cpp`
  writes `[&]() -> bool` instead of `[&] -> bool` for a lambda, so it builds as C++20 (MSVC too).
- `hqx/`: hqx by Maxim Stepin and Cameron Zemek, LGPL-2.1-or-later (see `hqx/COPYING`), from
  https://github.com/grom358/hqx. Changes: `common.h` computes RGB to YUV directly instead of
  through the 64 MB table `hqxInit()` filled (so `init.c` is left out), and `hqx.h` drops the
  DLL import/export macros since it is built as a static library.
