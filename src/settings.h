// The settings of the split screen: an entry "SPLIT-SCREEN" below QUIT in the pause menu, and a page that looks like the game's options.
// Letters, sizes and places are taken from the game's own lines while it draws them.
#pragma once
#include "buttons.h"
#include "rumble.h"

struct Settings {
  int sens[2] = {4, 4};       // 1 to 10; 4 is the game's own speed
  bool invert[2] = {};
  int fov[2] = {65, 65};      // 65 to 90
  bool sideBySide = false, swapped = false;  // swapped: player 1 has the lower or the right half
  int hud = 100;              // percent
} g_set;
struct Row { float x, y; int w; };  // a line the game has drawn: where, how wide
struct MenuLook {
  void *font = nullptr, *titleFont = nullptr;
  float sx = 1, sy = 1, titleX = 0, titleY = 0, titleSx = 1, titleSy = 1;
  Row quit{}, above{}, online{}, lan{};
  bool left = false;          // the COOPERATIVE menu, whose lines begin on the left
  DWORD aboveAt = 0, onlineAt = 0, lanAt = 0;
  DWORD at = 0;               // when QUIT was last drawn: only then is the entry there
} g_look;
bool g_page = false;          // the page is open
int g_line = 0, g_whose = 0;  // selected line, player whose settings are shown
void note_menu_text(const char* s, void* font, float x, float y, float sx, float sy) {  // every text the game draws
  if (!strcmp(s, "QUIT")) g_look.font = font, g_look.sx = sx, g_look.sy = sy, g_look.quit = {x, y, raw_width(s, 0, font)}, g_look.at = GetTickCount();
  else if (!strcmp(s, "RESTART LEVEL")) g_look.above = {x, y, 0}, g_look.aboveAt = GetTickCount();
  else if (!strcmp(s, "HOST ONLINE")) g_look.online = {x, y, 0}, g_look.onlineAt = GetTickCount();
  else if (!strcmp(s, "HOST LAN")) g_look.lan = {x, y, 0}, g_look.lanAt = GetTickCount();
  else if (!strcmp(s, "PAUSED") || !strcmp(s, "SOLO/CO-OP")) g_look.titleFont = font, g_look.titleSx = sx, g_look.titleSy = sy, g_look.titleX = x, g_look.titleY = y;
}
bool g_entryMenu = false;       // one of the menus with our entry is in front
bool entry_there() {
  const DWORD now = GetTickCount();
  if (!g_entryMenu || !g_look.font || !g_look.titleFont) return false;
  if (g_look.left) return now - g_look.onlineAt < 200 && now - g_look.lanAt < 200 && g_look.lan.y > g_look.online.y;
  return now - g_look.at < 200 && now - g_look.aboveAt < 200 && g_look.quit.y > g_look.above.y;
}
Row entry_above() { return g_look.left ? g_look.online : g_look.quit; }  // the line our entry stands below
float line_step() { return g_look.left ? (g_look.lan.y - g_look.online.y) / 2 : g_look.quit.y - g_look.above.y; }  // HOST LAN was moved down by one line for us
const float kGold[4] = {0.95f, 0.68f, 0.17f, 1}, kGrey[4] = {0.72f, 0.73f, 0.73f, 1}, kDark[4] = {0.45f, 0.46f, 0.46f, 1}, kWhite[4] = {1, 1, 1, 1};
float text_w(const char* s, void* font, float sx) { return raw_width(s, 0, font) * sx; }
bool g_hideTexts = false, g_ours = false;  // the texts of the main menu rest below our pages
void shadowed(const float* c, const char* s, void* font, float x, float y, float sx, float sy) { g_ours = true, on_text(c, s, 0x7fffffff, font, x, y, sx, sy, 0, 3); g_ours = false; }
void bar(float x, float y, float w, float h, bool right) {  // the light bar behind a selected line, fading out to one side
  for (int i = 0; i < 24; i++) {
    const float c[4] = {0.55f, 0.6f, 0.6f, 0.34f * (right ? float(i) : float(23 - i)) / 23};
    ui_rect(x + w * float(i) / 24, y, w / 24, h, c);
    const float top[4] = {0.75f, 0.8f, 0.8f, 0.6f * (right ? float(i) : float(23 - i)) / 23};
    ui_rect(x + w * float(i) / 24, y, w / 24, 1, top);
  }
}
struct EntryBox { float l, t, r, b, right; };
EntryBox entry_box() {  // as wide as the game's own entries, one line below QUIT
  const Row a = entry_above();
  const float right = a.x + float(a.w) * g_look.sx, step = line_step(), base = a.y + step;
  if (g_look.left) return {a.x - step * 0.6f, base - step * 0.78f, a.x + step * 8, base + step * 0.2f, right};
  return {right - step * 9, base - step * 0.78f, right + step * 0.3f, base + step * 0.2f, right};
}
bool over_entry(float x, float y) {
  const EntryBox b = entry_box();
  return entry_there() && x >= b.l && x <= b.r && y >= b.t && y <= b.b;
}
void draw_entry(float px, float py) {
  if (!entry_there() || g_page) return;
  const EntryBox b = entry_box();
  const bool on = over_entry(px, py);
  if (on) bar(b.l, b.t, b.r - b.l, b.b - b.t, !g_look.left);
  shadowed(on ? kGold : kGrey, "SPLIT-SCREEN", g_look.font, g_look.left ? entry_above().x : b.right - text_w("SPLIT-SCREEN", g_look.font, g_look.sx), entry_above().y + line_step(), g_look.sx, g_look.sy);
}

