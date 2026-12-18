# v2.8.1
- **Panel runtime fixes.** The panel now waits for a held button, an active slider drag or a card drag to end before it rebuilds, so a Live update, timer or multi-touch tap cannot replace a control under a finger. An outside tap closes the panel when the finger lifts, not on touch-down, and a second finger cannot drag or close the card while a button is held.
- **Font fallback without crashes.** Before loading the bundled Poppins fonts, the panel checks that both the `.fnt` file and its PNG page exist, because Cocos 2.2's bitmap-font loader can assert or free a label twice when a font file is missing. If a font is missing, the panel uses Geometry Dash's own fonts instead.
- **Glass runtime hardening.** Glass captures now check that each render buffer is complete before drawing, free the previous backdrop before allocating a new one, turn off leftover scissor, depth-test and colour-mask state and restore it afterwards, and unbind the backdrop texture after drawing. A phone that runs out of GPU memory falls back to the flat panel.
- **Small screens and safe areas.** The press and hover spring no longer pushes the panel past the screen edge on narrow displays, a tiny or minimised window can no longer give the panel a negative scale, dragging keeps the panel inside the device safe area near notches and home bars, and the theme segments and tutorial buttons have taller tap targets.

# v2.8.0
- **New Spatial Glass UI.** The panel is rebuilt from the ground up with deep navy cards (`#0B1120` and `#0F172A`), teal/cyan accents (`#2DD4BF`), thin glass borders, white titles and muted slate descriptions. A floating pill tab bar has a sliding active pill, feature cards group each page, toggles have a sliding thumb with a teal glow, and sliders replace the old plus/minus steppers for speeds, hold percent and wave angle. The panel still uses the same Live, Speed, Modes and Wave pages, Per-Level Profiles, tutorial, panel dragging and every existing setting.
- **Poppins typography.** The panel uses bundled Poppins Regular and SemiBold bitmap fonts, with GD fonts as a fallback. The fonts are under the SIL Open Font License 1.1; see `resources/OFL.txt` and `THIRD_PARTY_NOTICES.md`.
- **Glass shaders upgraded.** Frosted and Liquid Glass share a GPU-only Dual Kawase blur (two downsamples and two upsamples) with clamped texel sampling, replacing the old blur chain. Liquid Glass adds subtler edge refraction, delicate RGB dispersion only near rounded edges and highlights, and a crisp directional top-left cut-glass rim with a soft inner sheen. Frosted Glass uses the same blur and directional rim without refraction or colour dispersion. Shaders keep mobile precision fallbacks and guarded GL draw counting; inner cards stay lightweight flat fills instead of adding more blur passes.
- **Liquid Glass is the new default.** New installs start on Liquid Glass. Classic (flat deep-navy spatial cards), Frosted Glass and Liquid Glass can still be picked in the Theme control inside the panel; the choice saves at once and returns after a restart. The theme is not in Geode settings and not part of per-level profiles. Saved `classic`, `frosted` and `liquid` values keep their look; old `glass` values and the old `ui-glass` switch map to Liquid Glass, and unknown values fall back to Classic.
- **Platforms.** The release still builds Geometry Dash 2.2091 (Geode 6.x) and Geometry Dash 2.2081 (Geode 5.x), each for Windows, macOS (Apple Silicon and Intel), iOS, Android 64-bit and Android 32-bit.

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
