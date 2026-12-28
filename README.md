# Alt Flow

A Geode mod for Geometry Dash 2.2091 and 2.2081: spam the jump button fast enough and it takes over at a steady rate (ship, wave, ufo and swing can fly level, a ship uses predictive Ship Assist 2.0, and a wave can climb or fall at the angle you pick or steer directly with your clicks). Targets Windows, macOS, iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

## Get the .geode (GitHub Actions)
1. Put these files in your repo, replacing the old ones. The workflows are `.github/workflows/multi-platform.yml` (build) and `.github/workflows/release.yml` (tag releases).
2. Add your logo image to the repo root, as `logo-source.webp` (or `.png` / `.jpg`; any name works if it is the only image there). The build turns it into `logo.png`: cropped to the icon, transparent outside the rounded corners, 336x336. It is the mod icon and the picture on the draggable pause-menu button. A `logo.png` you commit yourself is used as it is. With no image at all, a plain placeholder is used so the build still works.
3. Actions tab, "Build Alt Flow", Run workflow (pushing also starts it). When it finishes you get two artifacts:
   - **Alt Flow** - `lumin.altflow.geode` for Geometry Dash 2.2091 (Geode 6.x)
   - **Alt Flow GD 2.2081** - the same mod for Geometry Dash 2.2081 (Geode 5.x)

   Each one holds Windows, macOS, iOS, Android 64-bit and Android 32-bit in a single file.

The run summary lists what is inside. A platform that fails to compile shows as MISSING and the run turns red, but the platforms that did build are still packaged.

The package is merged without zstd on purpose: the iOS loader unpacks .geode files with minizip only, so a zstd package would list its files and extract none of them.

## Releases
- **Push to `main`** and the workflow builds everything and publishes a GitHub release for the version in `mod.json` (the release is updated, not duplicated, if it already exists). Set the repo variable `SKIP_AUTO_RELEASE` to `true` to switch that off.
- **Push a tag** (`v1.10.0`) and `.github/workflows/release.yml` builds everything from scratch and publishes the release for that tag. The tag has to match the version in `mod.json`, or the run stops.

The release carries two files, one per game version:
- `lumin.altflow.geode` - Geometry Dash 2.2091 (Geode 6.x)
- `lumin.altflow-2.2081.geode` - Geometry Dash 2.2081 (Geode 5.x)

The names matter: the in-game update downloads `releases/latest/download/lumin.altflow.geode`.

## Install
- Android: copy the .geode to `/storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/`. The same file works on 32-bit and 64-bit phones.
- Windows: put it in the `geode/mods` folder of your Geometry Dash folder.
- macOS: put it in the `geode/mods` folder of your Geometry Dash folder.
- iOS: put it in the `geode/mods` folder of the Geode launcher (or of the app that hosts it). The build signs the iOS binary, so it loads as it is; a JIT-less install that asks for your own signature wants the file re-signed with ZSign.
- Coming from an older version: delete `alternate.altflow.geode` first. Two copies would click at once.

Open the panel from the Alt Flow logo in the pause menu (drag it wherever you like) or F5 on PC. F7 turns the assist on or off on PC.

## Panel themes
Pick the look on the **Theme** row inside the panel, under the tabs:
- **Classic** - the original flat dark card.
- **Frosted Glass** - translucent surfaces over a GPU blur of the paused game, with soft highlights, borders and rounded corners.
- **Liquid Glass** - the same GPU blur, bent through a refractive lens at the edge of every surface (the refraction and distortion are unchanged).
- **Christmas** - the Christmas Wonderland theme: the same GPU glass in deep emerald and champagne gold, with a garland of warm fairy lights, gold ornaments, holly, a quiet ribbon, gentle glints and animated snowfall inside the card. Pick its glass look (**Liquid** or **Frosted**) under **Glass** on the **Winter** page; choosing Christmas while a glass theme is active carries that look over.

The change applies right away, even with the panel open. The choice is saved automatically and restored after a restart. Small switches and round buttons frost to the panel colour so their labels stay readable. The theme is not in the mod's settings and is not saved per level: it describes the panel, not how a level is played. If you used the old **Glass** setting, pick **Frosted Glass** or **Liquid Glass** once.

## Christmas Wonderland
The **Winter** tab appears while the Christmas theme is picked. It holds the snow and decoration controls:
- **Snowfall** and **Snow motion**: turn the snow off, or hold it still in place.
- **Gentle / Classic / Heavy / Blizzard**: four intensity presets. They scale flake count, falling speed and wind, and change smoothly while flakes already on screen keep falling.
- **Glass**: Liquid or Frosted glass under the Christmas styling.
- **Density, Fall speed, Wind, Flake size, Opacity, Quality**: fine tuning, with Quality at Low, Medium or High. If the panel stays clearly below 26 fps, the snow drops one quality step for that session without changing the saved setting.
- **Fairy lights** and **Decorations**: the garland, bulbs and crown star, and the ornaments, ribbon, holly and glints.