enum { L_SENS, L_INVERT, L_FOV, L_RUMBLE, L_LAYOUT, L_PLACE, L_HUD, L_SWAP, L_COUNT };
const char* line_name(int i) {
  static const char* const names[] = {"Sensitivity", "Look Inversion", "Field of View", "Vibration", "Split-Screen Layout", "Player 1 Position", "HUD Size", "Player 1 Controller"};
  return names[i];
}
const char* line_help(int i) {
  static const char* const help[] = {"How fast the view turns.", "Turns up and down around.", "How much you see to the sides.", "Lets the controller shake.",
                                     "One player above the other, or side by side.", "Which half belongs to player 1.", "Size of points, ammo and texts in each half.", "Swaps the controllers of both players."};
  return help[i];
}
void line_value(int i, int p, char (&v)[40]) {
  switch (i) {
    case L_SENS: snprintf(v, sizeof v, "%d", g_set.sens[p]); break;
    case L_INVERT: snprintf(v, sizeof v, "%s", g_set.invert[p] ? "Enabled" : "Disabled"); break;
    case L_FOV: snprintf(v, sizeof v, "%d", g_set.fov[p]); break;
    case L_RUMBLE: snprintf(v, sizeof v, "%s", g_rumble[p] ? "Enabled" : "Disabled"); break;
    case L_LAYOUT: snprintf(v, sizeof v, "%s", g_set.sideBySide ? "Side by Side" : "Top and Bottom"); break;
    case L_PLACE: snprintf(v, sizeof v, "%s", g_set.sideBySide ? (g_set.swapped ? "Right" : "Left") : g_set.swapped ? "Bottom" : "Top"); break;
    case L_SWAP: {
      const int s = g_pads[0].slot;
      snprintf(v, sizeof v, "%s", s >= 4 ? g_hid[s - 4].name : s >= 0 ? "Xbox Controller" : "None");
      break;
    }
    default: snprintf(v, sizeof v, "%d%%", g_set.hud);
  }
}
void swap_controllers();  // wawss.cpp
void line_change(int i, int p, int by, bool around) {  // around: A goes on past the end
  auto step = [&](int v, int d, int low, int high) {
    v += d * by;
    return v > high ? (around ? low : high) : v < low ? low : v;
  };
  switch (i) {
    case L_SENS: g_set.sens[p] = step(g_set.sens[p], 1, 1, 10); break;
    case L_INVERT: g_set.invert[p] = !g_set.invert[p]; break;
    case L_FOV: g_set.fov[p] = step(g_set.fov[p], 5, 65, 90); break;
    case L_RUMBLE: g_rumble[p] = !g_rumble[p]; break;
    case L_LAYOUT: g_set.sideBySide = !g_set.sideBySide; break;
    case L_PLACE: g_set.swapped = !g_set.swapped; break;
    case L_SWAP: swap_controllers(); break;
    default: g_set.hud = step(g_set.hud, 10, 70, 150);
  }
}
struct PageLook { float k, left, value, first, step; };
PageLook page_look(int h) { const float k = float(h) / 720; return {k, 140 * k, 470 * k, 168 * k, 35.4f * k}; }  // as on the console's OPTIONS page
int page_line_at(float, float y, int h) {
  const PageLook l = page_look(h);
  const float at = (y - l.first + l.step * 0.72f) / l.step;
  return at >= 0 && at < float(int(L_COUNT)) ? int(at) : -1;
}
void draw_page(int w, int h, bool ps) {
  if (!g_page || !g_look.font || !g_look.titleFont) return;
  const PageLook l = page_look(h);
  const float k = l.k, black[4] = {0, 0, 0, 1}, back[4] = {0.035f, 0.042f, 0.042f, 1}, line[4] = {0.3f, 0.32f, 0.32f, 1};
  ui_rect(0, 0, float(w), 80 * k, black);
  ui_rect(0, 80 * k, float(w), 560 * k, back);
  ui_rect(0, 640 * k, float(w), float(h) - 640 * k, black);
  for (int i = 0; i < 24; i++) {  // the stripe of the title
    const float c[4] = {0.2f, 0.22f, 0.22f, 0.8f * float(23 - i) / 23};
    ui_rect(float(w) * float(i) / 24, 80 * k, float(w) / 24, 37 * k, c);
  }
  ui_rect(0, 117 * k, float(w), 1, line);
  ui_rect(0, 640 * k, float(w), 1, line);
  shadowed(kWhite, "SPLIT-SCREEN", g_look.titleFont, l.left, 112 * k, g_look.titleSx, g_look.titleSy);
  char t[80];
  snprintf(t, sizeof t, "%s  PLAYER %d  %s", ps ? "\x01""e" : "\x01""i", g_whose + 1, ps ? "\x01""f" : "\x01""j");
  shadowed(kWhite, t, g_look.font, float(w) - 140 * k - float(on_width(t, 0, g_look.font)) * g_look.sx, 108 * k, g_look.sx, g_look.sy);
  for (int i = 0; i < L_COUNT; i++) {
    const float y = l.first + l.step * float(i) + (i >= L_LAYOUT ? l.step * 0.0f : 0);
    const bool on = i == g_line;
    if (on) {
      bar(l.left - 38 * k, y - l.step * 0.72f, 300 * k, l.step * 0.86f, false);
      shadowed(kWhite, ps ? "\x01""a" : "\x01""A", g_look.font, l.left - 42 * k, y, g_look.sx, g_look.sy);
    }
    char v[40];
    line_value(i, g_whose, v);
    shadowed(on ? kGold : kGrey, line_name(i), g_look.font, l.left, y, g_look.sx, g_look.sy);
    shadowed(on ? kGold : kGrey, v, g_look.font, l.value, y, g_look.sx, g_look.sy);
  }
  shadowed(kGrey, line_help(g_line), g_look.font, l.left, 610 * k, g_look.sx * 0.85f, g_look.sy * 0.85f);
  snprintf(t, sizeof t, "%s Back", ps ? "\x01""b" : "\x01""B");
  shadowed(kWhite, t, g_look.font, l.left, 668 * k, g_look.sx, g_look.sy);
}

