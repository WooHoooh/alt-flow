# Alt Flow

Spam the jump button at or above **Trigger CPS** (default 8) and the assist takes over: it clicks at a perfectly steady rate you choose, measured in real time. The click that starts it counts as its first click, so there's no gap. Your own clicks only keep it running. Stop spamming (or hold the button) and control comes back quickly, judged from your own click rhythm (around 60 ms at 15 CPS), with the button matching whether you're holding it.

## Control panel
Open it with the **Alt Flow logo** in the pause menu (any device, including phones) or **F5** on PC. The logo is a small square you can **drag anywhere** on the pause screen; it stays where you leave it. Tap it to open the panel.

- **Live:** the on/off switch (F7 does it too on PC), your CPS, what the assist is doing right now, and an activity feed of every takeover and hand-back.
- **Speed:** trigger CPS, hold %, go straight, quick start, match my speed, hand-back, and the CPS for each gamemode. Drag a slider, or use - and + for an exact number. **Recommended** puts every speed and mode back to the recommended setup.
- **Modes:** the gamemodes it should help in (ship, wave, UFO and swing by default), and the wave: automatic or steered by you (see below).
- **Saved:** your settings carry over from one level to the next. You can also save or reset the level you are in, and every level with its own saved settings. Delete one with its trash button, or all with **Clear all**. Deleting the level you are in resets it to the defaults.
- **Stats:** live readings of your tapping and of what the assist sends.
- **Settings:** 22 themes (five of them with snow), panel size, language, animations, CPS on screen, updates, your keys, the quick tour, and a reset.

The first time you open the panel a short tour walks through the pages. Replay it any time with **Quick tour** on the Settings page.

Languages: English, Portuguese (Brazil), Spanish, Russian, German, French, Italian, Polish and Turkish. Notifications, the CPS label and the updater follow the same setting; Geode's settings window stays in English.

The look is [Afterflow UI](https://github.com/prsevend/afterflow-ui) by the Afterflow team.

## Wave: automatic or controllable
- **Controllable wave (off by default = normal):** turn it on and *you* steer the wave directly while the assist keeps your CPS steady. The wave follows the hold share of your own clicks over the last click: about even taps fly **level**, hold each click longer to **climb**, shorter to **fall**, and the slope grows in proportion all the way to a full climb (keep holding) or a full fall (let go). It responds while your finger is still down, and hands back when your finger rests in one state. **Wave angle** is not used here; it belongs to the automatic Up and Down paths.
- **Wave path (when Controllable wave is off):** *Level* is the normal wave spam (it follows Go straight). *Up* and *Down* tilt the zigzag so the trail climbs or falls at the angle you pick, at the same CPS. All of this works with gravity flipped and on a mini wave.

## What the settings do
- **Dodge walls (on by default):** in ship, wave, ufo and swing it looks ahead for slopes, blocks, spikes and saws and times every click to fly around them. It only clicks faster than your CPS where nothing slower gets through.
- **Go straight (on by default):** in ship, wave, ufo and swing it holds the height you started spamming at, so you fly flat. Turn it off for a fixed rhythm that can drift up or down.
- **Speed per mode:** ship 20, wave 15, ufo 12, swing 12, others 10 CPS by default.
- **Match my speed:** instead of fixed speeds, spam at the rate you're clicking, just perfectly even.
- **Hold %:** how much of each click is held down.
- **Quick start:** kick in after 2 fast clicks instead of 3.
- **Hand-back speed:** *quick* (default) gives you control back about 40% sooner after you stop spamming. *original* is the older, slower hand-back; pick it if a very uneven spam ever gets cut out mid-spam.
- **CPS on screen (Show CPS):** your clicks per second in the bottom-left corner, green while the assist is spamming.
- **Check for updates:** when the game starts, Alt Flow looks for a newer release on GitHub. If there is one, a graphene-gray card with a short anodized-violet rule shows the version line, the release notes in a small scroll box when the release has them, and offers to install it. It then shows the download progress and a smooth 3 second countdown before the game restarts.
- **Discord Rich Presence (on by default, Windows and macOS):** shows **Playing AltFlow** in the menu, **Using AltFlow settings** while the control panel is open, and **Playing Geometry Dash with AltFlow** with the level name in a level, plus an elapsed timer, the Alt Flow artwork and the **Get AltFlow** and **Join the Discord** buttons. It needs the Discord desktop app running and no login. On Android and iOS it stays off and changes nothing.

## Platforms
Geometry Dash 2.2091 (Geode v6) and 2.2081 (Geode v5), each for Windows, macOS (Apple Silicon and Intel), iOS (JIT and JIT-less), Android 64-bit (ARM64) and Android 32-bit (ARMv7).

If you used an older version, delete `alternate.altflow.geode` from your mods folder: this one is `lumin.altflow.geode`, and two copies would click at once.

Designed to run alongside afterflow.

This is a cheat. Don't submit runs made with it to leaderboards or lists.
