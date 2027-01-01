# v2.17.0
- **Discord Rich Presence.** Your Discord profile can now show what you are doing in Alt Flow: **Playing AltFlow** in the menu, **Using AltFlow settings** while the control panel is open, and **Playing Geometry Dash with AltFlow** with the level name in a level. The small image tooltip shows **Assist active: Wave (Controllable wave)** and the other modes while the assist is clicking.
- **A live timer, artwork and buttons.** The activity has an elapsed playtime timer, the Alt Flow logo and a secondary icon with custom hover text, and two buttons: **Get AltFlow** and **Join the Discord**.
- **Works on Windows and macOS.** Alt Flow connects to the Discord desktop app over Discord's local IPC channel (a named pipe on Windows, a Unix socket on macOS). It needs no account login, bundles no credentials and does not touch gameplay, the assist, profiles or the panel. Updates are automatic, throttled to Discord's limit, and recover when Discord starts late or restarts.
- **A setting.** Turn **Discord Rich Presence** on or off in Geode's mod settings. It is on by default.
- **Android and iOS.** Discord's unauthenticated RPC is supported on desktop and (from Discord Social SDK 1.10+) on Android, but not on iOS; this build does not bundle the Social SDK. On both mobile platforms Alt Flow makes no Discord connection and starts no background thread, in JIT and JIT-less iOS builds alike.
- **Artwork setup.** The two 1024x1024 images are in `discord/`. Upload them once to the AltFlow Discord application's Rich Presence Art Assets with the keys `altflow_logo` and `altflow_icon`; see `discord/README.md`.

# v2.16.1
- **Your settings stay across levels.** Leaving a level no longer puts the old default settings back. A change such as **Controllable wave** stays on in the next level and becomes your default for levels without a saved profile. Settings also stay if the game closes while you are in a level.

# v2.16.0
- **It sees walls now.** In the wave, ship, ufo and swing, Alt Flow looks 0.8 seconds ahead for slopes, blocks, spikes and saws and times every click so you fly around them. It got through the slope spam challenge Looping, where the old version died at 4%.
- **New click engine** for all four flying modes. It simulates the game's own movement and picks the smoothest clicks that survive. It keeps to your CPS and only clicks faster where nothing slower gets through.
- **Dodge walls** on the Speed page turns the look-ahead off. It also protects a fixed rhythm (Go straight off) and Controllable wave: those keep flying your way and are only corrected when they would hit something.
- **Takes over at the portal.** If you are already spamming when a portal puts you into a mode it helps in, it no longer waits for more clicks.
- **New panel, made with Afterflow UI.** Six tidy pages: Live, Speed, Modes, Saved, Stats and Settings. The wave now sits on the Modes page.
- **A real settings page.** Theme, panel size, language, animations, CPS on screen, updates and both keys can be changed right in the panel, and one button resets everything.
- **22 themes**, five of them with snow. They replace Classic, Frosted, Liquid and Christmas, together with the Winter page. If you used Christmas, you get the new Christmas theme.
- **Sliders with - and +**, so a value is quick to find and still easy to set exactly.
- **Clear questions** before anything is deleted or reset, instead of tapping twice.
- **Shorter tour** that turns the pages for you. Replay it on the Settings page.
- The panel now opens in the middle of the screen and can no longer be dragged.
- **Fixed level profiles while paused.** Pausing dropped the profile of the level, so settings changed in the pause menu were not saved for it and **Save** stored nothing.

