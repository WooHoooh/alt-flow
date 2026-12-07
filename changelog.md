# v1.14.0
- The wave spam is rebuilt from scratch. Your spam rate still sets the click rate, and Level, Up and Down still pick the path, but what the wave does is now **measured** and steered instead of assumed: it reads how steep the wave really is as it flies, so the trail is the angle you set on a normal wave and on a mini one alike, and Upside down needs no special case.
- The runaway is gone for good. A path is now a **distance**, not a timer: Up and Down lean at your angle until the wave has covered **Wave distance** (Wave page, 3 waves by default) and then they level off. Keeping the button spammed can never send it climbing off the screen, and a level path never accumulates height between takeovers.
- Every click is flown whole. A click always presses and always releases before the next one starts, so a path that changes shape never leaves a click half-cut.
- Handing back is clean. When the assist lets go, the release that ends its own click goes into the game's queue directly, so nothing it did stays behind to land on top of your next tap. That is the feeling of a button that is stuck, and it is fixed at the source.
- The Wave page shows what the wave is doing while it flies: how much of each click it is holding and how far along its path it is.
- Climb time is replaced by Wave distance, and Speed no longer changes how a wave flies: your hitbox has no business being decided by which speed you spam at.
# v1.13.0
- The wave on Match your speed cannot run away anymore: it may climb for **Climb time** seconds (Wave page, 3 by default) and then it holds the height it reached, so it stops going up instead of climbing forever.
- Match your speed on a level wave copies your own click pattern, so the wave goes up when you hold the button more and stops when you stop.
- Holding the button down for a moment hands control back right away.
- The pause menu button is the mod's own icon now, and the panel shows the same icon in its header instead of the drawn mark.

# v1.12.0
- Fixed the wave on Match your speed: it no longer climbs forever on its own. It copies your click pattern now, so the wave goes up when you hold the button more (the way you spam to climb), keeps the shape of your own spam, and stops when you stop.
- Holding the button down for a moment hands control back right away, instead of waiting for the spam to time out.
- The pause menu button is the mod's own icon now, and the panel shows the same icon in its header instead of the drawn mark.
- New logo: the icon on the repo root is `altflow.png`, and the build turns it into the packaged `logo.png`.

# v1.11.0
- Match my speed now makes the wave climb in tight steps: it goes up while the dip between the climbs stays small, so the wave gets smaller as it climbs. It works on the level wave path too, and a wave path that says down still goes down.

# v1.10.0
- iOS support (JIT and JIT-less) and macOS support. The one .geode now holds Windows, macOS, iOS, Android 64-bit and Android 32-bit.
- Now builds for Geometry Dash 2.2091 (Geode 6.x) and 2.2081 (Geode 5.x). The Actions tab gives you both packages: **Alt Flow** and **Alt Flow GD 2.2081**.
- The iOS binary is signed when it is built, so the loader can load it, and the package is merged without zstd, which the iOS loader cannot read.
- Added the missing test file the README talks about: `tests/assist_test.cpp`.
- The package is checked after every build: every platform has to be in it, and it must not be zstd compressed.
- Releases are made by GitHub Actions: a push to main publishes the release for the version in mod.json, and pushing a tag (v1.10.0) runs the release workflow from scratch. Both packages are attached: `lumin.altflow.geode` (2.2091) and `lumin.altflow-2.2081.geode` (2.2081).
- The mod id is now `lumin.altflow` (it was `alternate.altflow`), so the package is called `lumin.altflow.geode` and the settings start fresh for everyone.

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