#!/bin/sh
# In a clean Fedora: the install test, then what a double click does in KDE (KIO starts the file, the window must open).
set -e
dnf install -yq xorg-x11-server-Xvfb xdotool desktop-file-utils kde-cli-tools dbus-daemon file ImageMagick alsa-lib freetype fontconfig libX11 libXext libXinerama libXrandr libXcursor mesa-libGL google-noto-sans-fonts >/dev/null 2>&1 || dnf install -y xorg-x11-server-Xvfb xdotool desktop-file-utils kde-cli-tools dbus-daemon alsa-lib freetype fontconfig | tail -5
cat /etc/fedora-release; cp "/w/out/$NAME-Setup" /tmp/; s="/tmp/$NAME-Setup"
Xvfb :5 -screen 0 1500x1100x24 >/dev/null 2>&1 & sleep 2; export DISPLAY=:5
sh /w/packaging/linux-setup/test.sh "$s" "$PRODUCT"
useradd -m u; cp "$s" /home/u/; chown u "/home/u/$NAME-Setup"
su u -c "export DISPLAY=:5 XDG_RUNTIME_DIR=/tmp/r KDE_SESSION_VERSION=6 XDG_CURRENT_DESKTOP=KDE; mkdir -p -m 700 /tmp/r; K=\$(command -v kioclient || command -v kioclient6); timeout 40 dbus-run-session -- sh -c \"\$K exec 'file:///home/u/$NAME-Setup' & sleep 15; xdotool search --name '$PRODUCT Setup'\"" > /tmp/k.log 2>&1 || true
cat /tmp/k.log; grep -Eq '^[0-9]+$' /tmp/k.log || { echo "::error::KDE did not open the installer: $(tail -3 /tmp/k.log | tr '\n' ' ')"; exit 1; }
echo "::notice::Fedora: installs, updates, removes; KDE opens it on a double click"