# v2.15.0
- **Ship Assist 2.0.** The ship now predicts through its measured acceleration instead of only reacting to the height it already lost. It holds the starting height with less overshoot, handles normal and mini ships, upside-down gravity and upside-down portals, learns the real acceleration while you fly, and follows CPS, tick-rate and size changes without a jump. Teleports and respawns reset the target cleanly.
- **More accurate controllable wave.** The wave reads your real hold share accurately up to 60 CPS, measures over a whole pulse at low Wave CPS, rejects duplicate and out-of-order input, starts a fresh timeline after a clock rollback, and covers whole pulses in its motion readings. Gravity and size changes start a clean measurement window instead of mixing old readings.
- **More reliable input.** Duplicate presses/releases and backwards timestamps are ignored without adding delay, up to 60 taps a second still pass through. A clean physical input state feeds the detector, wave steering and calibration together, so a duplicate event cannot trigger, end or stretch the assist early.
- **New Stats page.** The panel has a seventh page (eighth in the Christmas theme) with live calibration readings: tap interval and tap count, consistency and jitter, average hold time, ship drift, output CPS against target, wave hold share and slope, hand-back delay, and a short explanation of the placeholders. It refreshes while it is open and uses neutral wording in all nine languages.
- **Calmer alternating engine.** The detector uses the median of recent click gaps for hand-back, ignores stray releases in hold history, and keeps up to 128 sent clicks in its rate meter, so a late click or a fast burst no longer stretches hand-back or wraps the output meter.
- **Safer level profiles.** Profile files accept a UTF-8 BOM with the byte cap counting the BOM, reject oversized files, clamp out-of-range values before saving, keep unknown future fields without consuming profile slots, and skip unknown fields without building temporary values.
- **Performance and stability.** Snow and decorations cache their vertex stream and rebuild it only on changes, particle rotation uses cached sin/cos values while spinning, the glass renderer unbinds its vertex buffer once per pass instead of per surface, hidden nodes are not made visible or hidden again, and decoration stepping is skipped when both lights and decorations are off. Shader log strings are copied before linking so they cannot expire early.
- **Bug fixes.** Tick-observation runs once per new tick, the CPS label and panel read cached language and visibility settings, the hand-back restore press is not counted as an assist click, calibration excludes the takeover click during warm-up and hides a stale send rate, and the tutorial page heading no longer says a fixed page count.

# v2.14.7
- **Fixed the startup crash at the main menu.** The update offer for a newer release could crash the game as soon as it opened, because its text labels were used without checking that they loaded. The update offer, the update progress screen and their buttons now check every label first, so the game stays open even if a font cannot load.
- **Note for anyone on v2.14.5:** v2.14.6 already fixed the font path that caused the crash. v2.14.5 cannot show its own update offer, so install this release from GitHub once.

# v2.14.6
- **Fixed a crash when joining a level.** The panel font is stored in the mod's resource folder, and the game now loads it from the correct path (`lumin.altflow/...`) in every language, including English. If the font still cannot load, the CPS label and panel fall back to the game's font instead of crashing.

# v2.14.5
- **New panel font: Inter.** The panel, tutorial, notifications, CPS label and update screen now use Inter in every language, including English. Body text uses Inter Regular and headings and figures use Inter SemiBold.
- **Same layout and text size.** The bundled Inter atlases keep the old line height and baseline, so every label stays in the same place and fits the same controls. They cover Latin, Latin Extended-A, Cyrillic and Turkish letters.

# v2.14.4
- **Bigger sidebar icons.** All six page icons are about 25% larger, so they are easier to see at a glance. Each icon and its label stay centred as one group in its tile.
- **Simpler Live icon.** The Live icon is now only the terminal prompt chevron and the cursor line (`>_`). The window box around them is removed.

# v2.14.3
- **New sidebar icons.** All six page icons are redrawn as clean vector shapes on one 16 x 16 grid: a terminal window for Live, a stopwatch for Speed, three sliders for Modes, a rising arrow for Wave, a bookmark for Saved and a snowflake for Winter. Every icon uses the same stroke width, round caps, round joins and matching proportions.
- **Smooth edges at every size.** The icons are drawn at the real pixel size of the screen with smooth anti-aliased edges instead of thick overlapping lines and low-sided circles, so they stay sharp at every panel size, window size and screen density. No bitmap icons are used.
- **Better icon and label alignment.** Each sidebar icon and its label are centred as one group in the tile with one fixed gap between them.

# v2.14.2
- **Cleaner sliders.** The value capsules on the Speed, Wave and Winter pages now keep the number on the top line, next to the - and +, with a slim rail under it. The rail fills from violet to lilac (gold in Christmas) up to the value and carries a small white pill thumb, so the bar and thumb no longer cover the number. The rail and thumb are built from simple pieces, so their ends stay clean.
- **Cleaner update progress bar.** The updater's progress bar is a little slimmer and is built from a plain bar and two round caps. Its leading end stays a smooth curve at every width instead of drawing a thin spike.

