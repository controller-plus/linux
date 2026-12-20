# Build Controller+ for Linux

[Overview](../README.md) · [Platform reference](reference.md) · [License](../LICENSE.md)

After cloning, install Gitleaks and run `python3 scripts/setup_git.py` to turn on the repository’s Git hooks. All commands below run at the repository root.

## Build

Build on a Linux machine of the target architecture. You need Node 22 with npm, Python 3.11 or later, Zig (it compiles the input helper) and one of the two sources for the bundled X11 tools below. Then run from a clean checkout on a typical x64 PC:

```sh
npm ci
python3 scripts/build.py --target linux-x64
```

Use `--target linux-arm64` on an ARM64 machine. The script obtains checksum-verified official Node 22.23.4 archives and embeds the runtime, helper, X11 tools and controller assets in one executable under `dist/linux-x64/`. `--no-download` requires previously cached archives. Only `--official` builds (the controller.plus downloads) send usage data; a self-build sends none.

The download carries its own `xdotool` and `xprop` (for live text and the app in front on X11), taken from Ubuntu 20.04 so they run on glibc 2.31 and newer. By default the build collects them with `docker run ubuntu:20.04`, so Docker must be installed and usable by your user. Without Docker, point `CONTROLLER_PLUS_LINUX_TOOLS_DIR` at a folder you prepared with `xdotool`, `xprop`, their non-system libraries in `lib/` and their licences in `LICENSES.txt` (the layout `scripts/linux_tools.py` writes); the build refuses tools that need a newer glibc.
