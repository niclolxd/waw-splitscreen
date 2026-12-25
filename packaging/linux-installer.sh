#!/usr/bin/env bash
# World at War split-screen for Linux (SteamOS, Steam Machine, Steam Deck and others). Everything is inside this file, nothing is downloaded.
# In a terminal:  bash waw-splitscreen-linux-installer.sh     Options: --install, --uninstall, --game FOLDER
# Play in Steam starts the mod: the game's program gets the name CoDWaW_game.exe, a small launcher takes its place. --uninstall turns that back.
set -u
VERSION=@VERSION@
SUM=@SUM@          # SHA-256 of the archive at the end of this file
APP=10090          # number of the game on Steam
EXE=CoDWaW.exe
REAL=CoDWaW_game.exe
LIST=wawss-installed.txt
TITLE="World at War split-screen $VERSION"

gui=0
[ -t 0 ] || { [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v zenity >/dev/null && gui=1; }
say() { if [ $gui = 1 ]; then zenity --info --title "$TITLE" --width 560 --no-markup --text "$1" 2>/dev/null; else printf '\n%s\n' "$1"; fi; }
fail() { if [ $gui = 1 ]; then zenity --error --title "$TITLE" --width 480 --no-markup --text "$1" 2>/dev/null; else printf '\n%s\n' "$1" >&2; fi; exit 1; }

# Is this file the game (version 1.7 from Steam), or our launcher under its name? By size: the launcher is small.
is_the_game() { local n; n=$(stat -c %s -- "$1" 2>/dev/null) || return 1; [ "$n" -gt 5000000 ] && [ "$n" -lt 7000000 ]; }
is_folder() { [ -n "$1" ] && { is_the_game "$1/$EXE" || is_the_game "$1/$REAL"; }; }
find_game() {  # every Steam there may be, every library in it (other drives, SD cards)
  local root lib dir
  for root in "$HOME/.local/share/Steam" "$HOME/.steam/steam" "$HOME/.steam/root" "$HOME/.var/app/com.valvesoftware.Steam/.local/share/Steam" "$HOME/snap/steam/common/.local/share/Steam"; do
    [ -d "$root/steamapps" ] || continue
    { printf '%s\n' "$root"; sed -n 's/^[[:space:]]*"path"[[:space:]]*"\(.*\)"[[:space:]]*$/\1/p' "$root/steamapps/libraryfolders.vdf" 2>/dev/null; } | while IFS= read -r lib; do
      [ -f "$lib/steamapps/appmanifest_$APP.acf" ] || continue
      dir=$(sed -n 's/^[[:space:]]*"installdir"[[:space:]]*"\(.*\)"[[:space:]]*$/\1/p' "$lib/steamapps/appmanifest_$APP.acf" | head -n 1)
      [ -n "$dir" ] && is_folder "$lib/steamapps/common/$dir" && printf '%s\n' "$lib/steamapps/common/$dir"
    done
  done | head -n 1
}
running() {  # the program itself, not a terminal or an editor with its name on the command line
  local p
  for p in /proc/[0-9]*; do
    case $(tr '\0' '\n' < "$p/cmdline" 2>/dev/null | head -n 1) in *[/\\]"$EXE"|*[/\\]"$REAL") return 0 ;; esac
  done
  return 1
}

action='' game=''
while [ $# -gt 0 ]; do
  case $1 in
    --install) action=install ;;
    --uninstall) action=uninstall ;;
    --game) shift; game=${1:-}; game=${game%/} ;;
    *) fail "Unknown option: $1" ;;
  esac
  shift
done
[ -n "$game" ] || game=$(find_game)
if [ -z "$game" ] && [ $gui = 1 ]; then
  game=$(zenity --file-selection --directory --title "The game was not found. Choose its folder, the one with $EXE" 2>/dev/null)
fi
is_folder "$game" || fail "Call of Duty: World at War (version 1.7) was not found. Install it with Steam first. If it is there, let Steam check its files (Properties, Installed Files) or name its folder with --game FOLDER."