# v2.14.1
- **Back to the purple look.** Classic, Frosted Glass and Liquid Glass now use Alt Flow's own violet palette again: near-black violet card, violet and lilac rim and sliders, violet title and switches. Only the Afterflow layout stays. The Christmas theme keeps its emerald, champagne gold and snow palette.
- **New sidebar icons.** Live shows a terminal window, Speed shows a stopwatch with speed lines, Modes shows three sliders, Wave shows a rising zigzag arrow, Saved shows a bookmark ribbon, and Winter keeps its snowflake. The close button has a violet rim instead of cyan.

# v2.14.0
- **New panel look.** Alt Flow now has the Afterflow-style layout: a dark glass card with a warm coral-to-green glowing rim, a left sidebar of icon pages with a gliding active tile, a two-tone gradient title, the assist status pill and a round lens close button. Pages use pill rows, gradient value sliders with a white knob, rounded mode tiles and a live log whose newest line is green with a `>` prompt.
- **Smoother motion.** The sidebar tile slides to the page you pick, the page content eases in, the card springs open and shrinks away when it closes, and taps keep their soft jiggle.
- **All four themes stay.** Classic, Frosted Glass, Liquid Glass and Christmas use the new layout. Settings, saved levels, the wave page, languages, the tutorial and the Christmas snow and decorations work as before.

# v2.13.4
- **More jiggle on every tap.** The soft bounce on panel controls is larger and lasts a little longer: a deeper dip, a stronger overshoot and a wider side-to-side tilt that rocks a few times before it settles. Wide rows still move less than small buttons.

# v2.13.3
- **Soft bounce on every tap.** Every button, switch, tab, stepper arrow and tile in the panel now gives a small soft bounce when you click or tap it: a quick dip, one gentle overshoot and a slight tilt that settles. It works in all four themes (Classic, Frosted Glass, Liquid Glass and Christmas) and plays through the panel's redraw right after the tap, so the bounce is not cut short.

# v2.13.2
- **Release notes are back in the update offer.** The offer card shows the latest release's notes in a small scroll box between the version line and **Later** / **Update**. Drag the box up to read on, or use the mouse wheel on a computer. A thin muted thumb on the right shows where you are when the notes are longer than the box, and the notes stay still when they fit. Long notes are kept in full instead of being cut at a fixed length.
- **The notes box scrolls the right way.** The earlier card ignored an upward drag, so the text looked stuck at the top. The box now follows your finger down to the end of the notes.
- **Clean finish for the countdown bar.** The bar now ends fully empty when the restart countdown reaches zero, with no small piece left behind. The short violet rule at the top left of each card is a crisp straight bar instead of a tiny rounded one.

# v2.13.1
- **Release notes removed from the update offer.** The offer card is now a short panel: the title, the version line, and **Later** / **Update**. It no longer shows the release text or a scroll area.
- **Quieter updater card.** The card follows one 4-unit grid and one left text line. Text is left-aligned, the big figure sits on the right like an instrument readout, and the hairlines are faint white instead of violet. The anodized-violet accent is kept to three places: the short rule at the top left, the big figure, and the progress fill. **Update** is now off-white with dark text, and **Later** is a quiet graphene button. The bar is thinner (8 units) and the bright leading head is gone.
- **Install v2.13.0 or newer to see the new look.** The updater runs from the copy installed in the game. A copy of v2.12.0 still draws the old alert, the old value bars and the darker ink once, when it offers this update. After you install this version, later offers use the new card.

# v2.13.0
- **New updater look.** The update offer, the download screen and the restart countdown now share one card: a graphene-gray panel with a thin anodized-violet rule at the top, an anodized-violet progress fill, quiet hairlines and one accent. It replaces the stock alert and the dark-blue band with the red text. The offer shows the version line, the release notes in a scroll area when they are long, and **Later** / **Update** buttons; the three new words are translated in all nine languages.
- **Smooth download motion.** The big percentage figure counts up along a smoothed value, the progress bar glides toward each new amount with a brighter leading head, and the size and speed lines update quietly under it. Until the total size arrives, a short violet pill drifts back and forth inside the track. The card settles in with one short scale and no bounce.
- **Smooth restart countdown.** After the install, the bar drains smoothly from full to empty over three seconds; each new digit of 3, 2, 1 eases in with a short scale and fade, and the localized countdown sentence changes with it. Tapping still cancels during the download and still closes the card after an error or a cancel.
- **Cleaner value bars.** The fill bar inside every stepper capsule (Speed, Modes, Wave and the Winter page) now has a rounded half-circle end at every value, with a small inset that keeps the capsule rim visible. Small values show a clean dot instead of a flat cut; this covers Trigger CPS and all snow sliders.
- **Softer ink on gold.** The dark text on gold pills and switch knobs in the Christmas theme is a soft dark emerald instead of near-black, so it sits with the emerald and champagne palette and stays readable.

