# Spotify record LED

A 64x64 HUB75 LED panel on an ESP32-S3 that shows a spinning vinyl record with the album
cover of whatever is playing on Spotify. A rotary knob dims the panel, a button switches to a
"days together" counter, and new firmware can be installed over Wi-Fi.

This file is also the handover document: someone (or a fresh Claude session) who has never seen the
project should be able to change settings, build, flash and publish an update from it alone.

---

## 1. What it does

| Feature | Behaviour |
|---|---|
| Record | Spinning vinyl, album art as the label, light sheen that rotates with the record. Spins only while Spotify is playing. |
| Counter | Big glowing number = days since a fixed date, drifting pink/coral/peach/violet gradient, twinkling stars. |
| Switching | Boots on the counter and switches to the record when a song plays. BOOT click toggles record <-> counter. A play/stop change returns to automatic mode. Nothing playing for 5 min -> counter. |
| Birthday | On 10 January the counter screen gets rising balloons, butterflies and "HAPPY BIRTHDAY" instead of the stars. |
| Anniversary | On 7 April the number turns crimson/gold with a heartbeat glow and a glint, small hearts float up and "N YEARS" shows below. |
| Network failsafe | No successful Spotify answer for 3 min (hotspot off, internet gone) -> record stops, counter shows. Returns to the record by itself when a song plays again. |
| Knob | Brightness. Starts at a fixed boot level and can only go higher up to a ceiling; many very dim levels below. |
| Setup | First boot / lost Wi-Fi / rejected Spotify token -> open hotspot `LED-DISC-SETUP` with a web form. |
| Updates | Board polls this repo for a newer build and installs it over Wi-Fi (OTA) with automatic rollback. |

BOOT button (GPIO 0): **click** toggles the view, **hold 3 s** reopens the setup hotspot (keeps saved
settings, form is pre-filled), **hold 10 s** = factory reset (erases saved Wi-Fi/token/time zone and
restarts into setup).

## 2. Hardware
- Waveshare ESP32-S3 (16 MB PSRAM, octal flash) + 64x64 HUB75 panel
- HUB75 pins: R1=4 G1=5 B1=6 R2=7 G2=15 B2=16 A=18 B=8 C=3 D=42 E=9 LAT=40 OE=2 CLK=41
- Rotary knob (relative, +/-) on GPIO 45 / 46; BOOT button = GPIO 0
- The panel clock is **10 MHz** (20 MHz made the panel glitch red/half-off) - do not raise it.
- A weak 5 V supply makes bright colours look oversaturated/warm. The proper fix is a dedicated, beefy
  5 V supply for the panel; the firmware also colour-corrects album art (see settings).

## 3. Project layout

```
main/main.cpp      panel setup, knob + brightness ladder, BOOT button, view logic, render loop
main/disc.cpp      vinyl renderer; colour correction of album art
main/screen.cpp    3x5 font, setup / update-progress / counter screens (digits, gradient, stars)
main/counter.cpp   days-since-date maths (needs SNTP time, returns -1 until synced), special-day detection
main/celebrate.cpp balloons, butterflies and floating hearts for the special days
main/net.cpp       Wi-Fi, SNTP, Spotify token refresh + now-playing polling, art download/decode, offline failsafe
main/config.cpp    settings saved in flash (NVS namespace "cfg"): Wi-Fi, Spotify token, time zone
main/portal.cpp    setup hotspot, captive DNS, web form
main/ota.cpp       over-the-air update (manifest check, download, rollback confirm)
main/app_config.h  ALL user-tunable settings (see section 5)
partitions.csv     two OTA app slots (1.6 MB each) + NVS
tools/idf-env.ps1  sets up the ESP-IDF build environment by hand (edit paths to your install)
tools/publish_ota.py   uploads a build as an OTA release
tools/spotify_auth.py  developer shortcut: Spotify login that writes main/secrets.h
spotify-helper/    static web page that gives the Spotify code to type into the setup form
ota/               published firmware files + manifest.json (written by publish_ota.py, do not edit by hand)
```

Threads: the render loop runs in `app_main` (priority 10, core 0); network and OTA tasks are pinned to
core 1 at priority 2. Keep it that way, otherwise TLS handshakes make the animation stutter.

## 4. Build and flash over USB (needed for the first flash and any `partitions.csv` change)
Toolchain: ESP-IDF 6.1 (here `C:\esp\v6.1\esp-idf`, tools in `C:\Espressif\tools`). `export.ps1` can pick the
wrong Python on Windows, so use the helper script (edit the paths inside it if your install differs):

