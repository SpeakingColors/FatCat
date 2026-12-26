#!/bin/sh
# Installs, updates and removes for real in an empty home folder.  test.sh Purrrverb-Setup Purrrverb
s=$(realpath "$1"); n=$2; slug=$(echo "$n" | tr A-Z a-z | tr -d ' '); f=0
export HOME="$(mktemp -d)/my home"; mkdir -p "$HOME/.vst3/Other.vst3" "$HOME/.config/Studio 87/$n"; unset XDG_DATA_HOME XDG_CONFIG_HOME
echo mine > "$HOME/.config/Studio 87/$n/a.ssp"; echo x > "$HOME/.vst3/Other.vst3/x"
[ "$n" = Purrrverb ] && mkdir -p "$HOME/.vst3/shimmerstuff.vst3"
ok() { if eval "$2"; then echo "ok:   $1"; else echo "FAIL: $1"; f=1; fi; }
d="$HOME/.local/share/Studio 87/$n"; v="$HOME/.vst3/$n.vst3"
ok "installs" '"$s" --install'
ok "plugin is there and complete" 'test -f "$v/Contents/Resources/moduleinfo.json" && test -x "$(find "$v" -name "*.so")"'
ok "plugin finds its libraries" '! ldd "$(find "$v" -name "*.so")" | grep "not found"'
ok "app is there and can start" 'test -x "$d/$n" && ! ldd "$d/$n" | grep "not found"'
ok "menu entry, icon, manual" 'test -f "$HOME/.local/share/applications/studio87-$slug.desktop" && test -s "$HOME/.local/share/icons/hicolor/256x256/apps/studio87-$slug.png" && test -s "$d/$n manual.pdf"'
command -v desktop-file-validate >/dev/null && ok "menu entry is valid" 'desktop-file-validate "$HOME/.local/share/applications/studio87-$slug.desktop"'
ok "old name removed, other plugins kept" '! test -e "$HOME/.vst3/shimmerstuff.vst3" && test -f "$HOME/.vst3/Other.vst3/x"'
n0=$(ls -A "$HOME/.vst3" | wc -l); echo junk > "$v/junk"; ok "installs over itself" '"$s" --install && ! test -e "$v/junk"'
ok "no temporary files" 'test "$(ls -A "$HOME/.vst3" | wc -l)" = "$n0" && ! ls -A "$HOME/.vst3" | grep "^\."'
ok "the kept remover removes" '"$d/Remove $n" --remove'
ok "nothing left but the presets and other plugins" 'test "$(find "$HOME" -type f | wc -l)" = 2 && ! test -e "$HOME/.local/share/Studio 87"'
"$s" --install >/dev/null; ok "removes presets when asked" '"$s" --remove --presets && ! test -e "$HOME/.config/Studio 87"'
head -c 12000000 "$s" > "$HOME/cut"; chmod +x "$HOME/cut"; ok "a broken download is refused" '! "$HOME/cut" --install && ! test -e "$v"'
exit $f
