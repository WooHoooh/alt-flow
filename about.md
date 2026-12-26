# Alt Flow

Spam the jump button at or above **Trigger CPS** (default 8) and the assist takes over: it clicks at a perfectly steady rate you choose, measured in real time. The click that starts it counts as its first click, so there's no gap. Your own clicks only keep it running. Stop spamming (or hold the button) and control comes back quickly, judged from your own click rhythm (around 60 ms at 15 CPS), with the button matching whether you're holding it.

## Control panel
Open it with the **Alt Flow logo** in the pause menu (any device, including phones) or **F5** on PC. The logo is a small square you can **drag anywhere** on the pause screen; it stays where you leave it. Tap it to open the panel.

- **Live:** your CPS, what the assist is doing right now, and an activity feed of every takeover and hand-back.
- **Speed:** trigger CPS, hold %, go straight, quick start, match my speed, and the CPS for each gamemode.
- **Modes:** tap the gamemodes it should help in (ship, wave, UFO and swing by default).
- **Wave:** ascending and descending wave spam, automatic or steered by you (see below).
- **Saved:** every level with its own saved settings, with the trigger CPS it uses. Delete one level with two taps on **Delete**, or clear every saved level with two taps on **Clear all**. Deleting the level you are in resets it to the defaults.
- **Winter (Christmas only):** Snowfall, Snow motion, the Gentle / Classic / Heavy / Blizzard presets, the glass look (Liquid or Frosted), Density, Fall speed, Wind, Flake size, Opacity, Quality (Low / Medium / High), Fairy lights and Decorations. Everything saves at once and is not part of a level profile.

The **Theme** row inside the panel (under the tabs) picks **Classic**, the original flat card, **Frosted Glass**, translucent surfaces over a GPU blur of the paused game with soft highlights, borders and rounded corners, **Liquid Glass**, which blurs and bends the game behind the card, rows and tabs through a refractive lens (small controls frost to the panel colour so their labels stay readable), or **Christmas**, the Christmas Wonderland theme: the same glass in deep emerald and champagne gold with a fairy-light garland, ornaments, holly, a ribbon, gentle glints and interactive snowfall inside the card. Christmas works with either glass look by picking **Liquid** or **Frosted** under **Glass** on its Winter page. The change is immediate, applies while the panel is open, and is saved automatically so it comes back after a restart. The theme is not in the mod's settings and is not part of per-level profiles; if you used the old Glass setting, pick Frosted Glass or Liquid Glass once.

Pick the panel and tutorial language in the mod's **Language** setting under **General**: English, Portuguese (Brazil), Spanish, Russian, German, French, Italian, Polish or Turkish. English keeps Geometry Dash's own fonts and the original look; other languages use the bundled Noto Sans bitmap fonts so accents and Cyrillic draw correctly. Notifications, the CPS label and the updater (offer card, download screen and restart countdown) follow the same setting. The update offer shows the version line and the release notes in a small scroll box, and Geode's settings window stays in English.

The switch at the top turns the assist on and off (F7 does too on PC). The first time you open the panel a short tour walks through the controls, and a pointer with a short motion-blur trail shows the control each step talks about. Replay it any time with the **?** button or the **Replay tutorial** setting. **Recommended** on the Speed page puts every speed and mode back to the recommended setup. **Panel size** is in the mod's settings.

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
- **Check for updates:** when the game starts, Alt Flow looks for a newer release on GitHub. If there is one, a graphene-gray card with a short anodized-violet rule shows the version line, the release notes in a small scroll box when the release has them, and offers to install it. It then shows the download progress and a smooth 3 second countdown before the game restarts.

## Platforms
Geometry Dash 2.2091 (Geode v6) and 2.2081 (Geode v5), each for Windows, macOS (Apple Silicon and Intel), iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

If you used an older version, delete `alternate.altflow.geode` from your mods folder: this one is `lumin.altflow.geode`, and two copies would click at once.

Designed to run alongside afterflow.

This is a cheat. Don't submit runs made with it to leaderboards or lists.
