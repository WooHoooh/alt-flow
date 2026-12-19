# Third-party notices

Alt Flow's GPU glass shaders and renderer adapt techniques and constants from the following
project. Alt Flow is not affiliated with or endorsed by its author.

## OverShifted/LiquidGlass

- Source: https://github.com/OverShifted/LiquidGlass
- Used for: the Liquid Glass lens maths (superellipse signed distance field, the
  `f(x) = 1 - b(ce)^(-dx-a)` refraction curve, the edge glow constants and the 13-tap separable
  blur kernel), and as the starting point for the Frosted Glass look in
  `src/GlassShaders.hpp` and `src/LiquidGlassPanel.cpp`.

```
MIT License

Copyright (c) 2026 Sepehr Kalanaki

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

The GPU glass pipeline was also modelled on Afterflow's `glass::Batch` (see the comments in
`src/LiquidGlassPanel.cpp`). No Afterflow source files are included in this repository.

## Noto Sans

- Source: https://github.com/notofonts/noto-fonts (Noto Sans Regular and Noto Sans SemiBold)
- Used for: the bundled bitmap fonts `resources/altflow-body.fnt` / `.png` (Regular) and
  `resources/altflow-display.fnt` / `.png` (SemiBold). They carry accented Latin, Latin
  Extended-A, Cyrillic and Turkish letters for every language other than English, and were
  rendered to AngelCode BMFont atlases at 48 px with Pillow. English keeps Geometry Dash's own
  fonts and does not use them.
- License: SIL Open Font License 1.1; the full text is in `resources/NotoSans_LICENSE.txt`.

## ful1e5/Bibata_Cursor

- Source: https://github.com/ful1e5/Bibata_Cursor
- Used for: the tutorial pointer. `resources/left_ptr.svg` is the unmodified
  `svg/groups/modern/left_ptr.svg` cursor from the repository. `cursor.png` is that path rendered
  at 128 x 128 with the Bibata Modern Classic colours (black fill, white outline)
  and the placeholder colours `#00FF00` / `#0000FF` replaced.
- License: GNU General Public License v3.0; the full text is in
  `resources/Bibata_LICENSE.txt`.
