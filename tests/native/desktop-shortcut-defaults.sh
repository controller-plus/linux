#!/bin/sh
# Prints, as one JSON object, the default GNOME key bindings behind the Everyday deck's Linux Home
# keys on this distribution (run inside an ubuntu:* or debian:* container; hosted runners only).
# GNOME is Ubuntu's and Debian's default desktop; Ubuntu ships its own overrides (ubuntu-settings).
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq >/dev/null
packages="libglib2.0-bin gsettings-desktop-schemas gnome-settings-daemon-common gnome-shell-common"
. /etc/os-release
if [ "$ID" = ubuntu ]; then packages="$packages ubuntu-settings"; fi
# mutter's schema holds the window-manager keys some releases moved there.
apt-get install -y -qq --no-install-recommends $packages >/dev/null 2>&1 || apt-get install -y -qq --no-install-recommends libglib2.0-bin gsettings-desktop-schemas gnome-settings-daemon-common gnome-shell-common >/dev/null
export GSETTINGS_BACKEND=memory
# Ubuntu's overrides apply in its own session (ubuntu:GNOME); Debian's session is plain GNOME.
if [ "$ID" = ubuntu ]; then export XDG_CURRENT_DESKTOP=ubuntu:GNOME; else export XDG_CURRENT_DESKTOP=GNOME; fi
get() { gsettings get "$1" "$2" 2>/dev/null | sed 's/"/\\"/g' || echo "unavailable"; }
mk="org.gnome.settings-daemon.plugins.media-keys"
wm="org.gnome.desktop.wm.keybindings"
printf '{"system":"%s","ubuntuSettings":%s,' "$PRETTY_NAME" "$( [ "$ID" = ubuntu ] && dpkg -s ubuntu-settings >/dev/null 2>&1 && echo true || echo false )"
printf '"lock":"%s","lockStatic":"%s","home":"%s","showDesktop":"%s","switchApplications":"%s","switchWindows":"%s",' "$(get $mk screensaver)" "$(get $mk screensaver-static)" "$(get $mk home)" "$(get $wm show-desktop)" "$(get $wm switch-applications)" "$(get $wm switch-windows)"
sh="org.gnome.shell.keybindings"
printf '"overview":"%s","appGrid":"%s","quickSettings":"%s","screenshotUi":"%s",' "$(get $sh toggle-overview)" "$(get $sh toggle-application-view)" "$(get $sh toggle-quick-settings)" "$(get $sh show-screenshot-ui)"
printf '"play":"%s","next":"%s","previous":"%s","volumeUp":"%s","micMute":"%s"}\n' "$(get $mk play-static)" "$(get $mk next-static)" "$(get $mk previous-static)" "$(get $mk volume-up-static)" "$(get $mk mic-mute-static)"
