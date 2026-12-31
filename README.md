![Controller+ for Linux with a phone controller](docs/images/cover.png)

# Controller+ for Linux

Use your phone as a Linux gamepad. Scan the code on your computer and pick a gamepad or keyboard profile.

**[Download for Linux](https://controller.plus/downloads)** · [Phone controller](https://controller.plus/) · [Build your own](#build-your-own) · [Documentation](docs/README.md)

[Source-available under PolyForm Noncommercial 1.0.0](LICENSE.md). You can build and modify the app for personal, noncommercial use.

## See what each button sends

Choose **WASD and mouse** for a keyboard game. The left stick moves your character, the right stick aims and the triggers click. Choose **Gamepad** for analog stick movement.

![The WASD and mouse profile with a keyboard or mouse action beside each control](docs/images/studio-keys.png)

The QR codes in these pictures open the [downloads page](https://controller.plus/downloads). Scan the one in your own desktop app to connect.

## Connect and play

Run Controller+ as your normal user. The first time, the system asks once for your password, so that phones can act as gamepads, keys and a mouse.

| Step | How it works |
| --- | --- |
| **Answer one question** | Type your password when the system asks. That gives you `/dev/uinput`, the device behind virtual gamepads, for good. No question appears where you have it already, for example through Steam. [What it changes, and how to do it by hand](docs/reference.md#access-to-the-input-device) |
| **Connect a phone** | Open Controller+ on Linux. Scan the QR with your phone and approve it in the desktop app when asked. |
| **Pick a profile** | Choose a virtual gamepad or game keys. Test the input in the desktop app. Live text entry requires X11 or XWayland, and app-following decks need X11. |

A phone browser can join without installing the mobile app. For desktop typing, a trackpad or a button deck, use the native phone app and approve the controls on the computer.

## Choose its look from the computer

Click a look and the phone changes with it. The first seven are free. Camo, Metal, Mixes and the rest come with Pro on the phone, and a phone without Pro tries each one for a few seconds.

![Mira’s iPhone in Cube Camo, chosen from the row of looks under its picture](docs/images/studio-looks.png)

## After the game

Use the phone app and approve desktop control on your computer. [See the setup screens](docs/reference.md).

| **A button deck for shortcuts** | **A trackpad for the sofa** |
| --- | --- |
| ![Media keys on a phone, including play, volume and mute](docs/images/deck-phone.webp) | ![Phone trackpad with separate click, right click, Escape and Enter keys](docs/images/trackpad-phone.webp) |
| Group the controls you use together on one page. | Move the pointer, click or press Enter from your seat. |

## Build your own

Use Node.js 22 with npm, Python 3.11 or newer, Zig and Docker on the target architecture. The [build guide](docs/build.md) also covers prepared X11 tools. On x64 run

```sh
npm ci
python3 scripts/build.py --target linux-x64
```

Run `dist/linux-x64/controller-plus`. On ARM64 use `linux-arm64` in the command and path.

Personal builds start with usage reporting off. [Full build instructions](docs/build.md) · [Platform reference](docs/reference.md)

## Explore

[Keyboard, gamepad and mouse profiles](docs/reference.md#profiles-gamepad-buttons-keys-and-the-mouse) · [Input helper source](src/input_helper.c) · [Build checks](docs/reference.md#real-machine-checks) · [Usage data](docs/reference.md#usage-data)

## Contribute

We welcome bug reports and ideas. Include the app version, your device and what you expected to happen. By submitting a pull request, you agree to the [contributor license](CONTRIBUTING.md). You keep ownership and allow All Blue LLC to use and relicense your contribution commercially.

[Report a security issue privately](SECURITY.md) · [Email support](mailto:hello@controller.plus)

## License

**[PolyForm Noncommercial 1.0.0](LICENSE.md)** covers this app. Keep required notices with copies you share. Commercial use and commercial distribution of the app code require separate permission. Third-party components keep their own licenses.

Building a commercial game? The [Controller+ SDK](https://controller.plus/developers) has a separate license that permits commercial game integration.
