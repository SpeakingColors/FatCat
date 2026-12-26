#!/bin/bash
# The real Flatpak DAWs must see the plugin after the installer ran, and Reaper must load it.
s=$(realpath "$1"); n=$2; fail() { echo "::error::$*"; exit 1; }
sudo apt-get update -q; sudo apt-get install -yq flatpak xvfb dbus-user-session >/dev/null || fail tools
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}"; sudo mkdir -p "$XDG_RUNTIME_DIR"; sudo chown "$(id -u)" "$XDG_RUNTIME_DIR"
sudo flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
sudo flatpak install -y --noninteractive flathub com.bitwig.BitwigStudio fm.reaper.Reaper 2>&1 | tail -3
Xvfb :6 -screen 0 1600x1200x24 & sleep 2; export DISPLAY=:6
dbus-run-session -- "$s" --install || fail "installer reported a problem"
for a in com.bitwig.BitwigStudio fm.reaper.Reaper; do
  flatpak run --command=sh $a -c "find -L '/app/extensions/Plugins/vst3/$n.vst3' -name '*.so'" | grep . || fail "$a does not see the plugin"
  flatpak run --command=sh $a -c "ls -d ~/.vst3/'$n.vst3'" || echo "note: $a does not see ~/.vst3"
  flatpak run --command=sh $a -c "ldd '/app/extensions/Plugins/vst3/$n.vst3/Contents/x86_64-linux/$n.so'" | grep "not found" && fail "$a: missing libraries"
done
timeout 90 dbus-run-session -- flatpak run fm.reaper.Reaper -nosplash > r.log 2>&1
ini=$(find "$HOME/.var/app/fm.reaper.Reaper" "$HOME/.config/REAPER" -name 'reaper-vstplugins*.ini' 2>/dev/null | head -1); echo "scan file: $ini"; grep -i -E "$(echo "$n" | sed "s/[ -]/[ _-]/g")" "$ini" || { tail -5 r.log; fail "Reaper did not load the plugin"; }
dbus-run-session -- "$s" --remove || fail "remove"
flatpak run --command=sh com.bitwig.BitwigStudio -c "ls /app/extensions/Plugins/vst3" 2>/dev/null | grep "$n" && fail "still there after removing"
echo "::notice::Bitwig (Flatpak) sees it, Reaper (Flatpak) loaded it, removing leaves nothing"
