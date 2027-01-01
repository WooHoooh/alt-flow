# AltFlow Discord Rich Presence art

These two PNG files are the Art Assets for the AltFlow Discord application
(ID `1588361429059248231`). They are not loaded by the mod: Discord shows them only after they
are uploaded to the application in the Discord Developer Portal.

| File | Discord Art Asset key | Where it shows |
| --- | --- | --- |
| `altflow_logo.png` | `altflow_logo` | Large image (AltFlow tile) |
| `altflow_icon.png` | `altflow_icon` | Small image (circular violet badge) |

Both files are 1024 x 1024 RGBA PNG, the size Discord recommends for Rich Presence.
`tools/make_discord_assets.py` rebuilds them from `altflow.png` (`python3 tools/make_discord_assets.py`).

## Upload steps

1. Open the [Discord Developer Portal](https://discord.com/developers/applications), select the
   **AltFlow** application (`1588361429059248231`). Set the application name to **AltFlow**
   (capital F) if it is still `Altflow`; the top line of the activity reads "Playing <app name>".
2. In the left sidebar open **Rich Presence** -> **Art Assets**.
3. Upload `discord/altflow_logo.png` and set its asset key to `altflow_logo`.
4. Upload `discord/altflow_icon.png` and set its asset key to `altflow_icon`.
5. Save. Discord lowercases asset keys, so keep the keys lowercase as shown. The code in
   `src/discord/model.hpp` references these exact keys.

The hover texts, details, state, buttons, application ID and website link are all set in code
(`src/discord/model.hpp` and `src/discord/model.cpp`). No credentials or secrets are needed.

If the images do not appear on a profile after uploading, check that the keys are exactly
`altflow_logo` and `altflow_icon` in the portal and that the Rich Presence activity is updated by a
running Discord desktop client (Windows or macOS).
