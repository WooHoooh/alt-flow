# Alt Flow

Spam the jump button at or above **Trigger CPS** (default 8) and the assist takes over: it clicks at a perfectly steady rate you choose, measured in real time. The click that starts it counts as its first click, so there's no gap. Your own clicks only keep it running. Stop spamming (or hold the button) and control comes back quickly, judged from your own click rhythm (around 60 ms at 15 CPS), with the button matching whether you're holding it.

## Control panel
Open it with the **Alt Flow logo** in the pause menu (any device, including phones) or **F5** on PC. The logo is a small square you can **drag anywhere** on the pause screen; it stays where you leave it. Tap it to open the panel.

The panel has a spatial glass layout: a floating pill tab bar, deep navy cards, teal accents, animated switches, slim sliders and clean Poppins typography.

- **Live:** your CPS, what the assist is doing right now, and an activity feed of every takeover and hand-back.
- **Speed:** drag the sliders for trigger CPS, hold % and the CPS for each gamemode; use the switches for go straight, quick start and match my speed.
- **Modes:** tap the gamemodes it should help in (ship, wave, UFO and swing by default).
- **Wave:** ascending and descending wave spam, automatic or steered by you (see below).

The **Theme** control inside the panel picks **Classic** (flat deep-navy cards), **Frosted Glass** (the cards over a GPU blur of the paused game) or **Liquid Glass** (the same blur with subtle edge refraction, light colour fringing near edges and a top-left glass highlight). New installs start on Liquid Glass. The change is immediate, applies while the panel is open, is saved automatically and comes back after a restart. The theme is not in the mod's settings and is not part of per-level profiles. Inner cards stay as lightweight dark fills to keep the panel fast.

The switch at the top turns the assist on and off (F7 does too on PC). The first time you open the panel a short tour walks through the controls. Replay it any time with the **?** button or the **Replay tutorial** setting. **Recommended** on the Speed page puts every speed and mode back to the recommended setup. **Panel size** is in the mod's settings.

## Wave: automatic or controllable
- **Controllable wave (off by default = normal):** turn it on and *you* steer the wave directly while the assist keeps your CPS steady. The wave follows the hold share of your own clicks over the last click: about even taps fly **level**, hold each click longer to **climb**, shorter to **fall**, and the slope grows in proportion all the way to a full climb (keep holding) or a full fall (let go). It responds while your finger is still down, and hands back when your finger rests in one state. **Wave angle** is not used here; it belongs to the automatic Up and Down paths.
- **Wave path (when Controllable wave is off):** *Level* is the normal wave spam (it follows Go straight). *Up* and *Down* tilt the zigzag so the trail climbs or falls at the angle you pick, at the same CPS. All of this works with gravity flipped and on a mini wave.

## What the settings do
- **Go straight (on by default):** in ship, wave, ufo and swing it holds the height you started spamming at, so you fly flat. Turn it off for a fixed rhythm that can drift up or down.
- **Speed per mode:** ship 20, wave 15, ufo 12, swing 12, others 10 CPS by default.
- **Match my speed:** instead of fixed speeds, spam at the rate you're clicking, just perfectly even.
- **Hold %:** how much of each click is held down.
- **Quick start:** kick in after 2 fast clicks instead of 3.
- **Hand-back speed:** *quick* (default) gives you control back about 40% sooner after you stop spamming. *original* is the older, slower hand-back; pick it if a very uneven spam ever gets cut out mid-spam.
- **CPS on screen (Show CPS):** your clicks per second in the bottom-left corner, green while the assist is spamming.
- **Check for updates:** when the game starts, Alt Flow looks for a newer release on GitHub. If there is one, a popup offers to install it and restart the game.

## Platforms
Geometry Dash 2.2091 (Geode v6) and 2.2081 (Geode v5), each for Windows, macOS (Apple Silicon and Intel), iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

The panel uses Poppins Regular and SemiBold bitmap fonts under the SIL Open Font License 1.1 (see `resources/OFL.txt`). Glass shading adapts OverShifted/LiquidGlass (MIT); see `THIRD_PARTY_NOTICES.md`.

If you used an older version, delete `alternate.altflow.geode` from your mods folder: this one is `lumin.altflow.geode`, and two copies would click at once.

Designed to run alongside afterflow.

This is a cheat. Don't submit runs made with it to leaderboards or lists.
