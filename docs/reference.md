# Linux reference

[Overview](../README.md) · [Build from source](build.md) · [Support and security](../SECURITY.md)

- [Run and pair](#run-and-pair)
- [Profiles: gamepad buttons, keys and the mouse](#profiles-gamepad-buttons-keys-and-the-mouse)
- [Phone settings and Swap A/B](#phone-settings-and-swap-ab)
- [Deck mode, trackpad and keyboard](#deck-mode-trackpad-and-keyboard)
- [Platform requirements](#platform-requirements)
- [Configuration](#configuration)
- [Included source](#included-source)
- [App updates and privacy](#app-updates-and-privacy)
- [Real machine checks](#real-machine-checks)
- [Studio 1.13](#studio-113)
- [Usage data](#usage-data)
- [Connection details and Report a problem](#connection-details-and-report-a-problem)
- [Downloads and checks](#downloads-and-checks)

## App language and keyboard layout

**Change the desktop language.** Click the globe next to Settings, or open Settings and choose App language. Search by native name, translated name, English name or locale code. The app follows the computer by default. An explicit choice lasts across restarts until you choose Use system language. The picker includes 61 regional choices, including English. A missing translation falls back to English.

<img src="images/find-language.png" width="480" alt="Searching for Turkce in App language brings up Türkçe and its English name, Turkish.">

Try typing `Turkce`. Accents are optional. Choosing Türkçe changes the menus and leaves the connected phone in the same room.

**Change the phone keyboard.** Select the phone, choose Keyboard, then search the layout list. Choose Use phone language to follow the phone, choose the computer's language, or select any of the 90 layouts. The layout belongs to the keyboard profile, independently of the desktop language. It works without changing your operating system keyboard. The names of your devices, apps and profiles, physical key codes and shortcuts stay as you set them.

The controller needs the corresponding keyboard data. The picker marks the new layouts as unavailable for older phones. An existing shared profile stays intact. On an older phone it may display the base alphabet or English. The Chinese layouts provide Pinyin letters without a character candidate list. Typing still needs the normal input permissions and a trusted connection.

<img src="images/find-layout.png" width="280" alt="Keyboard layout search for Turkish, with separate Turkish F and Turkish Q entries.">
<img src="images/tr-x-f.png" width="500" alt="The phone's Turkish F keyboard with F G Ğ I O at the start of the top row.">

Search for Turkish. Choose **Türkçe · F** and look for F at the top left on the phone. Choose **Türkçe · Q** to switch back to Q. If a profile is shared, check the list of phones before confirming a change.

The executable includes the translations under `runtime/web/locales`. It reads the chosen catalog locally, validates it as text, and keeps an explicit choice in `interface-language.json` in the app's state directory. Only the local owner interface can read or change the choice through `GET` and `POST /api/ui-language`. The setting stays separate from pairings, profiles and usage reports.

## Run and pair

Open the executable. Its owner page shows a QR. Scan with the phone app, or the phone's camera for browser controls. Check the input monitor before opening a game. Pairing confirms networking; it does not establish native driver readiness.

Run the packaged executable with `--self-test` to check embedded assets and native report packing. `--headless --json` supports local integration tests; its output contains an owner URL and must stay private. `npm test` runs focused protocol/permission checks where the test sources are included.

## Profiles: gamepad buttons, keys and the mouse

![The controller editor showing W, A, S and D on the left stick and the pointer on the right](images/studio-keys.png)

The left stick sends W, A, S and D. The right stick moves the pointer. Click a control in the desktop app to change its assignment. The QR codes in these screenshots open the [download page](https://controller.plus/downloads). For pairing, scan your own computer’s code.

Each phone's page shows its controller. With a keyboard profile the picture says which key each control sends. A profile is one table: click a control on the picture and choose, in the panel beside it, **Gamepad button**, **Key**, **Mouse** or **Nothing**; a stick can be a gamepad stick, four keys, the pointer or scrolling. The starters are **Gamepad** (games see a generic Linux gamepad), **Arrows and Space**, **WASD and mouse** and **Retro**. Editing a starter makes your own copy; edits save at once in `profiles-2.json` in the state directory. The 1.12 files `presets.json` and `profiles.json` are read once and never written again.

Game keys work with phone browsers after the owner gives the phone a profile with keys. A phone cannot choose or edit its profile or send arbitrary key names. Mouse targets are ignored unless the phone already has system-control approval over an encrypted local connection from the Controller+ app. Switching or editing a profile releases its held inputs. Mouse approval is cleared on disconnect or reconnect. The key picker uses the helper’s advertised key table. Left and right Windows/Meta, navigation, Caps Lock and numpad keys are available when the helper supports them. Windows keypad equals is unavailable until its native scan-code mapping has been verified.

## Phone settings and Swap A/B

![Mira’s iPhone in Cube Camo, chosen from the row of looks under its picture](images/studio-looks.png)

Choose the phone's look under its picture. The looks are the phone's own. The row starts with the free ones, then come Camo, Metal, Mixes, Throwback, Pop, Pastel, Materials, See-through and Alive. **Mix and match** combines the parts of several looks, and **My looks** holds the ones saved on the phone. Free looks apply at once. A phone without Pro tries a paid look for a few seconds.

A phone's page shows that phone's own settings, as the phone describes them. Each is one line that says what is chosen; click it and its pictures open there: mode, layout, finish, labels, button sound and haptics, game rumble and game sounds (and, in the apps, the wheel and flight settings). A change shows on the phone at once, and the phone keeps it. The browser controller and the apps from 1.0.0 report their settings; for older apps, the button says to update. **Swap A/B** makes the bottom button B for games, and the phone prints B on it (when its labels follow the game; a player's own label choice wins).

## Deck mode, trackpad and keyboard

![Button deck editor with a grid of shortcuts and the controls for adding a key](images/studio-deck.png)

| Trackpad | Keyboard |
| --- | --- |
| ![Trackpad selected in the phone settings with a pointer speed slider](images/studio-trackpad.png) | ![Keyboard selected in the phone settings with a layout preview](images/studio-keyboard.png) |

On a phone's page, choose what it is: **Controller**, **Trackpad**, **Keyboard** or **Button deck**. A deck is pages of screen keys that the phone draws, like a stream deck. Click a key on the deck's picture, then give it an action, a label, an icon and a color. Click a key under **Add a key** to put another one on the page. Actions include a hotkey you record, typed text, play/pause and track keys, volume up, down or mute, microphone mute, opening an app, website or file, Steam (the library, Big Picture or one game), or another page. Mute and microphone keys light up while muted, and the phone's screen shows the volume and the app in front. The **Steam** deck has a page of the games installed on this computer. A page can follow an app: it opens while that app is in front, and the phone goes back to its page afterwards. For an app not in the list, **Switch to it** names it for you: click, then switch to the app within three seconds. Decks save in `decks-3.json` in the state directory (made once from `decks-2.json`, which stays unchanged), and edits reach phones at once. **Trackpad** turns the phone into a trackpad with Click, Right, Esc and Enter keys: tap to click, two fingers to scroll, hold to drag. **Keyboard** types live on current phones. Older phones can type a line and press **SEND**. Delete, Tab, Esc and Enter press those keys.

Only the owner chooses a deck, the trackpad or the keyboard, and only for a phone on the encrypted local link (the Controller+ app); phones in a browser and phones on other networks keep the gamepad. A deck key sends page and key IDs plus an optional gesture, never key names, text or launch targets: the computer looks the action up in its own deck. Each phone can run at most 20 actions a second. Apps older than 1.0.0 show an update note instead of the deck, and the phone's row says so.

On Linux, hotkeys, typed text, media keys and the trackpad use the uinput helper. Volume and microphone use `pactl` (PulseAudio, or PipeWire's Pulse server). The app in front is the window class read with `xprop` on X11; on Wayland it is unavailable and follow-app pages stay off. Apps open by absolute path, and websites and files with `xdg-open`. Steam games are read from `~/.steam/steam` or the Flatpak folder. Validation: the deck runtime is host-tested with a simulated helper and the helper compiles; audio, the app in front and key input still need a Linux desktop test.

The streaming backend accepts tap, hold and double-tap actions. A multi-action has up to 16 steps, with a delay of up to 10 seconds before each step. Actions run in order and queued steps stop when the deck changes or the phone loses its assignment. Counter values and countdown deadlines persist in the deck library, `decks-3.json`.

The local owner API adds OBS Studio (obs-websocket 5), Streamer.bot, Elgato Key Light, sound uploads and Discord keybind presets. `POST /api/obs` and `POST /api/streamerbot` take `{host, port, password}`; an empty password clears the saved secret. Their `GET` routes return connection state and picker lists. OBS defaults to `127.0.0.1:4455`; Streamer.bot defaults to `127.0.0.1:8080`. Saved connections reconnect automatically. `GET /api/lights` discovers Key Lights where supported; `POST /api/lights` accepts `{host, port?, name?}` for a manual device. Passwords are stored separately from decks and are never sent to phones.

`POST /api/decks/streaming` with `{}` builds editable Go Live, Scenes, Audio and Counters pages from connected OBS. `POST /api/decks/discord` with `{op: "mute"}` or `{op: "deafen"}` returns an unused function key and setup instructions. `GET /api/decks/<id>/export` downloads portable JSON; `POST /api/decks/import` validates that JSON and assigns fresh IDs. Local sounds, images, app-follow rules and local app/file targets are removed from shared decks. Text and website actions remain in the export.

`POST /api/sounds` takes a raw audio body, its audio Content-Type and an `X-Filename` header. Uploads are limited to 10 MiB, checked for an audio container signature, and stored under generated IDs in `sounds/`. Sound actions choose play, toggle or loop, with volume from 0 to 1. Playback uses the computer's default output. Live key fields include `lit`, `selected` and `badge`; OBS statistics refresh every two seconds while a deck is shown. The streaming editor controls and badge drawing require the corresponding UI update.

Streaming credentials use `secret-tool`, with a 0600 state file if the secret service is unavailable. Sound playback starts `paplay`, falling back to `pw-play` when the executable is missing. Both support per-sound volume, overlapping playback and loops (up to 16 child processes); installed codecs determine which files play. Discord presets can use F13–F24. Key Lights are discovered with `avahi-browse`. The helper cross-compiles for Linux; real audio, secret-service, discovery and hotkey behavior still require a Linux desktop test.

## Platform requirements

The helper uses /dev/uinput. Grant narrowly scoped device permission on your own machine; do not run the web-facing companion as root. The ARM64 executable started and paired in an isolated Linux container. That kernel has no uinput device, so actual gamepad creation remains unverified.

The owner must approve mouse/keyboard access separately for each native phone connection. The matching code appears on both devices. A resumed or disconnected phone loses that approval. Browser HTTP connections cannot receive system-control authority.

## Configuration

`CONTROLLER_PLUS_PORT` sets the local HTTP port (default 4320); `CONTROLLER_PLUS_TLS_PORT` sets the native TLS port (default 4321). `CONTROLLER_PLUS_STATE_DIR` chooses private identity storage. `CONTROLLER_PLUS_ALLOWED_HOSTS` adds explicit host aliases. Never expose the owner token to a game or controller. Local TLS keys are generated into private storage; the phone pins the exact certificate fingerprint in the QR.

Phones on other networks reach this computer through a relay. The list of relays comes from `https://controller.plus/api/relays`: a normal HTTPS GET with no cookies, device ID or pairing data, sent at launch when the saved list (`relay-list.json` in the state directory) is more than six hours old. The computer times each listed relay's `GET /relay/health` three times and opens its room on the fastest that answers, then keeps that relay (`relay-choice.json`) while it answers. It times the relays again after a relay fails, and every ten minutes while more than one is listed; a relay that was more than 60 ms faster three times in a row takes the room once nobody is in it. `CONTROLLER_PLUS_RELAY` names one relay instead (no list, no timing); `CONTROLLER_PLUS_REMOTE=0` turns the link to other networks off.

The code under the QR is one phones can type (**ENTER CODE** in the phone apps and the browser controller): six characters without 0/O, 1/I/L, S or Z, shown in the pixel font's regular weight. controller.plus keeps it: the computer sends `PUT https://controller.plus/api/join-codes/<code>` with the QR's join link (this computer's local address and ports, its certificate fingerprint and key pin, the join token and the relay room) and a random secret it keeps while it runs, when it starts, whenever that link changes and every 2 minutes. controller.plus forgets a code 10 minutes after its last renewal; **New code**, removing a phone and quitting delete it at once, and a phone that types it gets exactly the link the QR shows. A code is shown only while controller.plus holds it; until then (starting, a new code, controller.plus out of reach) the LCD under the QR, and in the large view, says SCAN THE QR, and the code appears as soon as it is registered. `CONTROLLER_PLUS_JOIN_CODES=0` (or `CONTROLLER_PLUS_REMOTE=0`) turns this off and the card shows the room code; `CONTROLLER_PLUS_JOIN_CODE_ORIGIN` names another server for it.

`CONTROLLER_PLUS_INPUT_HELPER` selects a development helper when using `npm start`. Windows can explicitly select `CONTROLLER_PLUS_VJOY_DLL` or the legacy `CONTROLLER_PLUS_VIGEM_DLL`. Do not download arbitrary driver DLLs.

## Included source

`runtime/` contains the companion, owner interface and a licensed SDK/controller snapshot. `src/` contains the native helper. `scripts/build.py` packages the platform independently. JSON v1/control IDs remain stable. Sound/haptic support in the phone clients is described in `runtime/sdk/assets/feedback/README.txt`; OS-game rumble forwarding is a separate, unverified backend feature.

## App updates and privacy

Direct-download builds check for updates 15 seconds after launch and every six hours while running. **Check for updates** is beside the current version in the studio. A newer release shows **Update and restart** and a release-notes link. Installing is always your choice. The studio shows download progress and a download link if installation fails. Offline checks stay quiet.

The check sends a normal HTTPS GET to `https://controller.plus/downloads.json`, using the origin in `runtime/brand.json`. It sends no device ID, pairing information, owner token, current version, cookies or analytics. The server can see the connection's IP address and ordinary HTTP headers. Downloads use the same origin under `/downloads/`. Redirects are rejected and TLS certificate verification stays enabled. Manifest checks have a 10-second timeout and a 256 KiB limit; archives are limited to 400 MiB and checked against their exact size and SHA-256 before extraction. Extraction accepts only regular files and directories, with path and expanded-size limits.

Updates preserve the separate state directory: identities, remembered phones, presets, decks, connection settings and sounds. A custom `CONTROLLER_PLUS_STATE_DIR` inside the installation prevents in-place updating. Portable folders with unexpected files also require a manual download so an update cannot remove files you added. The updater never asks for administrator privileges. If its installation or parent folder is not writable, use **Download from controller.plus** instead.

Builds default to the `direct` channel. Steam packaging must build the core with `python3 scripts/build.py --channel steam` before packaging it. The channel is embedded in the executable and written to `build.json`; changing only the external JSON does not change the running channel. Steam builds make no update-check requests and leave updating to Steam. Source development runs without embedded build information also make no checks. On macOS, run `scripts/build_app.py` after building the core; it includes the matching build metadata in the signed bundle.

Local integration tests can set `CONTROLLER_PLUS_UPDATE_TEST=1` together with `CONTROLLER_PLUS_UPDATE_TEST_URL=http://127.0.0.1:47960/downloads.json`. Both are process environment settings, never owner-API or manifest settings. This override accepts only numeric loopback addresses and ports 47000–47999, excluding 47800–47830; it does not disable HTTPS verification for production. Always use a temporary app copy, isolated `CONTROLLER_PLUS_STATE_DIR`, and explicit HTTP/TLS ports. With this override, `.update-test-ready.json` in that state directory contains the local owner URL for the harness; keep it private and remove it after testing. `--test-version` additionally requires that test opt-in and a separate `--output-dir`; it creates fixture versions without changing package versions.

`npm test` covers version ordering, manifest and archive validation, download integrity, the off switches, owner authorization, studio states and all three helper plans. Native installation still needs validation on each target OS.

On Linux, a private `/bin/sh` helper waits for the core to exit, renames the portable installation aside and moves in the verified replacement on the same filesystem. It then launches `controller-plus`; a failed replacement or launch restores the previous folder. Paths are arguments, never shell source. Access to `/dev/uinput` is unchanged by an update.

## Real machine checks

The real machine workflow (`.github/workflows/real-machine.yml` in this repository) builds with `scripts/build.py`, starts the packaged app headlessly and connects an encrypted fixture phone. It records native input and helper probe replies under the run’s artifacts. The Steam build channel keeps automatic update requests off during the check; it uses the same input runtime and helper. The deck check presses every key of the starter decks (the Everyday deck’s Home, Browser and Files pages, and the Steam deck’s Library and Big Picture) in an X11 session under openbox and again without X11, with a PulseAudio null sink for the sound keys and a recording `xdg-open` in place of the file manager and Steam. In the X11 session a real Chrome window, the only visible browser this workflow opens, shows the Browser page following it. Real input tests refuse to run outside GitHub Actions. They are intended only for disposable hosted runners.

## Access to the input device

Linux needs write access to `/dev/uinput` for gamepads, keys and mouse. Controller+ looks for it when it starts. If your account does not have it, the system asks once for your password (`pkexec`), and `controller-plus --setup` writes two files as the administrator:

- `/etc/udev/rules.d/70-controller-plus.rules` gives this one device to the person who is signed in at the computer: `KERNEL=="uinput", SUBSYSTEM=="misc", TAG+="uaccess", OPTIONS+="static_node=uinput"`. Steam's own device rules contain the same.
- `/etc/modules-load.d/controller-plus.conf` loads the `uinput` module at every start of the computer.

It works right away, without signing out. The network service itself never runs as the administrator. After a no, Controller+ does not ask again. To be asked once more, delete `uinput-asked` in `~/.config/controller-plus`. To undo the setup, delete the two files and restart the computer.

On a system without `pkexec` or `systemd-logind`, do it by hand with a group that only your user joins, then sign out and in. Do not make the device world-writable, add yourself to the broad `input` group or run Controller+ with `sudo`:

```sh
echo uinput | sudo tee /etc/modules-load.d/controller-plus.conf
sudo modprobe uinput
sudo groupadd -f controllerplus
sudo usermod -aG controllerplus "$USER"
printf '%s\n' 'KERNEL=="uinput", SUBSYSTEM=="misc", GROUP="controllerplus", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/70-controller-plus.rules
sudo udevadm control --reload-rules
sudo udevadm trigger --name-match=uinput
ls -l /dev/uinput   # crw-rw---- root controllerplus
```

A container or VM needs the host's `/dev/uinput` passed in; most containers have none.

Keep the app running as your own user. Live text requires an X11 session. The download includes `xdotool` and its client libraries. On Wayland without XWayland, text is reported as unavailable. Relative pointer and wheel input use the OS input stack; macOS scroll phases and click-count metadata do not apply.

## Studio 1.13

Click the QR code (or press Enter on it) to show it large over the studio, for a phone further away or a weaker camera: as large as the window allows, with the code phones can type (SCAN THE QR until controller.plus keeps it) and the scan line under it. A new code shows in it at once. A click anywhere, Escape or Close shuts it, and so does a phone joining. A code lasts twelve hours; then a new one replaces it on screen. **Show QR** on a phone's page opens it too.

Each phone has one page: what it is (Controller, Trackpad, Keyboard or Button deck), its live picture, a panel beside it with what games see, the profile, the letters, the layout and the shape, then the looks, sound and feel. A controller's profile is one table: every control sends a gamepad button, a key, a mouse button or wheel step, or nothing, and a profile can mix them. The starters are Gamepad, Arrows and Space, WASD and mouse, and Retro. Each side of the phone's controller can be built from parts (a D-pad, a stick, two to nine buttons), and extra buttons get their own targets. Profiles move to `profiles-2.json`; the files 1.12.0 wrote stay unchanged for rollback.

The Button deck starts as **Everyday**: a Home page of fifteen keys and a page for each app it knows, which shows by itself while that app is in front. Keys are picked from a list of actions drawn as the keys they make. A color on a key has a meaning: green plays, amber is sound, blue opens apps, red leaves or stops. Dark keys are free, Glass keys need Pro. Deck libraries move to `decks-3.json`; `decks-2.json` stays unchanged.

On Linux the Home keys are play/pause, previous, next, volume down and up, mute, mute the microphone, the last app (Alt+Tab), copy, paste, Files (which opens the home folder in the file manager: no GNOME release binds a key to Files), undo, find, show the desktop (Ctrl+Alt+D, as Ubuntu, Xfce and MATE bind it) and lock (Super+L). They are pressed through uinput, with or without X11; volume and the microphone use PulseAudio or PipeWire through `pactl`. Pages follow the app in front by its window class (`Google-chrome`, `Code`), which only an X11 session reports: on Wayland without X11 the deck says so and pages stay where they are. An X11 window manager must also name the active window (`_NET_ACTIVE_WINDOW`); where one does not, Connection details says so. A page made from the app picker follows the launcher's window class.

1.13.1: a stick's Keys listen at once, as a button's Key does. Choosing Keys waits for the Up key, then Down, Left and Right, so pressing the four arrow keys in a row sets them. Before, nothing listened: the arrow keys moved between the tiles and the stick stayed a gamepad stick. A field the editor made listen keeps listening when clicked, and choosing W A S D or Arrow keys stops the listening. A stick's tap or double tap with modifiers (Ctrl+C) presses them, and turning the last control to Nothing keeps it off instead of bringing the gamepad back.

1.13.2: the gamepad's gentle outline (SDK snapshot): the edges between the grips curve inward only a little, like a real pad's, instead of the deep dip and notch, in the studio's pictures and on phones that use the browser controller, and a controller picture in a squarer box keeps a real pad's proportions and sits centred instead of stretching its grips. A phone whose app cannot draw a built controller yet is pictured in the studio as the built-in layout it shows. A built controller makes a uinput gamepad only when a control the phone draws sends a gamepad button, and turns on key output only when one presses a key or uses the mouse; the D-pad and sticks a combination does not have keep their targets for a layout that has them. Glass keys stay a Pro look: a free phone given a deck with glass keys shows them Bright, and its Deck page says why. Usage data a busy or failing server could not take (408, 429 or 5xx) goes again on the next try.

## Usage data

Downloads from controller.plus (built with `scripts/build.py --official`) count which studio features are used, in the background, to Controller+'s own events API (`/api/events` on the origin in `runtime/brand.json`). Nothing is sent before the studio has shown the **Share usage data** switch, the first batch waits a minute after that, and **Settings › Share usage data** turns it off at once. Batches go every minute. A batch that cannot be delivered now (no connection, no answer in time, or the server busy or failing: HTTP 408, 429 or 5xx) is kept for the next try, ahead of newer events; the queue holds the newest 200 events. A batch the server refuses with any other answer (another 4xx) is dropped, because it would be refused again. Events name the computer as `linux` and never carry names, pairing data, join codes, keys, typed text, paths or addresses. Linux keeps no download address with an unpacked program, so no website visit is ever read. **Self-builds and source runs send nothing.** `CONTROLLER_PLUS_USAGE=0` turns it off in any build; `CONTROLLER_PLUS_USAGE_URL` names another server.

Launches also carry `device: computer` and the kind of build (`env`: `production` for official downloads, `test` for test runs and servers named with `CONTROLLER_PLUS_USAGE_URL`). No release number is sent, because a Linux kernel version is not a distribution release. While sharing is on and the switch has been shown, a timer wakes once a second and notes how late it fired. Every ten minutes of the helper running, `perf_loop` reports the wakes counted, those more than 50 ms late (`slow`), those 700 ms or more late (`stalls`) and the latest one, and `perf_visit` reports those ten minutes as `activeMs`. That is how long the helper ran, not how long anyone used the studio. A pause of 10 seconds or more counts as the computer sleeping and is left out. A block that starts and ends between two wakes is not seen, so these counts are a lower bound. The last part of a run before quitting is not sent.

When a JavaScript exception would end the helper (Node's `uncaughtExceptionMonitor`, only when nothing else handles it), the helper writes `usage-exit.json` in the state folder with the cause (`uncaught`, or `promise` for an unhandled rejection), a count, the time, how long it had run, the app version and a random record ID, and Node then ends the process as usual. The next launch sends it as `perf_exit` and deletes the file once the server has answered. The record ID lets the server count a resent record once. Error messages, stacks and paths are never written or sent. Quitting, signals, ending the task, a native crash in the input helper, running out of memory and a crash of the computer itself are not recorded. Turning sharing off deletes the file, and nothing is written while sharing is off or before the switch was shown.

When a profile is added to this computer's library, `profile_created` says so: its mode (`gamepad` for controller and key profiles, `trackpad`, `keyboard` or `deck`), how it was made (`copy` for an explicit copy, `import` for a profile file, `starter` when a built-in's first edit or rename made the owner's own profile, `new` for anything else, such as a blank deck or the streaming deck built from OBS), how many (several for one import of several) and a random record ID, with the computer's family and `env`. The profile stores report it only after the new profile was written to disk, once per profile, whichever studio page or phone asked. Edits in place, choosing or assigning a profile, built-in profiles, profiles read back on launch or moved from an older version's files, and saves that failed or were refused are not counted. Profile, deck and game names and IDs are never sent.

## Connection details and Report a problem

Click the ping beside the phone’s name. The panel opens below it. If the phone stays on a server, the panel shows what to check on this computer. **Retry direct connection** keeps the current seat while the phone tries again. Look for a direct route and a fresh ping to confirm the switch.

![Connection panel for a phone using a server with a 137 ms round trip and steps for Linux](images/connection-panel.png)

The ping on a server route measures the phone’s round trip to the relay. A direct route measures the round trip to this computer. Neither includes the time to draw a game frame.


The studio shows short codes with the same meanings as the phone apps. **Settings › Connection details** shows this computer's input (without `/dev/uinput` access it is code D1 with the Linux steps), gamepads, the session (X11 or Wayland, and whether live typing and app-following pages work), the distribution and kernel, the link to controller.plus, each phone's route and the latest steps. **Report a problem** fills in an editable report with those details and no names, pairing data or public addresses; **Email** opens a draft to hello@controller.plus and **Copy report** copies it. Nothing is sent by itself.

## Downloads and checks

Run `npm test`, `node scripts/check-studio.mjs`, and `node scripts/check-first-minute.mjs`. Browser checks use headless Chrome and recording helpers. Native input checks run only on disposable GitHub runners. After building, run `python scripts/attest-package.py --target TARGET` on the target OS to verify the packaged executable, update `build.json`, create the download archive, then unpack it and check it with this version's update reader and the released 1.9.0, 1.11.0 and 1.12.0 readers.

Linux packages are built on their target architecture (or with a prepared `CONTROLLER_PLUS_LINUX_TOOLS_DIR`). Install `xdotool` and `x11-utils` on the build machine. Their executables, libraries and licence notices are embedded in the download. Users need no separate tool download for X11 text or window detection. The OS must provide glibc and uinput; live typing and app-following pages also need X11. Gamepads are generic Linux gamepads. The archive holds exactly `controller-plus`, `build.json`, `LICENSE.md`, `NODE-LICENSE.txt`, `THIRD-PARTY-NOTICES.txt` and `README.txt`, the files every released updater (1.9.0 onwards) knows.