```powershell
cd C:\Users\user\Documents\led-proj
. .\tools\idf-env.ps1
python $env:IDF_PATH\tools\idf.py build              # compile only
python $env:IDF_PATH\tools\idf.py -p COM4 flash      # compile + flash over USB (board on COM4)
python $env:IDF_PATH\tools\idf.py -p COM4 monitor    # serial log (opening the port resets the board)
```

Notes:
- Opening the serial port resets the board. Do not reset it within 45 s after an OTA install or it rolls back.
- `main/secrets.h` (optional developer defaults) is git-ignored and ninja does **not** notice it appearing or
  disappearing. After adding/removing it, `touch main/config.cpp` (or edit it) to force a rebuild.
- `sdkconfig` is committed on purpose (PSRAM on, mbedTLS in PSRAM, software AES, rollback on, custom partitions).
  Those settings are required: the double-buffered panel leaves almost no internal RAM, so TLS needs PSRAM
  and software AES.

## 5. Changing settings (all in `main/app_config.h`)
After any change: build, then either flash over USB or publish as an update (section 6). If it is a
release, **raise `FW_BUILD`** first.

| Setting | Meaning |
|---|---|
| `TOGETHER_SINCE` | Counter start date, `"YYYY-MM-DD"`. Its year is also used for the anniversary's "N YEARS". |
| `BIRTHDAY_DATE` / `ANNIVERSARY_DATE` | Special days as `"MM-DD"` (`01-10` / `04-07`). To preview one, set it to today's date, publish, then set it back. If both match, birthday wins. |
| `AUTO_COUNTER_AFTER_S` | Seconds with nothing playing before the counter appears (300). |
| `OFFLINE_AFTER_S` | Seconds without a Spotify answer before the failsafe shows the counter (180). |
| `LONG_PRESS_MS` / `FACTORY_RESET_MS` | BOOT hold times: setup hotspot (3000) / factory reset (10000). |
| `WIFI_CONNECT_TIMEOUT_MS` | How long to try saved Wi-Fi at boot before opening the hotspot (45000). |
| `SETUP_AP_SSID` | Name of the setup hotspot. |
| `SETUP_HELPER_URL` | Address of the hosted Spotify helper page, shown as a button in the setup form. |
| `SPOTIFY_CLIENT_ID` | Public Spotify app Client ID (not a secret). Never put a client *secret* anywhere. |
| `ART_SATURATION`, `ART_GAIN_R/G/B` | Colour correction for album art. 1.0 = unchanged; lower saturation = paler; lower R/G vs B = cooler. Currently 0.78 / 0.84 / 0.94 / 1.00. |
| `OTA_*` | Manifest URL and check timing (first check 40 s after Wi-Fi, then every 6 h). |
| `FW_BUILD` | Build number. Boards install a release only if it is **higher** than what they run. |

Other things you may want to tune (in the `.cpp` files):
- `main/main.cpp`: brightness ladder `kStage2[]`, `kMaxStage2Index` (ceiling, 10 = brightness 45),
  `kStartLevel` (boot brightness = one step below the ceiling), `SPIN_DEG_PER_SEC` (record speed),
  `TRANSITIONS_PER_STEP` (knob sensitivity: one click = one level).
- `main/screen.cpp`: counter digit size/colours (`GRADIENT_PERIOD_MS`), star count/behaviour.
- `main/disc.cpp`: groove pattern, sheen strength, label size (`R_DISC`, `R_LABEL`).
- `main/net.cpp`: Spotify polling interval `POLL_INTERVAL_MS` (2.5 s).

## 6. Publishing an update yourself (OTA)

How it works: the board has two app slots. About 40 s after it joins Wi-Fi, and every 6 hours after, it reads
`ota/manifest.json` from this **public** repo through `raw.githubusercontent.com`
(`{"build": N, "url": ..., "sha256": ..., "size": ...}`). If `build` is higher than its own `FW_BUILD`, it
downloads the `.bin` into the idle slot, checks it, switches slot and reboots. A new version that is not
healthy after 45 s is rolled back automatically. No key is stored on the board, so the repo must stay public
and must never contain secrets.

Steps:
1. Edit code / settings. **Raise `FW_BUILD`** in `main/app_config.h` (e.g. 9 -> 10).
2. Make sure `main/secrets.h` does **not** exist (move it away), then build (section 4).
3. Create a GitHub token that can write to this repo: GitHub -> Settings -> Developer settings -> Fine-grained
   tokens -> this repo only -> permission "Contents: Read and write". Set a short expiry.