# v2.12.0
- **Christmas Wonderland theme.** A fourth choice on the Theme row, next to Classic, Frosted and Liquid. It keeps the panel's layout and every existing control, and adds a seasonal layer: deep emerald surfaces, champagne gold accents, rich Christmas red used sparingly, snow-white text and icy blue hints. Classic, Frosted Glass and Liquid Glass are unchanged.
- **Works with both glass looks.** Christmas reuses the existing GPU glass pipeline in either the **Liquid** or the **Frosted** look (pick it under **Glass** on the Winter page; choosing Christmas from a glass theme carries that look over). A small extra layer in the same lens shader adds a champagne-gold diagonal sheen, a warm crown light and a faint icy tint. No second blur renderer, no extra pass, no extra capture.
- **Interactive snowfall.** A native C++ simulation inside the card: a fixed pool of up to 400 flakes in five kinds (tiny distant snow, soft flakes, large foreground flakes, detailed six-arm crystals and occasional glowing flakes), delta-time motion, smooth side-to-side wind that reverses on its own, per-flake sway and spin, gentle fade-in as flakes enter from above and recycling when they leave, so the count stays steady over long sessions. The pointer nudges nearby flakes on desktop; the last touch does the same on phones. Wind and sway never need a pointer, so Android gets the full effect without touch. Snow is clipped to the rounded card and never covers gameplay or controls.
- **Four intensity presets that blend smoothly.** Gentle, Classic, Heavy and Blizzard change the flake count, falling speed and wind by multiplier, so switching preset grows or thins the pool over a moment instead of resetting every flake. Flakes already on screen keep falling.
- **Winter page.** The Christmas theme adds a sixth tab, **Winter**, with Snowfall, Snow motion, the four presets, the glass look, Density, Fall speed, Wind, Flake size, Opacity, animation Quality (Low, Medium, High), Fairy lights and Decorations. All of it saves at once in the mod's saved data, persists across restarts, and is not part of per-level profiles. Other themes do not show the page, and their tabs and settings are unchanged.
- **Fairy lights and decorations.** A lightweight evergreen garland with twelve warm bulbs (two red), a gold crown star, two hanging ornaments (gold and emerald), a quiet champagne ribbon with a small holly sprig, a thin snow line on the top rim, soft warm and icy light behind the header and occasional glints along the margins. Bulb halos and glints pulse gently; both can be switched off. Everything sits under the labels and controls, clear of every button.
- **One draw call, safe fallbacks.** The snow renders through one GLSL ES 1.00 program and one batched draw call over a preallocated vertex buffer: no textures, no per-frame allocations, no sprites. If a device's shader cannot build, flat flakes are drawn instead. If the panel runs clearly below 26 fps, the snow drops one quality step for that session without changing the saved setting. The program is rebuilt after a lost GL context, and the snow and lights stop when the panel closes.
- **English and translated.** The new theme name, Winter tab, labels, presets, quality words, hint and Glass label are translated in all nine languages; new translations stay in the bundled fonts.

# v2.11.1
- **Updater fallback when GitHub's API is unavailable.** If the releases API request fails or is rate-limited (GitHub allows 60 calls an hour per address without a login), Alt Flow now reads the public releases feed (`releases.atom`) instead and offers the update with the right package for the game version. The feed has no such limit. The update offer still shows release notes when the API answers; through the feed it shows the version numbers.
- **Clearer updater log.** A failed API check now logs that the release feed is being tried, so the Geode log shows why there was a delay or no popup.
- **Update popup text fits the box.** Release notes are now wrapped at 60 characters and drawn at 0.8 scale, so long lines stay inside the alert box. Geometry Dash's scrolling alert wraps text wider than its frame at scale 1.
- **Localized last updater error.** The "not a mod file" download error now follows the picked language too.