void settings_path(char (&path)[MAX_PATH + 20]);
void settings_save() {
  char path[MAX_PATH + 20];
  settings_path(path);
  FILE* f = fopen(path, "w");
  if (!f) return logf("cannot write the settings");
  fputs("# World at War split screen. Delete this file for the standard values.\n", f);
  for (int p = 0; p < 2; p++) fprintf(f, "p%d_sensitivity %d\np%d_invert %d\np%d_fov %d\np%d_rumble %d\n", p + 1, g_set.sens[p], p + 1, g_set.invert[p], p + 1, g_set.fov[p], p + 1, g_rumble[p]);
  fprintf(f, "side_by_side %d\nplayer1_second_half %d\nhud_size %d\nplayer1_controller %d\n", g_set.sideBySide, g_set.swapped, g_set.hud, g_firstSlot);
  fclose(f);
}
void settings_load() {
  char path[MAX_PATH + 20], line[200], key[60];
  settings_path(path);
  FILE* f = fopen(path, "r");
  if (!f) return;
  const auto in = [](int v, int low, int high) { return v < low ? low : v > high ? high : v; };
  while (fgets(line, sizeof line, f)) {
    int v = 0;
    if (sscanf(line, "%59s %d", key, &v) != 2) continue;
    const int p = key[0] == 'p' && key[1] == '2';
    if (key[0] == 'p' && key[2] == '_') {
      if (!strcmp(key + 3, "sensitivity")) g_set.sens[p] = in(v, 1, 10);
      if (!strcmp(key + 3, "invert")) g_set.invert[p] = v != 0;
      if (!strcmp(key + 3, "fov")) g_set.fov[p] = in(v, 65, 90);
      if (!strcmp(key + 3, "rumble")) g_rumble[p] = v != 0;
    }
    if (!strcmp(key, "player1_controller")) g_firstSlot = in(v, -1, kSlots - 1);
    if (!strcmp(key, "side_by_side")) g_set.sideBySide = v != 0;
    if (!strcmp(key, "player1_second_half")) g_set.swapped = v != 0;
    if (!strcmp(key, "hud_size")) g_set.hud = in(v, 70, 150);
  }
  fclose(f);
}
