# Alt Flow

A Geode mod for Geometry Dash 2.2091 and 2.2081: spam the jump button fast enough and it takes over at a steady rate (ship, wave, ufo and swing can fly level). Targets Windows, macOS, iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

## Get the .geode (GitHub Actions)
1. Put these files in your repo, replacing the old ones. The workflow is `.github/workflows/multi-platform.yml`.
2. Add your logo image to the repo root, as `logo-source.webp` (or `.png` / `.jpg`; any name works if it is the only image there). The build turns it into `logo.png`: cropped to the icon, transparent outside the rounded corners, 336x336. A `logo.png` you commit yourself is used as it is.
3. Actions tab, "Build Alt Flow", Run workflow (pushing also starts it). When it finishes you get two artifacts:
   - **Alt Flow** - `alternate.altflow.geode` for Geometry Dash 2.2091 (Geode 6.x)
   - **Alt Flow GD 2.2081** - the same mod for Geometry Dash 2.2081 (Geode 5.x)

   Each one holds Windows, macOS, iOS, Android 64-bit and Android 32-bit in a single file.

The run summary lists what is inside. A platform that fails to compile shows as MISSING and the run turns red, but the platforms that did build are still packaged.

The package is merged without zstd on purpose: the iOS loader unpacks .geode files with minizip only, so a zstd package would list its files and extract none of them.

## Releases
- **Push to `main`** and the workflow builds everything and publishes a GitHub release for the version in `mod.json` (the release is updated, not duplicated, if it already exists). Set the repo variable `SKIP_AUTO_RELEASE` to `true` to switch that off.
- **Push a tag** (`v1.10.0`) and `.github/workflows/release.yml` builds everything from scratch and publishes the release for that tag. The tag has to match the version in `mod.json`, or the run stops.

The release carries two files, one per game version:
- `alternate.altflow.geode` - Geometry Dash 2.2091 (Geode 6.x)
- `alternate.altflow-2.2081.geode` - Geometry Dash 2.2081 (Geode 5.x)

The names matter: the in-game update downloads `releases/latest/download/alternate.altflow.geode`.

## Install
- Android: copy the .geode to `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`. The same file works on 32-bit and 64-bit phones.
- Windows: put it in the `geode/mods` folder of your Geometry Dash folder.
- macOS: put it in the `geode/mods` folder of your Geometry Dash folder.
- iOS: put it in the `geode/mods` folder of the Geode launcher (or of the app that hosts it). The build signs the iOS binary, so it loads as it is; a JIT-less install that asks for your own signature wants the file re-signed with ZSign.

Open the panel with F5 (PC) or the **alt flow** button in the pause menu. F7 turns the assist on or off on PC.

## Checks you can run on a computer
```
c++ -std=c++20 tests/assist_test.cpp && ./a.out     # prints: assist_test: ok
python3 tools/preflight.py
python3 tools/check_package.py path/to/the/built.geode
```
