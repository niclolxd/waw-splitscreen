// The lobby of the split screen: over the main menu, built like the console's (START MATCH, SETTINGS; the players on the right).
#pragma once
#include "settings.h"

struct MapName { const char *file, *name; };
const MapName kMaps[] = {{"nazi_zombie_prototype", "Nacht der Untoten"}, {"nazi_zombie_asylum", "Verruckt"}, {"nazi_zombie_sumpf", "Shi No Numa"}, {"nazi_zombie_factory", "Der Riese"}};
constexpr int kMapCount = int(sizeof kMaps / sizeof *kMaps);
bool map_there(int i) {  // the game runs in its own folder
  char path[120];
  snprintf(path, sizeof path, "zone\\english\\%s.ff", kMaps[i].file);
  return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}
enum { B_START, B_MAP, B_SETTINGS, B_COUNT };
struct Lobby {
  bool open = false, joined = false, playing = false;  // playing: the match was started here, so player 2 takes part
  int line = B_START, map = 0;
  DWORD hint = 0;  // until when "player 2 has to join" stands out
} g_lobby;
void start_match(const char* map);  // wawss.cpp
void lobby_open() { g_lobby.open = true, g_lobby.line = B_START; }
void lobby_close() { g_lobby.open = false, g_lobby.joined = false; }
void lobby_map(int by) {
  for (int i = 0; i < kMapCount; i++) {
    g_lobby.map = (g_lobby.map + by + kMapCount) % kMapCount;
    if (map_there(g_lobby.map)) return;
  }
}
void lobby_press(int line) {
  switch (line) {
    case B_START:
      if (!g_lobby.joined) return void(g_lobby.hint = GetTickCount() + 1500);
      g_lobby.open = false, g_lobby.playing = true;
      return start_match(kMaps[g_lobby.map].file);
    case B_MAP: return lobby_map(1);
    default: g_page = true, g_line = 0, g_whose = 0;
  }
}
void lobby_pads(WORD pressed1, WORD pressed2) {  // buttons that went down, once per picture; the first ones with repeats of the D-pad
  if (g_pads[1].slot < 0 && !pressed2) g_lobby.joined = g_lobby.joined && g_pads[1].on;
  if (pressed1 & X_UP) g_lobby.line = (g_lobby.line + B_COUNT - 1) % B_COUNT;
  if (pressed1 & X_DOWN) g_lobby.line = (g_lobby.line + 1) % B_COUNT;
  if (g_lobby.line == B_MAP && (pressed1 & (X_LEFT | X_RIGHT))) lobby_map(pressed1 & X_LEFT ? -1 : 1);
  if ((pressed1 | pressed2) & X_Y) return swap_controllers();
  if (pressed2 & X_B) g_lobby.joined = false;
  else if (pressed2 & (X_A | X_START)) g_lobby.joined = true;
  if (pressed1 & X_B) return lobby_close();
  if (pressed1 & X_START) return lobby_press(B_START);
  if (pressed1 & X_A) lobby_press(g_lobby.line);
}
struct LobbyLook { float k, left, right, first, step; };
LobbyLook lobby_look(int h) { const float k = float(h) / 720; return {k, 140 * k, 797 * k, 164 * k, 36 * k}; }
int lobby_line_at(float x, float y, int h) {
  const LobbyLook l = lobby_look(h);
  const float at = (y - l.first + l.step * 0.72f) / l.step;
  return x < 600 * l.k && at >= 0 && at < float(int(B_COUNT)) ? int(at) : -1;
}
const char* pad_name(int player) {
  const Pad& p = g_pads[player];
  return p.slot >= 4 ? g_hid[p.slot - 4].name : p.slot >= 0 ? "Xbox Controller" : player ? "" : "Keyboard";
}
void draw_lobby(int w, int h) {
  if (!g_lobby.open || g_page || !g_look.font || !g_look.titleFont) return;
  const LobbyLook l = lobby_look(h);
  const float k = l.k, fw = float(w), black[4] = {0, 0, 0, 1}, dark[4] = {0, 0, 0, 0.45f}, line[4] = {0.45f, 0.47f, 0.47f, 1}, panel[4] = {0.02f, 0.03f, 0.03f, 0.62f};
  const float blue[4] = {0.55f, 0.8f, 0.95f, 1};
  const bool ps = slot_ps(g_pads[0].slot), ps2 = slot_ps(g_pads[1].slot);
  void* const f = g_look.font;
  const float sx = g_look.sx, sy = g_look.sy;
  ui_rect(0, 0, fw, 80 * k, black);
  ui_rect(0, 80 * k, fw, 560 * k, dark);
  ui_rect(0, 640 * k, fw, float(h) - 640 * k, black);
  for (int i = 0; i < 24; i++) {
    const float c[4] = {0.2f, 0.22f, 0.22f, 0.8f * float(23 - i) / 23};
    ui_rect(fw * float(i) / 24, 80 * k, fw / 24, 37 * k, c);
  }
  ui_rect(0, 117 * k, fw, 1, line);
  ui_rect(0, 640 * k, fw, 1, line);
  shadowed(kWhite, "SPLIT-SCREEN", g_look.titleFont, l.left, 112 * k, g_look.titleSx, g_look.titleSy);
  for (int i = 0; i < B_COUNT; i++) {
    static const char* const names[] = {"START MATCH", "MAP", "SETTINGS"};
    const float y = l.first + l.step * float(i);
    const bool on = i == g_lobby.line;
    if (on) {
      bar(l.left - 38 * k, y - l.step * 0.72f, 300 * k, l.step * 0.86f, false);
      shadowed(kWhite, ps ? "\x01""a" : "\x01""A", f, l.left - 42 * k, y, sx, sy);
    }
    shadowed(i == B_START && !g_lobby.joined ? kDark : on ? kGold : kGrey, names[i], f, l.left, y, sx, sy);
    if (i == B_MAP) shadowed(on ? kGold : kGrey, kMaps[g_lobby.map].name, f, l.left + 110 * k, y, sx, sy);
  }
  // the players
  const float pl = l.right - 22 * k, pw = 400 * k;
  ui_rect(pl, 118 * k, pw, 510 * k, panel);
  shadowed(kGrey, "Name", f, l.right, 140 * k, sx, sy);
  ui_rect(pl, 146 * k, pw, 1, line);
  shadowed(kWhite, "Player 1", f, l.right, 176 * k, sx, sy);
  shadowed(kDark, pad_name(0), f, l.right + 130 * k, 176 * k, sx * 0.85f, sy * 0.85f);
  const float y2 = 208 * k;
  if (g_lobby.joined) {
    shadowed(blue, "Player 2", f, l.right, y2, sx, sy);
    shadowed(kDark, pad_name(1), f, l.right + 130 * k, y2, sx * 0.85f, sy * 0.85f);
  } else {
    char t[60];
    if (g_pads[1].slot >= 0) snprintf(t, sizeof t, "Press %s to join", ps2 ? "\x01""a" : "\x01""A");
    else snprintf(t, sizeof t, "Connect a second controller");
    shadowed(int(g_lobby.hint - GetTickCount()) > 0 ? kGold : kGrey, t, f, l.right, y2, sx, sy);
  }
  char t[120];
  snprintf(t, sizeof t, "%s Back      %s Swap Controllers", ps ? "\x01""b" : "\x01""B", ps ? "\x01""d" : "\x01""D");
  shadowed(kWhite, t, f, l.left, 668 * k, sx, sy);
}