Every value is saved at once in the mod's saved data, comes back after a restart, and is not part of a level profile or the mod's Geode settings.

The snowfall is native C++ inside the card: a fixed pool of up to 400 flakes in five kinds (tiny distant snow, soft flakes, large foreground flakes, six-arm crystals and occasional glowing flakes), delta-time motion, smooth wind that drifts and reverses, per-flake sway and spin, fade-in and recycling, and a gentle pointer push from mouse hover on desktop or the last touch on a phone. Wind and sway never need a pointer, so phones get the same effect. Snow is drawn in one batched GPU call with no textures and no per-frame allocations, clipped to the rounded card so it never covers controls or gameplay. If a device's shader cannot build, flat flakes are drawn instead. Both glass themes and Classic are untouched when Christmas is not picked.

The glass lens maths follows [OverShifted/LiquidGlass](https://github.com/OverShifted/LiquidGlass) (MIT); see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Stats page
Open the **Stats** page in the panel (the bar-chart icon on the left; in the Christmas theme, **Winter** follows it). It shows live calibration readings from your play: tap interval and tap count, consistency and jitter, average hold time, ship drift from the target height, output CPS against target, controllable-wave hold share and slope, average hand-back delay, and a short note on placeholders. Each card shows `--` until enough data exists and the page refreshes while it is open.

## Ship Assist 2.0 and wave control
**Go straight** in the ship now uses a predictive controller: it measures the ship's acceleration while you fly, respects the about-two-tick input delay, supports normal and mini ships and flipped gravity, and resets its target after portals, respawns and teleports. It follows changes to CPS, tick rate, size and gravity without a jump.

**Controllable wave** reads the real share of each click you hold accurately up to 60 CPS, uses whole pulses at low Wave CPS, cleanly handles clock rollbacks and duplicate input, and reports the requested hold share and screen slope on the Stats page.

## Level profiles
Each level remembers its own gameplay settings. Open the panel in a level and use **Save** or **Reset level** on the Live page; edits also save by themselves when you close the panel, restart the level, finish it or leave it. **Reset level** deletes that level's profile and puts the default back, after a second tap. Levels without a profile use your default settings, which are what you have set outside a level. Levels are identified by their level ID and classic/platformer flag, not their name; levels saved on the device have their own ID space, and a level with no ID uses a hash of its level data. Profiles are kept in the mod's saved data. The **Saved** tab in the panel lists every saved level with its trigger CPS. Delete one with two taps on **Delete**, or remove every saved level with two taps on **Clear all**. Deleting the level you are in resets it to the default settings; the default stays as you set it.

## Languages
Pick the language in the mod's **Language** setting under **General**: English, Portuguese (Brazil), Spanish, Russian, German, French, Italian, Polish or Turkish. The panel, tutorial, notifications, CPS label and the updater (offer card, download screen and restart countdown) use it. The change is picked up the next time the panel looks at its settings (open panel rebuilds itself within 0.1 s; a closed panel uses it when opened again).

English is the default. Every language uses the bundled Inter bitmap fonts, which carry Latin, Latin Extended-A, Cyrillic, Turkish letters and symbols. The updater's buttons and labels follow the same setting. Geode's own settings window stays in English because its labels use ASCII-only fonts. If a saved profile name or level name has letters outside the bundled glyph set, those letters fall back to blanks.

## Releases and the updater
The in-game updater reads your latest GitHub release. For it to offer an update, publish a release whose tag is newer than the installed version (for example `v2.0.1`) and attach the files `lumin.altflow.geode` and `lumin.altflow-2.2081.geode` to it. The update offer card shows the version line and, when the release has them, its notes in a small scroll box above **Later** and **Update**. The offer, the download screen and the restart countdown share one graphene-gray card with one anodized-violet mark: a short rule at the top left, the big figure and the progress fill. The download figure and bar glide to each new value, and the countdown bar drains smoothly through 3, 2 and 1 before the game restarts. `src/updater.cpp` stands alone: delete that file and the mod builds without the updater.

The tutorial pointer is rendered from [Bibata Cursor](https://github.com/ful1e5/Bibata_Cursor) (modern `left_ptr`, GPL-3.0); see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). It leaves a short motion-blur trail while it glides between steps.

## Checks you can run on a computer
```
for t in assist update profiles theme christmas side_icons ship wave input; do
  g++ -std=c++20 -Wall -Wextra -Werror tests/${t}_test.cpp -o /tmp/${t}_test && /tmp/${t}_test
done
g++ -std=c++20 -Wall -Wextra -Werror -DGEODE_MOD_ID='"lumin.altflow"' tests/localization_test.cpp -o /tmp/localization_test && /tmp/localization_test
python3 tools/preflight.py
python3 tools/check_package.py path/to/the/built.geode
```