# v2.11.0
- **Nine languages.** A new **Language** setting under **General** translates Alt Flow into Portuguese (Brazil), Spanish, Russian, German, French, Italian, Polish and Turkish. English stays the default.
- **What is translated.** The whole control panel (tabs, Live status and activity feed, Speed, Modes, Wave, Saved levels, hints, theme names and buttons), every tutorial step, Geode notifications, event-log lines, the CPS label in the level and the updater's download progress, errors and restart countdown. Switch modes, logs and saved values stay unchanged, so profiles and settings carry over.
- **Bundled Noto Sans fonts.** English keeps Geometry Dash's own fonts and the original look. Other languages use bundled Noto Sans Regular and SemiBold bitmap fonts with Latin accents, Latin Extended-A and Cyrillic, so translated text draws cleanly instead of showing blank glyphs. The fonts are under the SIL Open Font License 1.1 (see `THIRD_PARTY_NOTICES.md`).
- **What stays English.** The update offer popup (Dismiss / Update), the release notes and Geode's own settings window stay in English, because Geometry Dash's alert layer and settings labels use ASCII-only fonts.
- **Panel updates at once.** Changing the language rebuilds the open panel within a moment and resets its font measurements; the CPS label switches its font on the next frame. The tutorial keeps its short three-line layout in every language.

# v2.10.0
- **Saved levels page.** A new **Saved** tab lists every level that has its own saved settings, with its trigger CPS. Delete one level with two taps on **Delete**, or clear every saved level with two taps on **Clear all**. Deleting the level you are in resets it to the default settings; the default stays as you set it.
- **Release notes in the update offer.** The update popup now shows what is new in the new version, from the GitHub release notes. Long notes scroll. If a release has no notes, the popup still shows the version numbers.

# v2.9.0
- **Motion blur on the tutorial cursor.** As the pointer glides to the next control, a soft trail of fading copies follows behind it and matches its direction. The trail fades away when the pointer rests.

# v2.8.9
- **Small UI polish.** The speed page labels now use sentence case ("Behavior", "CPS by mode"), the switch reads "On" and "Off", and the CPS captions read "Your CPS" and "Assist CPS".
- **Muted text is easier to read.** The muted text and icon color is lighter, so small labels reach about 5:1 contrast on the cards.
- **No exclamation mark in the update message.** It now reads "Update complete. Restarting in ...".

# v2.8.8
- **Fixed: the tutorial pointer pointed the wrong way on some steps.** The arrow now flips to match its corner, so its tip always points at the highlighted control.
- **Fixed: the tutorial pointer hid behind the card text.** The pointer now draws above the tutorial card and picks the corner with the least overlap with the card.
- **The update offer says "Alt Flow is Outdated".** It now shows for any older version, including short old version numbers like v2.7 or v1.

# v2.8.7
- **Update check details in the Geode log.** The updater now logs the installed version, the latest GitHub tag, the chosen package and any failure. This makes a silent check easy to diagnose.

# v2.8.6
- **Fixed: the in-game update check could stay off.** The v2.8.3 downgrade helper turned **Check for updates** off when it installed v2.7.0. After the normal updater came back in v2.8.4, that saved off value made it stay quiet when the game opened. Alt Flow now turns the check back on one time after updating to v2.8.6; after that the setting works as you set it.

# v2.8.5
- **Tutorial cursor included in the package.** v2.8.4 built the pointer code but left `cursor.png` out of the `.geode` file, so no pointer showed. The cursor image, the Bibata source SVG and its license are now listed in `mod.json` resources and packaged.

# v2.8.4
- **Tutorial cursor.** The tutorial now shows a pointer from Bibata Cursor (modern `left_ptr`) that points at the control the step talks about. It glides to each new highlight, bobs gently, and stays hidden on the first and last cards.
- **Normal updates are back.** The mandatory downgrade notice from v2.8.3 is removed. The updater again checks GitHub for a newer release when **Check for updates** is on.
- **Bibata credit.** The cursor is rendered from Bibata Cursor (GPL-3.0); see `THIRD_PARTY_NOTICES.md`. The source SVG and its license are packaged with the mod.

# v2.8.3
- **Mandatory downgrade notice.** When Geometry Dash opens, Alt Flow now shows a notice: "A recent update I did didn't go well, and please downgrade, so you could have a working Altflow." It has one button, **Downgrade**, and no Dismiss button.
- **Downgrade installs the working old release.** Downgrade downloads the matching v2.7.0 package for Geometry Dash 2.2091 or 2.2081, shows the download progress with Downgrade wording, replaces the mod file safely, turns off automatic update checks so the game does not offer this helper again, and restarts Geometry Dash.

