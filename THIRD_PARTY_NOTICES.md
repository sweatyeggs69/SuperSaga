# Third-party notices

SuperSaga's own code is licensed under the MIT License (see `LICENSE`). The downloadable builds
include the following open-source components, each under its own license. Because the builds
include xBRZ (GPL-3.0), each build as a whole is distributed under the GNU General Public License
version 3; the source for every build is this repository at the matching release tag.

## SDL 3

Simple DirectMedia Layer, built from source and linked statically. https://libsdl.org

```
Copyright (C) 1997-2025 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## Dear ImGui

Immediate-mode user interface library, compiled in. https://github.com/ocornut/imgui

```
The MIT License (MIT)

Copyright (c) 2014-2025 Omar Cornut

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## rcheevos

RetroAchievements runtime library, compiled in. https://github.com/RetroAchievements/rcheevos

```
MIT License

Copyright (c) 2018 RetroAchievements.org

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## stb_image

PNG decoder for achievement badges, compiled in. https://github.com/nothings/stb
Used under its MIT license alternative (it is also available as public domain).

```
MIT License

Copyright (c) 2017 Sean Barrett

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## DM Sans font

The interface font (DM Sans Regular, SemiBold and Bold), embedded in the program.
Copyright 2014 The DM Sans Project Authors (https://github.com/googlefonts/dm-fonts).
Licensed under the SIL Open Font License, Version 1.1. The full license text is in
`assets/fonts/DMSans-OFL.txt` in the source and in the `licenses` folder of each download.

## Lucide icons

A few interface icons (play, settings, log out and similar), embedded in the program as a
small font. https://lucide.dev. Licensed under the ISC License; the full text is in
`assets/fonts/Lucide-LICENSE.txt` in the source and in the `licenses` folder of each download.

## zlib

Used to compress save states: the operating system's zlib on macOS and Linux, and a
statically linked zlib (from vcpkg) on Windows. https://zlib.net

```
Copyright (C) 1995-2024 Jean-loup Gailly and Mark Adler

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## xBRZ

xBRZ 1.9 pixel-art upscaling filter by Zenju, compiled in from `third_party/xbrz` (one small change,
listed in `third_party/README.md`). https://sourceforge.net/projects/xbrz/

```
Copyright (C) Zenju (zenju AT gmx DOT de)

Licensed under the GNU General Public License version 3. The full license text is in
F1 > About, in third_party/xbrz/License.txt and at https://www.gnu.org/licenses/gpl-3.0.html
```

## hqx

HQ2x, HQ3x and HQ4x pixel-art upscaling filters, compiled in from `third_party/hqx` (changes listed
in `third_party/README.md`). https://github.com/grom358/hqx

```
Copyright (C) 2003 Maxim Stepin ( maxst@hiend3d.com )
Copyright (C) 2010 Cameron Zemek ( grom@zeminvaders.net)

This program is free software; you can redistribute it and/or modify it under the terms of the
GNU Lesser General Public License as published by the Free Software Foundation; either version 2.1
of the License, or (at your option) any later version. The full license text is in
third_party/hqx/COPYING.
```
