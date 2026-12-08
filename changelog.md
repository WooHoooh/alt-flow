# v1.14.0
- Ported to Geometry Dash 2.2091 and Geode v6. The mod ID is now `lumin.altflow` (the file is `lumin.altflow.geode`): delete the old `alternate.altflow.geode`, and settings start fresh.
- Windows, macOS, iOS (JIT and JIT-less), Android 64-bit and Android 32-bit build from the one workflow, for Geometry Dash 2.2091 and 2.2081. A push to main publishes the release for the version in mod.json; pushing a tag rebuilds it from scratch.
- Fixed the click rate: the wave spam could click much faster than the CPS you set. Clicks are now paced against the game's real tick rate, and the Live page shows what is really being sent if it ever differs from your setting.
- New Controllable wave (on by default): steer the wave by how you click. Hold longer to climb, shorter to fall, even to stay level. The automatic Wave path settings stay for anyone who doesn't want it.
- Wave spam can no longer climb away while you spam. The height you take over at is the one it holds: Level stays there instead of following Go straight upward, and Up climbs from it and levels off a little over half the screen higher, at the angle you pick. It can't stack up between takeovers, and a faster spam never turns into a faster climb.
- New Wave distance setting: how far a path may travel from where it started, in waves. A climb leans at your angle until it has used that up, so a short distance is a tight, steep climb and a long one is a shallow one, and it is also capped at a little over half the screen so a path always parks in view.
- The wave spam is rebuilt from scratch. Your spam rate still sets the click rate, and Level, Up and Down still pick the path, but what the wave does is now measured and steered instead of assumed: it reads how steep the wave really is as it flies, so the trail is the angle you set on a normal wave and on a mini one alike, and Upside down needs no special case.
- Every click is flown whole. A click always presses and always releases before the next one starts, so a path that changes shape never leaves a click half-cut.
- Handing back is clean. When the assist lets go, the release that ends its own click goes into the game's queue directly, so nothing it did stays behind to land on top of your next tap. That is the feeling of a button that is stuck, and it is fixed at the source.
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
