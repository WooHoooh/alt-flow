# Third-party notices

Alt Flow is not affiliated with the authors of Inter, Poppins, Montserrat or Lucide.

## Afterflow UI

- Source: https://github.com/prsevend/afterflow-ui
- Used for: the whole control panel (`external/afterflow-ui`, with small additions).

```
MIT License

Copyright (c) 2026 prsevend (Afterflow)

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

Its fonts and icons come with it:
- Poppins and Montserrat, SIL Open Font License 1.1: `external/afterflow-ui/licenses/OFL-fonts.txt`.
- Lucide icons, ISC License: `external/afterflow-ui/licenses/LICENSE-lucide-icons.txt`. The icons
  `resources/afui-gauge.png`, `afui-bookmark.png` and `afui-chart-column.png` are from Lucide too.

## Inter

- Source: https://github.com/rsms/inter (Inter 4.1: Inter Regular and Inter SemiBold, from
  `extras/ttf/`)
- Used for: the bundled bitmap fonts `resources/altflow-body.fnt` / `.png` (Inter Regular) and
  `resources/altflow-display.fnt` / `.png` (Inter SemiBold). They carry Latin, Latin Extended-A,
  Cyrillic and Turkish letters for every language, and were rendered to AngelCode BMFont
  atlases at 48 px with Pillow.
- License: SIL Open Font License 1.1; the full text is in `resources/Inter_LICENSE.txt`.