have=0
[ -f "$game/wawss.dll" ] || [ -f "$game/$LIST" ] && have=1
if [ -z "$action" ]; then
  if [ $gui = 1 ]; then
    if [ $have = 1 ]; then
      answer=$(zenity --question --title "$TITLE" --width 480 --no-markup --text "The mod is installed in
$game" --ok-label "Update" --extra-button "Uninstall" --cancel-label "Close" 2>/dev/null); code=$?
      if [ "$answer" = Uninstall ]; then action=uninstall; elif [ $code = 0 ]; then action=install; else exit 0; fi
    else
      zenity --question --title "$TITLE" --width 480 --no-markup --text "Install the mod into
$game ?" --ok-label "Install" --cancel-label "Close" 2>/dev/null || exit 0
      action=install
    fi
  else
    printf '\n%s\nGame: %s\n' "$TITLE" "$game"
    if [ $have = 1 ]; then printf '[1] Update   [2] Uninstall   [other] Close: '; else printf '[1] Install   [other] Close: '; fi
    read -r answer
    case $answer in 1) action=install ;; 2) [ $have = 1 ] && action=uninstall || exit 0 ;; *) exit 0 ;; esac
  fi
fi
running && fail "The game is running. Close it first."

if [ $action = uninstall ]; then
  if is_the_game "$game/$REAL"; then  # first of all the game gets its name back
    if is_the_game "$game/$EXE"; then rm -f -- "$game/$REAL"  # Steam has put a fresh one there
    else mv -f -- "$game/$REAL" "$game/$EXE" || fail "$EXE cannot be put back in $game."; fi
  fi
  rm -f -- "$game/wawss.dll" "$game/wawss-readme.txt" "$game/wawss.log" "$game/wawss.cfg" "$game/$LIST"
  say "The mod is gone. The game is as it was."
  exit 0
fi

tmp=$(mktemp -d) || fail "No room for temporary files."
trap 'rm -rf "$tmp"' EXIT
sed '1,/^__ARCHIVE__$/d' "$0" | base64 -d > "$tmp/mod.tar.gz" 2>/dev/null
[ "$(sha256sum "$tmp/mod.tar.gz" | cut -d' ' -f1)" = "$SUM" ] || fail "This file is damaged. Download it again."
mkdir "$tmp/mod" && tar -xzf "$tmp/mod.tar.gz" -C "$tmp/mod" || fail "The file cannot be unpacked."
put() { cp -- "$1" "$game/$2.new" && mv -f -- "$game/$2.new" "$game/$2" || { rm -f -- "$game/$2.new"; return 1; }; }
put "$tmp/mod/wawss.dll" wawss.dll && put "$tmp/mod/README.txt" wawss-readme.txt || fail "The mod cannot be written into $game."
# Last, so that nothing is half done: the game gets its second name, the launcher its first. If that fails the game goes back.
moved=0
if is_the_game "$game/$EXE"; then mv -f -- "$game/$EXE" "$game/$REAL" && moved=1 || fail "$EXE cannot be renamed in $game."; fi
is_the_game "$game/$REAL" || fail "The game's program is missing. Let Steam check the game's files (Properties, Installed Files), then try again."
put "$tmp/mod/wawss.exe" "$EXE" || { [ $moved = 1 ] && mv -f -- "$game/$REAL" "$game/$EXE"; fail "The launcher cannot be written into $game."; }
printf 'wawss.dll\nwawss-readme.txt\n' > "$game/$LIST"
say "The mod is installed. Press Play in Steam, choose Singleplayer, then COOPERATIVE > SPLIT-SCREEN.

Give every controller a gamepad layout in Steam's controller settings.
If Steam repairs or updates the game, run this once more. Maps made by players go into
$(dirname "$(dirname "$game")")/compatdata/$APP/pfx/drive_c/users/steamuser/AppData/Local/Activision/CoDWaW/mods
(that folder is there once the game was started)."
exit 0
__ARCHIVE__
