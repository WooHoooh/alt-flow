# Alt Flow

A Geode mod for Geometry Dash 2.2091 and 2.2081: spam the jump button fast enough and it takes over at a steady rate (ship, wave, ufo and swing see slopes, blocks, spikes and saws coming and time their clicks to fly around them, and a wave can climb or fall at the angle you pick or steer directly with your clicks). Targets Windows, macOS, iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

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

## The panel
The panel is made with [Afterflow UI](https://github.com/prsevend/afterflow-ui), the free UI kit of the Afterflow team. A copy is in `external/afterflow-ui`, and `src/panel.cpp` holds the pages:
- **Live** - the on/off switch, your CPS, what the assist is doing and an activity feed.
- **Speed** - trigger CPS, hold, hand-back and the CPS for each gamemode. **Recommended** puts them back.
- **Modes** - where it helps, and how the wave flies.
- **Saved** - save or reset this level, and every level with its own settings.
- **Stats** - live readings of your tapping.
- **Settings** - 22 themes, panel size, language, animations, CPS on screen, updates, keys, the quick tour, Geode's settings window and a reset.

The theme and the animations switch are saved on the device and are not part of a level profile.

The copy of the kit has a few additions over the original: fonts for other languages, Geode 5 support, a status text that can change while the panel is open, sliders that can be moved from outside, and a callback when a key is picked.

## Stats page
Open the **Stats** page in the panel (the bar-chart icon on the left). It shows live calibration readings from your play: tap interval and tap count, consistency and jitter, average hold time, ship drift from the target height, output CPS against target, controllable-wave hold share and slope, average hand-back delay, and a short note on placeholders. Each card shows a dash until enough data exists and the page refreshes while it is open.

## The pilot
In the wave, ship, ufo and swing the clicks come from `src/pilot.hpp`. A few times a second it reads the walls ahead (slopes, blocks, spikes and saws, from `src/terrain.hpp`), simulates click patterns against them for the next 200 physics steps (0.83 seconds) and follows the best one that touches nothing. In the open it keeps the height you started at; between walls it keeps its distance.

- It never clicks faster than the CPS you set, unless nothing slower survives. Then it goes up to 60 CPS for that part.
- With **Go straight** off, or with **Controllable wave**, your rhythm or your steering stays in charge. A guard looks ahead, and the pilot only takes over while those clicks would leave no way out.
- **Dodge walls** on the Speed page switches the walls off, so it only keeps its height.
- The movement rules were measured in the game, normal and mini. If the player is not where the plan says, it plans again at once.
- What it does not know yet: a speed, size or gamemode portal ahead only counts once you are through it, and moving objects are seen where they are now, not where they will be.

It was tested on [Looping](https://gdbrowser.com/147957317) (ID 147957317), a 3x mini wave spam challenge made of slopes.

## Wave control
**Controllable wave** reads the real share of each click you hold accurately up to 60 CPS, uses whole pulses at low Wave CPS, cleanly handles clock rollbacks and duplicate input, and reports the requested hold share and screen slope on the Stats page.

## Level profiles
Your settings stay when you leave a level and carry over to the next level. A level without a saved profile uses the settings you used last, so a change such as **Controllable wave** stays on across levels. Each level can also keep its own gameplay settings. Open the panel in a level and use **Save** or **Reset level** on the Saved page; edits also save by themselves when you close the panel, restart the level, finish it or leave it. **Reset level** deletes that level's profile and puts the default back, after a question. Levels are identified by their level ID and classic/platformer flag, not their name; levels saved on the device have their own ID space, and a level with no ID uses a hash of its level data. Profiles are kept in the mod's saved data. The **Saved** tab in the panel lists every saved level with its trigger CPS. Delete one with its trash button, or remove every saved level with **Clear all**; both ask first. Deleting the level you are in resets it to the default settings.

## Languages
Pick the language on the **Settings** page of the panel, or in the mod's **Language** setting: English, Portuguese (Brazil), Spanish, Russian, German, French, Italian, Polish or Turkish. The panel, tutorial, notifications, CPS label and the updater (offer card, download screen and restart countdown) use it. The change is picked up the next time the panel looks at its settings (open panel rebuilds itself within 0.1 s; a closed panel uses it when opened again).

English is the default. In the panel, English and Spanish use the fonts of Afterflow UI (Poppins and Montserrat). The other languages, and everything outside the panel, use the bundled Inter bitmap fonts, which carry Latin, Latin Extended-A, Cyrillic, Turkish letters and symbols. The updater's buttons and labels follow the same setting. Geode's own settings window stays in English because its labels use ASCII-only fonts. If a saved profile name or level name has letters outside the bundled glyph set, those letters fall back to blanks.

## Discord Rich Presence
With **Discord Rich Presence** on (the default), Alt Flow shows what you are doing on your Discord profile while Geometry Dash runs:

- **Playing AltFlow** in the menu.
- **Using AltFlow settings** while the control panel is open.
- **Playing Geometry Dash with AltFlow** in a level, with the level name as the state line. The small icon tooltip changes to **Assist active: Wave (Controllable wave)** and the other modes while the assist is clicking.
- An elapsed playtime timer, the Alt Flow logo and a secondary icon with custom hover text, and two buttons: **Get AltFlow** and **Join the Discord**.

Alt Flow talks to the local Discord desktop app over Discord's documented IPC channel: a named pipe on Windows, a Unix socket on macOS. It needs no Discord login, bundles no credentials and does not change gameplay or the assist. It reconnects by itself when Discord starts late or restarts, throttles updates to Discord's limit (one every 5 seconds), and clears its activity when the game exits. You can turn it off in Geode's mod settings under **Discord Rich Presence**. The module lives in `src/discord/` and is separate from the gameplay code: `model.cpp` builds the activity and JSON, `client.cpp` runs one worker thread, and one `transport_*.cpp` exists per platform.

| Platform | Rich Presence |
| --- | --- |
| Windows | Yes, when the Discord desktop app is running |
| macOS (Intel and Apple Silicon) | Yes, when the Discord desktop app is running |
| Android 32-bit and 64-bit | Off. Discord's unauthenticated RPC on Android needs the Discord Social SDK 1.10+ (not bundled here), so Alt Flow makes no connection and starts no background thread. |
| iOS (JIT and JIT-less) | Off. Discord does not support unauthenticated RPC on iOS; it needs account linking through the Discord Social SDK. Alt Flow makes no connection and starts no background thread. |

The two 1024x1024 artwork files are in `discord/`. Discord shows them only after they are uploaded once to the AltFlow Discord application (ID `1588361429059248231`) under Rich Presence -> Art Assets with the keys `altflow_logo` and `altflow_icon`; see `discord/README.md` for the exact steps. `docs/discord-jit-jitless.md` has the platform and JIT/JIT-less analysis.

## Releases and the updater
The in-game updater reads your latest GitHub release. For it to offer an update, publish a release whose tag is newer than the installed version (for example `v2.0.1`) and attach the files `lumin.altflow.geode` and `lumin.altflow-2.2081.geode` to it. The update offer card shows the version line and, when the release has them, its notes in a small scroll box above **Later** and **Update**. The offer, the download screen and the restart countdown share one graphene-gray card with one anodized-violet mark: a short rule at the top left, the big figure and the progress fill. The download figure and bar glide to each new value, and the countdown bar drains smoothly through 3, 2 and 1 before the game restarts. `src/updater.cpp` stands alone: delete that file and the mod builds without the updater.

## Checks you can run on a computer
```
for t in assist pilot update profiles wave input; do
  g++ -std=c++20 -Wall -Wextra -Werror tests/${t}_test.cpp -o /tmp/${t}_test && /tmp/${t}_test
done
g++ -std=c++20 -Wall -Wextra -Werror -DGEODE_MOD_ID='"lumin.altflow"' tests/localization_test.cpp -o /tmp/localization_test && /tmp/localization_test
g++ -std=c++20 -O2 -Wall -Wextra -Werror -pthread src/discord/model.cpp src/discord/client.cpp src/discord/transport_unix.cpp tests/discord_test.cpp -o /tmp/discord_test && /tmp/discord_test
python3 tools/preflight.py
python3 tools/check_package.py path/to/the/built.geode
```
