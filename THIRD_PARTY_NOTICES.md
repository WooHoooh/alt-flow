# Third-party notices

Alt Flow's GPU glass shaders and renderer adapt techniques and constants from the following
project, and its panel uses fonts under the license below. Alt Flow is not affiliated with or
endorsed by their authors.

## OverShifted/LiquidGlass

- Source: https://github.com/OverShifted/LiquidGlass
- Used for: the Liquid Glass lens maths (superellipse signed distance field, the
  `f(x) = 1 - b(ce)^(-dx-a)` refraction curve and the edge glow constants) and as the
  starting point for the Frosted Glass look in `src/GlassShaders.hpp` and
  `src/LiquidGlassPanel.cpp`. The blur passes in Alt Flow use a Dual Kawase chain, not the
  upstream blur kernel.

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

## Poppins bitmap fonts

- Files: `resources/afterflow-body.fnt`, `resources/afterflow-body.png` (Poppins Regular)
  and `resources/afterflow-display.fnt`, `resources/afterflow-display.png` (Poppins SemiBold).
- Source: https://github.com/itfoundry/Poppins
- License: SIL Open Font License, Version 1.1.
- Copyright 2020 The Poppins Project Authors (https://github.com/itfoundry/Poppins).
- The full license text is in `resources/OFL.txt` and is bundled with the mod.