# v2.8.2
- **Back to the old panel.** The Spatial Glass panel from v2.8.0 and v2.8.1 is removed. The panel is back to the v2.7.0 look and layout, with **Classic**, **Frosted Glass** and **Liquid Glass** picked from the Theme row under the tabs.
- **Everything else stays.** All tabs, settings, level profiles, the tutorial, panel dragging, both Geometry Dash targets and all five platforms are the same as v2.7.0.
- **Saved themes.** A saved Classic, Frosted Glass or Liquid Glass choice keeps working. A fresh install starts on Classic, and the old Glass setting maps to Liquid Glass.

# v2.7.0
- **Three panel themes, picked in the panel.** A new Theme row under the tabs switches between **Classic** (the original flat dark card), **Frosted Glass** (translucent surfaces over one GPU blur of the paused game, with soft highlights, borders and rounded corners) and **Liquid Glass** (the existing refraction and distortion, unchanged). The choice is saved in the mod's saved data at once, applies to the open panel immediately, and comes back after a restart. The whole card stays draggable and glass follows it while you drag; Per-Level Profiles still hold gameplay settings only.
- **Frosted Glass is GPU only.** It reuses the same single capture, two-round 13-tap blur and shader program as Liquid Glass, with no extra pass, no CPU blur and no readback, so Android performance stays close to Liquid Glass.
- **Theme moved out of Geode settings.** The old Theme setting is gone from the mod's settings; pick the look in the panel instead. If you used the old Glass setting, choose Frosted Glass or Liquid Glass there once.
- **Glass attribution.** The lens maths follows OverShifted/LiquidGlass (MIT, Copyright (c) 2026 Sepehr Kalanaki) and Afterflow's glass pipeline; see `THIRD_PARTY_NOTICES.md`.

# v2.6.1
- **Controllable wave fixes.** Fast steady taps (including 18-45 cps) now read the hold share without ripple, and a change in tap speed settles within a few clicks. The pulse train re-anchors safely if the game's tick counter restarts or moves back. Tests now cover fast taps, rate changes, rollback and the 64-edge click history, with steady steering checked within 0.02 over whole pulse cycles.
- **Cleaner hand-back and two-player behavior.** Assist state now clears on level restart, completion, quit and exit without sending a stray release. Player 2 Jumps pass through untouched and the assist controls Player 1 only.
- **Settings and profiles.** Panel and settings changes reach an active assist without another Jump press. Default profile changes made outside a level are saved before entering a level, and a profile is marked saved only after the save succeeds. Upside-down controllable-wave labels now show the real screen direction, and the CPS label rebuilds only when its text changes.
- **Glass fixes.** Flat fallback colours now match the glass floor and tint, and its geometry is cached. Fixed reversed glow edges, safe normal and angle handling, and matching `u_size` precision for GLES2 shaders. A lost GL context is detected and rebuilt instead of drawing stale handles. The dimmed Wave angle stepper no longer accepts taps.
- **Profile store hardening.** Corrupt, truncated, oversized or over-limit profile data is rejected cleanly instead of applying part of it. Profile names are cut on valid UTF-8 boundaries.
- **Safer updater.** Update checks and downloads now time out, and a download can be cancelled by tapping the update screen. Downloads are checked as ZIP packages with a `mod.json`, written to a temporary file, verified, and swapped in with backup and rollback. Overlapping update checks are ignored.
- **Release tooling and checks.** GD 2.2081 builds stay optional when `SKIP_GD_2081=true`, and the release publishes only packages that built. Tag releases verify the tag against `mod.json` and use that version's changelog section. Workflows use least-privilege permissions and pinned action commits. Preflight now checks real project and tool rules, and package checks validate ELF ABI (including Android AArch64), PE and Mach-O binaries.

