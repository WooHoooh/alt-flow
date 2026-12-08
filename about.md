# Alt Flow

Spam the jump button at or above **Trigger CPS** (default 8) and the assist takes over: it clicks at a perfectly steady rate you choose, lined up to Geometry Dash's 240 ticks per second. The click that starts it counts as its first click, so there's no gap. Your own clicks only keep it running. Stop spamming, or hold the button down for a moment, and control comes back within about 1.5 of your own click intervals, with the button matching whether you're holding it.

## Control panel
Open it with **F5** (PC) or the **Alt Flow logo** in the pause menu (any device, including phones). The logo is a small square you can **drag anywhere** on the pause screen; it stays where you leave it. Tap it to open the panel.

- **Live:** your CPS, what the assist is doing right now, and an activity feed of every takeover and hand-back.
- **Speed:** trigger CPS, hold %, go straight, quick start, match my speed, and the CPS for each gamemode.
- **Modes:** tap the gamemodes it should help in (ship, wave, UFO and swing by default).
- **Wave:** the wave spam holds your height, or climbs and falls at an angle you pick, automatic or steered by you (see below).

The switch at the top turns the assist on and off (F7 does too on PC). The first time you open the panel a short tour walks through the controls. Replay it any time with the **?** button or the **Replay tutorial** setting. **Recommended** on the Speed page puts every speed and mode back to the recommended setup. **Panel size** is in the mod's settings.

## Wave: it never spams you upward
Spamming the wave never carries you up the screen. The height you took over at is the one the spam holds: a level path stays there, and **Up** climbs from it, so nothing stacks up from one takeover to the next. Clicks stay whole (every one is pressed and released) and a climb **levels off** a little over half the screen above where it started, at the angle you pick, so it parks instead of running away.
- **Controllable wave (on by default):** *you* steer the wave by how you click while the assist keeps your CPS steady. Hold each click a bit longer than you release it to **climb**, a bit shorter to **fall**, about even to **stay level**. **Wave angle** is how steep it tilts.
- **Wave path (when Controllable wave is off):** *Level* holds the height you took over at. *Up* and *Down* tilt the zigzag so the trail climbs or falls at the angle you pick, at the same CPS. All of this works with gravity flipped and on a mini wave.
- **Wave distance:** how far a climb or a fall may travel from where it started, in waves. Up and Down lean at your angle until they have used it up, so a short distance is a tight, steep climb and a long one is a shallow climb that lasts longer. It is also capped at a little over half the screen, so a path always parks in view.

## What the settings do
- **Go straight (on by default):** in ship, wave, ufo and swing it holds the height you started spamming at, so you fly flat. Turn it off for a fixed rhythm that can drift up or down.
- **Speed per mode:** ship 20, wave 15, ufo 12, swing 12, others 10 CPS by default.
- **Match my speed:** instead of fixed speeds, spam at the rate you're clicking, just perfectly even. On a wave it flies the Wave path you pick either way, so the trail is your angle, not your spam.
- **Hold %:** how much of each click is held down.
- **Quick start:** kick in after 2 fast clicks instead of 3.
- **CPS on screen (Show CPS):** your clicks per second in the bottom-left corner, green while the assist is spamming.
- **Check for updates:** when the game starts, Alt Flow looks for a newer release on GitHub. If there is one, a popup offers to install it and restart the game.

## Platforms
Windows, macOS, iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).
Geometry Dash 2.2091 (Geode 6.x) and 2.2081 (Geode 5.x).

If you used an older version, delete `alternate.altflow.geode` from your mods folder: this one is `lumin.altflow.geode`, and two copies would click at once.

Designed to run alongside afterflow.

This is a cheat. Don't submit runs made with it to leaderboards or lists.