4. Publish (PowerShell, from the project folder; use the venv Python from the ESP-IDF install, the old system
   Python 3.8 fails TLS):
   ```powershell
   $env:GH_TOKEN = "<your token>"
   C:\Espressif\tools\python\v6.1\venv\Scripts\python.exe tools\publish_ota.py
   ```
   The script reads the build number from `app_config.h`, refuses to publish if secrets could be inside the
   binary, uploads `ota/led-proj-<build>.bin`, then `ota/manifest.json`, and retries on flaky TLS.
   If it fails with `CERTIFICATE_VERIFY_FAILED`, point Python at its own certificate bundle and run it again
   (do not turn verification off):
   ```powershell
   $env:SSL_CERT_FILE = C:\Espressif\tools\python\v6.1\venv\Scripts\python.exe -c "import certifi; print(certifi.where())"
   ```
5. Wait ~5 min (GitHub's raw cache). The board installs it at its next check, or power-cycle it to check ~40 s
   after it joins Wi-Fi. The panel shows a progress bar while installing. Do not power-cycle during the first
   45 s after the new version starts.
6. Commit and push the source too (`git add -A; git commit; git push`) so the repo matches what is on the board.
   Never commit `main/secrets.h`, `build/` or anything with a password/token (`.gitignore` covers the usual ones).
7. Revoke the token when finished.

If an update breaks something: raise `FW_BUILD` again with the fix and publish; or flash over USB.
A board that crashes or never confirms is rolled back to the previous slot by itself.

## 7. First-time setup / giving it to someone
No Wi-Fi or Spotify details are compiled in. With nothing saved (or no Wi-Fi within 45 s, or Spotify rejecting the
token) the board opens the open hotspot **LED-DISC-SETUP**; the panel shows a Wi-Fi setup screen. On a phone:
join that hotspot, the form opens (or go to `192.168.4.1`), enter the Wi-Fi name + password, tap the green
"Get your Spotify code" button, log in to Spotify, copy the code back, save. Settings go to flash (NVS) and survive
power loss. The phone's time zone is stored too (decides when the counter's day changes).

The Spotify code comes from the helper page in [`spotify-helper/`](spotify-helper/) (hosted on GitHub Pages, PKCE
login in the browser, public Client ID only). Its URL must be registered as a Redirect URI in the Spotify
developer dashboard, and the Spotify account that logs in must be added under "User Management" of the Spotify
app (development-mode apps only allow listed users). Spotify Premium is required for the Web API.

Developer shortcut: `python tools/spotify_auth.py` writes `main/secrets.h` with default credentials (asks for
Wi-Fi name/password). It is git-ignored. **Before handing a unit over:** delete `main/secrets.h` and
`main/secrets.h.bak`, rebuild/flash without them, and wipe saved settings with a 10 s BOOT hold or
`esptool --port COM4 erase-region 0x9000 0x6000`.

## 8. Troubleshooting
- **Colours look oversaturated / red**: supply sag at high brightness. Lower the ceiling (`kMaxStage2Index`),
  adjust `ART_*`, or use a stronger 5 V supply. Do not raise the panel clock.
- **Animation stutters**: something heavy runs at high priority or on core 0; keep network work on core 1.
- **TLS / allocation errors**: keep PSRAM + `CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y` and software AES in `sdkconfig`.
- **Board keeps reopening the hotspot**: Wi-Fi must be 2.4 GHz; or the Spotify token was rejected (redo the code).
- **Counter number wrong or missing**: the clock is set over the internet (SNTP), so it needs Wi-Fi; the day
  rolls over at midnight in the time zone saved from the phone during setup.
- **OTA not arriving**: check the manifest URL opens in a browser and its `build` is higher than the board's;
  the repo must be public; remember the ~5 min cache and the 6 h check interval (power-cycle to force a check).
- **Compile error about `-Werror` in the HUB75 driver**: already worked around in the top-level `CMakeLists.txt`.
- The serial log prints a `[status]` line (build, Wi-Fi, days, heap) every few seconds - the quickest way to see
  which build the board runs.

## 9. Notes for an AI assistant picking this up
- Read sections 3, 5 and 6 first; all tunables are in `main/app_config.h`.
- Never ask for, store or commit the user's secrets (Wi-Fi password, Spotify refresh token, GitHub token). Tokens
  are only passed through the `GH_TOKEN` environment variable for one command.
- This is a personal project: use the owner's personal GitHub account only, never a work account.
- Always bump `FW_BUILD` for anything that should reach the board by OTA, build without `main/secrets.h`, and
  verify the manifest after publishing.
- Do not reset the board within 45 s of an OTA boot; do not change `partitions.csv` via OTA (USB only).
