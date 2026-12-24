// The lobby of the split screen: over the main menu, built like the console's (START MATCH, SETTINGS; the players on the right).
#pragma once
#include "settings.h"

struct MapName { const char *file, *name, *picture; };
const MapName kMaps[] = {{"nazi_zombie_prototype", "Nacht der Untoten", "loadscreen_zombie1"}, {"nazi_zombie_asylum", "Zombie Verr\xfc""ckt", "loadscreen_zombie_asylum"},
                         {"nazi_zombie_sumpf", "Shi No Numa", "loadscreen_zombie_sumpf"}, {"nazi_zombie_factory", "Der Riese", "loadscreen_zombie_factory"}};
constexpr int kMapCount = int(sizeof kMaps / sizeof *kMaps);
bool map_there(int i) {  // the game runs in its own folder
  char path[120];
  snprintf(path, sizeof path, "zone\\english\\%s.ff", kMaps[i].file);
  return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}
enum { B_START, B_MAP, B_SETTINGS, B_COUNT };
struct Lobby {
  bool open = false, joined = false, picking = false, playing = false;  // playing: the match was started here, so player 2 takes part
  int line = B_START, map = 0, pick = 0;  // pick: the selected line while the list of maps is open
  DWORD hint = 0;  // until when "player 2 has to join" stands out
} g_lobby;
void start_match(const char* map);  // wawss.cpp
void lobby_open() { g_lobby.open = true, g_lobby.picking = false, g_lobby.line = B_START; }
void lobby_close() { g_lobby.open = false, g_lobby.joined = false; }
void pick_step(int by) {  // to the next map that is installed
  for (int i = 0; i < kMapCount; i++) {
    g_lobby.pick = (g_lobby.pick + by + kMapCount) % kMapCount;
    if (map_there(g_lobby.pick)) return;
  }
}
void pick_take(int i) {
  if (map_there(i)) g_lobby.map = i, g_lobby.picking = false;
}
void lobby_press(int line) {
  switch (line) {
    case B_START:
      if (!g_lobby.joined) return void(g_lobby.hint = GetTickCount() + 1500);
      g_lobby.open = false, g_lobby.playing = true;
      return start_match(kMaps[g_lobby.map].file);
    case B_MAP: return void((g_lobby.picking = true, g_lobby.pick = g_lobby.map));
    default: g_page = true, g_lines[0] = g_lines[1] = 0;
  }
}
void lobby_pads(WORD pressed1, WORD pressed2) {  // buttons that went down, once per picture; the first ones with repeats of the D-pad
  if (g_pads[1].slot < 0 && !pressed2) g_lobby.joined = g_lobby.joined && g_pads[1].on;
  if (g_lobby.picking) {
    if (pressed1 & X_UP) pick_step(-1);
    if (pressed1 & X_DOWN) pick_step(1);
    if (pressed1 & X_B) g_lobby.picking = false;
    else if (pressed1 & (X_A | X_START)) pick_take(g_lobby.pick);
    if (pressed2 & (X_A | X_START)) g_lobby.joined = true;
    return;
  }
  if (pressed1 & X_UP) g_lobby.line = (g_lobby.line + B_COUNT - 1) % B_COUNT;
  if (pressed1 & X_DOWN) g_lobby.line = (g_lobby.line + 1) % B_COUNT;
  if ((pressed1 | pressed2) & X_Y) return swap_controllers();
  if (pressed2 & X_B) g_lobby.joined = false;
  else if (pressed2 & (X_A | X_START)) g_lobby.joined = true;
  if (pressed1 & X_B) return lobby_close();
  if (pressed1 & X_START) return lobby_press(B_START);
  if (pressed1 & X_A) lobby_press(g_lobby.line);
}
int lobby_line_at(float x, float y, int h) {
  const float k = float(h) / 720;
  for (int i = 0; i < (g_lobby.picking ? kMapCount : int(B_COUNT)); i++) {
    const float b = g_lobby.picking ? kUnder + 35 * float(i) : kFirst + kStep * float(i), l = g_lobby.picking ? 370.f : 90.f;
    if (y / k > b - 25 && y / k <= b + 10 && x / k > l && x / k < l + 340) return i;
  }
  return -1;
}
// The pictures of the maps: their loading screens. The menus do not have them, so the game loads them for us (0x73c540, from its own files);
// around each stands a copy of a material of the menus.
struct MapPicture { uint32_t image[12]; uint32_t material[28]; uint32_t texture[4]; bool tried, there; } g_mapPictures[kMapCount];
void* picture(MapPicture& m, const char* name, const void* material) {  // material: what the copy is made of
  if (!material) return nullptr;
  const auto* like = static_cast<const uint32_t*>(material);
  const auto* entry = reinterpret_cast<const uint32_t*>(like[0x64 / 4]);
  if (!entry || !entry[3]) return nullptr;
  if (!m.tried) {
    m.tried = true;
    reinterpret_cast<uint8_t*>(m.image)[0xa] = 1;  // in full size
    reinterpret_cast<uint8_t*>(m.image)[0xb] = reinterpret_cast<const uint8_t*>(entry[3])[0xb];
    reinterpret_cast<uint8_t*>(m.image)[0x1e] = 3;
    m.image[8] = uint32_t(uintptr_t(name));
    m.there = (reinterpret_cast<int (*)(void*, void*)>(0x73c540)(m.image, reinterpret_cast<void*>(0x5dbd00)) & 0xff) && m.image[1];
    logf("picture %s: %s", name, m.there ? "ok" : "FAILED");
  }
  if (!m.there) return nullptr;
  uint32_t now[28], texture[4];
  memcpy(now, like, sizeof now), memcpy(texture, entry, sizeof texture);  // the menus may have been loaded anew
  now[0] = m.image[8], now[0x64 / 4] = uint32_t(uintptr_t(m.texture)), texture[3] = uint32_t(uintptr_t(m.image));
  if (memcmp(now, m.material, sizeof now) || memcmp(texture, m.texture, sizeof texture)) memcpy(m.texture, texture, sizeof texture), memcpy(m.material, now, sizeof now);
  return m.material;
}
void* map_picture(int i) { return map_there(i) ? picture(g_mapPictures[i], kMaps[i].picture, g_art.back) : nullptr; }
void draw_map_picture(int i, float x, float y, float w, float h, float k) {
  if (void* const m = map_picture(i)) reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, const float*, void*)>(0x6f58e0)(x * k, y * k, w * k, h * k, 0, 0, 1, 1, kWhite, m);
}
const char* pad_name(int player) {
  const Pad& p = g_pads[player];
  return p.slot >= 4 ? g_hid[p.slot - 4].name : p.slot >= 0 ? "Xbox Controller" : player ? "" : "Keyboard";
}
void draw_picker(int w, int h, bool ps) {  // the console's MISSION SELECT
  const float k = float(h) / 720, dark[4] = {0, 0, 0, 0.45f}, side[4] = {0, 0, 0, 0.45f}, line[4] = {0.24f, 0.25f, 0.25f, 1}, soft[4] = {0.6f, 0.66f, 0.66f, 1};
  const float right = float(w) / k - 1280;  // the column with the picture stands at the right edge, also on a wide screen
  page_frame(float(w), float(h), k, dark, "SETTINGS");
  line_back(kUnder, false, ps, k);
  put(kWhite, "MISSION SELECT", kLeft, kUnder, k);
  for (int i = 0; i < kMapCount; i++) {
    const bool on = i == g_lobby.pick;
    const float y = kUnder + 35 * float(i);
    line_back(y, on, ps, k, 404);
    put(on ? kGold : map_there(i) ? kGrey : kDark, kMaps[i].name, 404, y, k);
  }
  const float x = right + 944;
  ui_rect((right + 915) * k, (kStripEnd + 1) * k, float(w) - (right + 915) * k, (kPictureEnd - kStripEnd - 1) * k, side);
  ui_rect((right + 915) * k, (kStripEnd + 1) * k, 1, (kPictureEnd - kStripEnd - 1) * k, line);
  draw_map_picture(g_lobby.pick, x, 151, 240, 150, k);
  put(kGrey, "Nazi Zombies", x, 327, k, kSmall);
  put(kGrey, kMaps[g_lobby.pick].name, x, 349, k, kSmall);
  fade(x * k, 374 * k, 120 * k, 1, 0.5f, 0.5f, 0.5f, 0.1f, 1), fade((x + 120) * k, 374 * k, 120 * k, 1, 0.5f, 0.5f, 0.5f, 1, 0.1f);
  static const char* const about[] = {"Fight for the survival of your", "team against the horde of", "undead Nazis."};
  for (int i = 0; i < 3; i++) put(soft, about[i], x, 402 + 25.5f * float(i), k, kSmall);
  page_foot(ps ? "\x01""b Back" : "\x01""B Back", k);
}
void draw_lobby(int w, int h) {
  if (!g_lobby.open || g_page || !g_look.font || !g_look.titleFont) return;
  const bool ps = slot_ps(g_pads[0].slot), ps2 = slot_ps(g_pads[1].slot);
  if (g_lobby.picking) return draw_picker(w, h, ps);
  const float k = float(h) / 720, dark[4] = {0, 0, 0, 0.3f}, line[4] = {0.45f, 0.47f, 0.47f, 1}, panel[4] = {0.02f, 0.03f, 0.03f, 0.35f};
  const float blue[4] = {0.55f, 0.8f, 0.95f, 1};
  page_frame(float(w), float(h), k, dark);
  for (int i = 0; i < B_COUNT; i++) {
    static const char* const names[] = {"START MATCH", "MISSION SELECT", "SETTINGS"};
    const float y = kFirst + kStep * float(i);
    const bool on = i == g_lobby.line;
    line_back(y, on, ps, k);
    put(i == B_START && !g_lobby.joined ? kDark : on ? kGold : kGrey, names[i], kLeft, y, k);
  }
  char t[120];
  draw_map_picture(g_lobby.map, 117, 423.5f, 320, 179, k);
  snprintf(t, sizeof t, "Nazi Zombies on %s", kMaps[g_lobby.map].name);
  put(kGrey, t, 117, 620, k, kSmall);
  // the players, on the right as wide as the console's list
  const float pl = float(w) / k - 504, pw = 408, x = pl + 23, top = (kStripEnd + 1) * k, high = (kPictureEnd - kStripEnd - 1) * k;
  fade((pl - 26) * k, top, 26 * k, high, 0, 0, 0, 0, 0.75f), fade((pl + pw) * k, top, 26 * k, high, 0, 0, 0, 0.75f, 0);
  ui_rect(pl * k, top, pw * k, high, panel);
  fade(pl * k, 594 * k, pw / 2 * k, 23.5f * k, 0.28f, 0.28f, 0.3f, 0.45f, 1), fade((pl + pw / 2) * k, 594 * k, pw / 2 * k, 23.5f * k, 0.28f, 0.28f, 0.3f, 1, 0.45f);
  put(kGrey, "Name", x, 120, k, kSmall);
  ui_rect(pl * k, 125 * k, pw * k, 1, line);
  put(kGrey, "Player 1", x, 147, k, kSmall);
  put(kDark, pad_name(0), x + 120, 147, k, kSmall);
  if (g_lobby.joined) {
    put(blue, "Player 2", x, 174.5f, k, kSmall);
    put(kDark, pad_name(1), x + 120, 174.5f, k, kSmall);
  } else {
    if (g_pads[1].slot >= 0) snprintf(t, sizeof t, "Press %s to join", ps2 ? "\x01""a" : "\x01""A");
    else snprintf(t, sizeof t, "Connect a second controller");
    put(int(g_lobby.hint - GetTickCount()) > 0 ? kGold : kGrey, t, x, 174.5f, k, kSmall);
  }
  snprintf(t, sizeof t, "%s Back      %s Swap Controllers", ps ? "\x01""b" : "\x01""B", ps ? "\x01""d" : "\x01""D");
  page_foot(t, k);
}
