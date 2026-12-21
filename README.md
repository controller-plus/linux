![Controller+ for Linux with a phone controller](docs/images/cover.png)

# Controller+ for Linux

Use your phone as a Linux gamepad through `uinput`. You can also map buttons to keyboard shortcuts, move the pointer or set up a button deck.

**[Download for Linux](https://controller.plus/downloads)** · [Phone controller](https://controller.plus/) · [Build your own](#build-your-own) · [Documentation](docs/README.md)

[Source-available under PolyForm Noncommercial 1.0.0](LICENSE.md). You can build and modify the app for personal, noncommercial use.

## Connect and play

Linux needs write access to `/dev/uinput` for virtual gamepads, game keys and mouse input. Set this up once before connecting. Run Controller+ as your normal user.

| Step | How it works |
| --- | --- |
| **Allow virtual input** | Follow the [group and udev instructions](docs/reference.md#real-machine-checks). Sign out and back in after group changes. |
| **Connect a phone** | Open Controller+ on Linux. Scan the QR with your phone and approve it in the desktop app when asked. |
| **Pick a profile** | Choose a virtual gamepad or game keys. Test the input in the desktop app. Live text entry requires X11 or XWayland, and app-following decks need X11. |

A phone browser can join without installing the mobile app. For desktop typing, a trackpad or a button deck, use the native phone app and approve the controls on the computer.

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