# v2.6.0
- **Controllable wave, rebuilt for direct steering.** Your own clicks now set the wave's hold share directly, measured over a sliding window one of your clicks long: even clicks fly level, holding longer climbs, shorter falls, all the way to a full climb or a full fall. Every value in between is available in proportion, so a small change gives a small correction.
- The old version turned your clicks into three fixed directions (up, level or down at the Wave angle) and needed two clicks in a row past a threshold on a slowed-down hold ratio. It also took a long hold (how you climb) for "stopped spamming" and handed control back mid-climb. The new controller has no steps, thresholds or streaks; it responds while your finger is still down, and hands back only when your finger rests in one state (full hold or full release), once the wave already flies that way, so nothing jumps.
- Steering keeps the steady Wave CPS: one pulse per period on the tick grid, the hold length carries its rounding to the next pulse so the average slope is exact, and a pulse can grow to a whole period or shrink to nothing at the ends of the range. It works at any Wave CPS and at other tick rates (physics bypass).
- Wave angle now only applies to the automatic Up and Down paths; Controllable wave reaches the full wave angle by itself. The Wave page dims Angle while Controllable wave is on.
- Checked on a model of the wave on the 240-ticks-a-second grid, against the old controller: steady slopes stay within 0.02 of what the clicks ask for (the old one only had level, +20° and -20°), small changes like 55% instead of 50% now work (the old one ignored them), a change in clicking shows about four times sooner (around 0.1 s instead of 0.4 s at 10 clicks a second), and rapid changes follow instead of staying level.

# v2.5.2
- Fixed: the Live page could still show no **Save** and **Reset level** button in a level. The buttons now appear whenever a level is open, and Save takes the level's profile at that moment if the level did not start one.
- The Live page now shows the running version under the tabs when it has no level profile to show, for example "Open this from the pause menu  v2.5.2". A screenshot then shows which build the game loaded.

# v2.5.1
- Fixed: the Live page could show no **Save** and **Reset level** button while a level was running. The level profile now starts on the first frame of the level, so it no longer depends on one setup call that some builds skip or make too early. The CPS label and the warning about an old copy start the same way.

# v2.5.0
- New per-level profiles: Alt Flow remembers the gameplay settings of each level and applies them again when you return. The settings you change in the panel save to that level by themselves. The Live page has **Save** and **Reset level**; Reset asks for a second tap so it cannot wipe a profile by accident.
- A level is identified by its level ID and its classic/platformer flag, not by its name. Levels saved on your device have their own set of IDs, so a local level cannot take an online level's profile; a level that was never saved uses a hash of its level data. Two levels with the same name, or the classic and platformer versions of one level, cannot share or overwrite each other's profile.
- Levels with no saved profile use the default settings: what you have configured outside a level. Changes made in the menu become the new default. Profiles are stored in the mod's saved data, survive a restart, and a broken profile file is backed up instead of crashing or wiping the other profiles.

# v2.4.0
- The panel can be picked up and moved with a finger or the mouse. Grab it anywhere except on a button, a stepper, a switch or a tile; the drag dots in the header show the handle, and the tour now points at them. The whole card, with its glass, buttons and text, moves together and stays fully on screen at any size. A second finger never takes the card from the one moving it.
- The card remembers where you left it, as a share of the screen, so it comes back there after a restart or a rotation. The round target button next to the switch puts it back in the middle.
- The Liquid Glass moves with the card: the blur, the refraction at the rim and the edge light stay on the glass at its new place, over the real paused game behind it. The glass is not captured again while you drag, so there is no frozen picture, stretch or ghost at the old place. Classic moves the same way without the glass.
- A short spring follows the release, so the card settles into place instead of stopping dead.

# v2.3.1
- Glass now covers the whole panel. Rows, the tab bar, the status card, the value capsules and the footer buttons are clear glass over the blurred game; only small, roughly square controls (switches, the round help and close buttons, the small pills) frost to the panel colour so their labels stay readable. Before, every 22-point row counted as a small control and came out almost solid.
- A shader that fails to compile or link now falls back to the flat card and logs the vertex, fragment and link messages. Before, Cocos reported success in a release build, so the panel drew nothing instead of falling back.
- A failed capture now waits longer before it tries again (up to about 11 seconds) instead of grabbing the whole screen and blurring it four times every half second, and it says why it failed.
- A tap or drag on a phone now steers the glass edge light like the cursor does. The tutorial card's buttons press their own glass control, not a point in the main panel.
- Pressing a row no longer lifts or squashes the whole row; only the small control under the pointer moves.

