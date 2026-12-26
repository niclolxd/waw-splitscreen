// The lobby of the split screen: over the main menu, built like the console's (START MATCH, SETTINGS; the players on the right).
#pragma once
#include "settings.h"
#include "maps.h"

// The console has two entries in its main menu, for the campaign and the zombies, and one lobby for both; here the lobby's GAME MODE says which.
const std::vector<MapEntry>& maps() { return g_set.campaign ? g_missions : g_maps; }
int own_maps() { return g_set.campaign ? kMissions : kOwnMaps; }  // those of the game; the community's come after them
int map_count() { return int(maps().size()); }
bool map_there(int i) {  // the game runs in its own folder
  if (i < 0 || i >= map_count()) return false;
  return !maps()[size_t(i)].mod.empty() || is_file("zone\\english\\" + maps()[size_t(i)].file + ".ff");
}
enum { B_START, B_MAP, B_MODE, B_SKILL, B_SCORING, B_SETTINGS };
int lobby_lines() { return g_set.campaign ? 6 : 4; }
int lobby_kind(int i) { return !g_set.campaign && i == 3 ? int(B_SETTINGS) : i; }  // which of them stands in line i
struct Lobby {
  bool open = false, joined = false, picking = false, playing = false;  // playing: the match was started here, so player 2 takes part
  int line = B_START, map = 0, other = 0, pick = 0;  // pick: the selected line while the list of maps is open; other: the map chosen in the other game mode
  float top = 0;   // how far the list is moved up, in lines
  DWORD hint = 0;  // until when "player 2 has to join" stands out
} g_lobby;
void start_match(const char* map);  // wawss.cpp
// The list, in lines of 35: the game's maps, a little room, the heading, the maps of the community.
constexpr float kHeading = 4.4f, kSeen = 12.4f;
float map_row(int i) { return i < own_maps() ? float(i) : float(i) + 1.3f; }
void lobby_open() {
  maps_find();
  if (g_lobby.map >= map_count()) g_lobby.map = 0;
  g_lobby.open = true, g_lobby.picking = false, g_lobby.line = B_START; }
void lobby_close() { g_lobby.open = false, g_lobby.joined = false; }
void pick_step(int by) {  // to the next map that is installed
  for (int i = 0; i < map_count(); i++) {
    g_lobby.pick = (g_lobby.pick + by + map_count()) % map_count();
    if (map_there(g_lobby.pick)) return;
  }
}
void pick_take(int i) {
  if (map_there(i)) g_lobby.map = i, g_lobby.picking = false;
}
void rule_step(int kind, int by) {  // the lines with a value
  if (kind == B_MODE) g_set.campaign = !g_set.campaign, std::swap(g_lobby.map, g_lobby.other), g_lobby.top = 0;
  else if (kind == B_SKILL) g_set.skill = (g_set.skill + by + 4) % 4;
  else if (kind == B_SCORING) g_set.scoring = !g_set.scoring;
  else return;
  settings_save();
}
void lobby_press(int line) {
  switch (lobby_kind(line)) {
    case B_START:
      if (!g_lobby.joined) return void(g_lobby.hint = GetTickCount() + 1500);
      g_lobby.open = false, g_lobby.playing = true;
      if (const MapEntry& m = maps()[size_t(g_lobby.map)]; _stricmp(m.mod.c_str(), mod_now().c_str())) return mod_load(m.mod, m.file);
      else return start_match(m.file.c_str());
    case B_MAP: return void((maps_find(), g_lobby.map = g_lobby.map < map_count() ? g_lobby.map : 0, g_lobby.picking = true, g_lobby.pick = g_lobby.map));
    case B_MODE: case B_SKILL: case B_SCORING: return rule_step(lobby_kind(line), 1);
    default: g_page = true, g_lines[0] = g_lines[1] = 0;
  }
}
void lobby_pads(WORD pressed1, WORD pressed2) {  // buttons that went down, once per picture; the first ones with repeats of the D-pad
  if (g_pads[1].slot < 0 && !pressed2) g_lobby.joined = g_lobby.joined && g_pads[1].on;
  if (g_lobby.picking) {
    if (pressed1 & X_UP) pick_step(-1);
    if (pressed1 & X_DOWN) pick_step(1);
    if (pressed1 & (X_LB | X_RB)) {  // a page at once, not around the end
      const int to = g_lobby.pick + (pressed1 & X_RB ? 10 : -10);
      g_lobby.pick = to < 0 ? 0 : to >= map_count() ? map_count() - 1 : to;
      if (!map_there(g_lobby.pick)) pick_step(1);
    }
    if (pressed1 & X_B) g_lobby.picking = false;
    else if (pressed1 & (X_A | X_START)) pick_take(g_lobby.pick);
    if (pressed2 & (X_A | X_START)) g_lobby.joined = true;
    return;
  }
  if (pressed1 & X_UP) g_lobby.line = (g_lobby.line + lobby_lines() - 1) % lobby_lines();
  if (pressed1 & X_DOWN) g_lobby.line = (g_lobby.line + 1) % lobby_lines();
  if (pressed1 & (X_LEFT | X_RIGHT)) rule_step(lobby_kind(g_lobby.line), pressed1 & X_RIGHT ? 1 : -1);
  if ((pressed1 | pressed2) & X_Y) return swap_controllers();
  if (pressed2 & X_B) g_lobby.joined = false;
  else if (pressed2 & (X_A | X_START)) g_lobby.joined = true;
  if (pressed1 & X_B) return lobby_close();
  if (pressed1 & X_START) return lobby_press(B_START);
  if (pressed1 & X_A) lobby_press(g_lobby.line);
}
int lobby_line_at(float x, float y, int h) {
  const float k = float(h) / 720;
  for (int i = 0; i < (g_lobby.picking ? map_count() : lobby_lines()); i++) {
    const float row = map_row(i) - g_lobby.top;
    if (g_lobby.picking && (row < 0 || row > kSeen)) continue;
    const float b = g_lobby.picking ? kUnder + 35 * row : kFirst + kStep * float(i), l = g_lobby.picking ? 370.f : 90.f;
    if (y / k > b - 25 && y / k <= b + 10 && x / k > l && x / k < l + 340) return i;
  }
  return -1;
}
// The pictures of the maps: their loading screens. The menus do not have them, so the game loads them for us (0x73c540, from its own files);
// around each stands a copy of a material of the menus.
struct MapPicture { uint32_t image[12]; uint32_t material[28]; uint32_t texture[4]; bool tried, there; } g_mapPictures[kOwnMaps + kMissions], g_sidePicture;
// They belong to the device they were made on. After the picture is set up anew (another mod, another size) the old ones crashed the driver: given back before, made again later.
void picture_forget(MapPicture& m) {
    if (m.there && m.image[1]) reinterpret_cast<IUnknown*>(uintptr_t(m.image[1]))->Release();
    m = MapPicture{};
}
void pictures_forget() {
  for (MapPicture& m : g_mapPictures) picture_forget(m);
  picture_forget(g_sidePicture);
  glyphs_forget(true);
}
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
void* map_picture(int i) { return i < own_maps() && map_there(i) ? picture(g_mapPictures[g_set.campaign ? kOwnMaps + i : i], maps()[size_t(i)].picture, g_art.back) : nullptr; }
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
  float& top = g_lobby.top;
  const float here = map_row(g_lobby.pick), end = map_row(map_count() - 1);
  if (here < top) top = here;
  if (here > top + kSeen) top = here - kSeen;
  if (g_lobby.pick == own_maps() && top > kHeading) top = kHeading;  // the first of the community with its heading
  if (top > end - kSeen) top = end > kSeen ? end - kSeen : 0;
  if (map_count() > own_maps() && kHeading >= top && kHeading - top <= kSeen) put(kWhite, "COMMUNITY MAPS", 404, kUnder + 35 * (kHeading - top), k);
  for (int i = 0; i < map_count(); i++) {
    const bool on = i == g_lobby.pick;
    if (map_row(i) < top - 0.01f || map_row(i) > top + kSeen + 0.01f) continue;
    const float y = kUnder + 35 * (map_row(i) - top);
    line_back(y, on, ps, k, 404);
    put(on ? kGold : map_there(i) ? kGrey : kDark, maps()[size_t(i)].name.c_str(), 404, y, k);
  }
  for (int up = 0; up < 2; up++) {  // a small arrow where the list goes on
    if (up ? top <= 0 : end <= top + kSeen) continue;
    for (int i = 0; i < 7; i++) ui_rect((380 - float(i)) * k, (up ? 163 + float(i) : 612 - float(i)) * k, (2 * float(i) + 1) * k, 1.05f * k, kGrey);
  }
  const float x = right + 944;
  ui_rect((right + 915) * k, (kStripEnd + 1) * k, float(w) - (right + 915) * k, (kPictureEnd - kStripEnd - 1) * k, side);
  ui_rect((right + 915) * k, (kStripEnd + 1) * k, 1, (kPictureEnd - kStripEnd - 1) * k, line);
  draw_map_picture(g_lobby.pick, x, 151, 240, 150, k);
  put(kGrey, g_set.campaign ? (g_set.scoring ? "Competitive Co-Op" : "Cooperative Campaign") : g_lobby.pick < own_maps() ? "Nazi Zombies" : "Community Map", x, 327, k, kSmall);
  put(kGrey, maps()[size_t(g_lobby.pick)].name.c_str(), x, 349, k, kSmall);
  fade(x * k, 374 * k, 120 * k, 1, 0.5f, 0.5f, 0.5f, 0.1f, 1), fade((x + 120) * k, 374 * k, 120 * k, 1, 0.5f, 0.5f, 0.5f, 1, 0.1f);
  static const char* const about[] = {"Fight for the survival of your", "team against the horde of", "undead Nazis."};
  static const char* const made[] = {"Made by players of the game.", "It is loaded first, which", "takes a moment."};
  static const char* const coop[] = {"Fight your way through the", "campaign missions together.", ""};
  static const char* const score[] = {"Compete for the high score as", "you fight your way through", "the campaign missions."};
  for (int i = 0; i < 3; i++) put(soft, g_set.campaign ? (g_set.scoring ? score[i] : coop[i]) : g_lobby.pick < own_maps() ? about[i] : made[i], x, 402 + 25.5f * float(i), k, kSmall);
  char foot[80];
  if (end > kSeen) snprintf(foot, sizeof foot, "%s Back      %s %s Page      %d of %d", ps ? "\x01""b" : "\x01""B", ps ? "\x01""e" : "\x01""i", ps ? "\x01""f" : "\x01""j", g_lobby.pick + 1, map_count());
  else snprintf(foot, sizeof foot, "%s Back", ps ? "\x01""b" : "\x01""B");
  page_foot(foot, k);
}
#ifdef WAWSS_TEST
void glyph_sheet(float w, float h) {
  if (!getenv("GLYPHSHEET")) return;
  const float back[4] = {0.1f, 0.1f, 0.12f, 1};
  ui_rect(0, 0, w, h, back);
  static const char* const rows[] = {"Xbox  \x01""A \x01""B \x01""C \x01""D \x01""i \x01""j \x01""k \x01""l \x01""z \x01""s end", "PS  \x01""a \x01""b \x01""c \x01""d \x01""e \x01""f \x01""g \x01""h \x01""y \x01""o end", "Pad  \x01""m \x01""n \x01""u \x01""v \x01""w \x01""x \x01""q end"};
  float y = h * 0.08f;
  for (const float s : {0.5f, 0.8f, 1.2f, 1.9f})
    for (const char* r : rows) shadowed(kWhite, r, g_look.font, w * 0.03f, y, g_look.sx * s, g_look.sy * s), y += h * (0.022f + 0.036f * s);
}
#endif
void draw_lobby(int w, int h) {
#ifdef WAWSS_TEST
  struct Sheet { float w, h; ~Sheet() { glyph_sheet(w, h); } } sheet{float(w), float(h)};
#endif
  if (!g_lobby.open || g_page || !g_look.font || !g_look.titleFont) return;
  const bool ps = is_ps(g_pads[0]), ps2 = is_ps(g_pads[1]);
  if (g_lobby.picking) return draw_picker(w, h, ps);
  const float k = float(h) / 720, dark[4] = {0, 0, 0, 0.3f}, line[4] = {0.45f, 0.47f, 0.47f, 1}, panel[4] = {0.02f, 0.03f, 0.03f, 0.35f};
  const float blue[4] = {0.55f, 0.8f, 0.95f, 1};
  page_frame(float(w), float(h), k, dark);
  for (int i = 0; i < lobby_lines(); i++) {
    static const char* const names[] = {"START MATCH", "MISSION SELECT", "GAME MODE", "DIFFICULTY", "COMPETITIVE SCORING", "SETTINGS"};
    static const char* const skills[] = {"Recruit", "Regular", "Hardened", "Veteran"};
    const int kind = lobby_kind(i);
    const float y = kFirst + kStep * float(i);
    const bool on = i == g_lobby.line;
    line_back(y, on, ps, k);
    put(i == B_START && !g_lobby.joined ? kDark : on ? kGold : kGrey, names[kind], kLeft, y, k);
    const char* const value = kind == B_MODE ? (g_set.campaign ? "Cooperative Campaign" : "Nazi Zombies") : kind == B_SKILL ? skills[g_set.skill] : kind == B_SCORING ? (g_set.scoring ? "Enabled" : "Disabled") : nullptr;
    if (value) put(on ? kGold : kGrey, value, 440, y, k);
  }
  char t[120];
  draw_map_picture(g_lobby.map, 117, 423.5f, 320, 179, k);
  snprintf(t, sizeof t, "%s on %s", !g_set.campaign ? "Nazi Zombies" : g_set.scoring ? "Competitive Co-Op" : "Cooperative Campaign", maps()[size_t(g_lobby.map)].name.c_str());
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