# v2.3.0
- New **Theme** selector under Panel: **Classic** keeps the original flat panel, **Glass** turns every surface into real GPU Liquid Glass. The old Liquid Glass UI switch becomes this selector; if it was on, Glass stays on.
- Glass now follows Afterflow's pipeline: one capture of the paused game, two rounds of horizontal and vertical 13-tap Gaussian blur, then a superellipse lens shader on the card, rows, buttons, tiles, tabs and the tutorial card. Each surface refracts the backdrop at its rim, has the graded edge light and a lit inner rim, and small controls frost the panel instead of the level.
- The pointer steers the edge light, and glass controls lift under the cursor. A tap gives the card its spring squash. Classic does not move.
- Shader compilation and the capture stay on a main-thread tick. If either fails, every surface falls back to a flat translucent shape and the panel stays readable.
- The panel still captures the paused scene with its own UI hidden, so it never shows itself. Nothing is written to disk.

# v2.2.0
- New **Liquid Glass UI** setting under Panel, off by default. Turn it on to make the panel a real glass lens: the paused game behind it is captured once, blurred on the GPU and bent at the rounded edge, with a lit rim and a soft reflection. It changes right away, even with the panel open, and the setting is remembered.
- The glass is drawn by a shader, so it follows the card at any screen size and aspect ratio. If a device cannot run the shader, the panel falls back to a flat see-through card instead of disappearing.
- In glass mode, the card has spring physics: a button tap gives it a small squash, and on desktop the cursor lifts it slightly. Classic does not move.
- The old Theme setting is replaced by Liquid Glass UI.

# v2.1.0
- New Theme setting under Panel: **glass** (default) blurs the game behind the panel, so the card is real see-through glass with a lit top edge, soft reflections and thin white rows. The picture fades in when the panel opens. **classic** is the flat dark card from before.
- The theme changes right away, even with the panel open, and is remembered after a restart.
- Fixed the updater on GD 2.2081 downloading the 2.2091 package. It now picks the package that matches your game version.

# v2.0.1
- Faster hand-back: when you stop spamming, control now comes back about 40% sooner (for example about 62 ms instead of 104 ms at 15 CPS, and 50 ms instead of 79 ms at 20 CPS). It is judged from your own click rhythm: when your next click is overdue it lets go, and if you press and keep holding it lets go as soon as the hold runs longer than your usual clicks. This covers the straight wave and the ascending and descending wave alike.
- New setting Hand-back speed: *quick* (default) or *original*. A very uneven spammer can now occasionally get let go of mid-spam (the assist takes over again on the next click); if that happens to you, choose *original*, which is exactly the previous timing.

# v2.0.0
- Ported to Geometry Dash 2.2091 and Geode v6. The mod ID is now `lumin.altflow` (the file is `lumin.altflow.geode`): delete the old `alternate.altflow.geode`, and settings start fresh.
- Fixed the click rate: ascending and descending wave spam could click much faster than the CPS you set. Clicks are now paced against the game's real tick rate, and the Live page shows what is really being sent if it ever differs from your setting.
- New Controllable wave (off by default): steer the wave by how you click. Hold longer to climb, shorter to fall, even to stay level. The automatic Wave path settings stay for anyone who doesn't want it.
- The pause-menu button is now the Alt Flow logo, a small square you can drag anywhere. It remembers where you left it.
- New updater: when the game starts it checks GitHub for a newer release and offers to install it (Dismiss / Update, with a download bar and an automatic restart). Turn it off with Check for updates.

# v1.9.0
- Ascending and descending wave spam. New Wave page: pick Level, Up or Down and an angle from 5 to 35 degrees. Up and Down keep your CPS and tilt the zigzag; Level works as before.
- The Live page says Climbing or Falling while the assist flies a tilted wave.

# v1.8.2
- Modes page shows your own icons in your own colors on every tile, including modes that are off.

# v1.8.1
- Modes page is back to plain icon tiles (your own icons, no badges), in the new dark violet style.

# v1.8.0
- New control panel design: a clean dark card in the logo's violet, with a switch, segmented pages and an activity feed. It uses GD's own fonts.
- Developer name is now Lumin.
- Removed the panel color, glow and text size settings (the new design has one look). Panel size stays.

# v1.7.0
- Renamed from Voidius to **Alt Flow**. The mod id is now `alternate.altflow`, so settings start fresh.
- New icon.
- Builds for Android 32-bit (ARMv7) and Android 64-bit (ARM64), next to Windows.
- The control panel also opens from an **alt flow** button in the pause menu, so phones can use it (F5 still works on PC).
