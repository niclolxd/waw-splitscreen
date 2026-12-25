// The settings of the split screen: an entry "SPLIT-SCREEN" below QUIT in the pause menu, and a page that looks like the game's options.
// Letters, sizes and places are taken from the game's own lines while it draws them.
#pragma once
#include "buttons.h"
#include "rumble.h"

struct Settings {
  int sens[2] = {4, 4};       // 1 to 10; 4 is the game's own speed
  bool invert[2] = {};
  int fov[2] = {80, 80};      // 65 to 90; the game itself has 65
  bool sideBySide = false, classic = false, swapped = false;  // swapped: classic: the console's own two pictures, set off against each other; player 1 has the lower or the right half
  bool aim[2] = {true, true};  // aim assist
  int hud = 100;              // percent
  bool console = true;         // light and shadow as on the console
  bool looks = false;          // the pictures' quality has been seen to, once
  bool memory = true;          // one copy of each picture only (textures.h)
  bool campaign = false;       // the lobby's game mode: the campaign or the zombies
  int skill = 1;               // of the campaign: 0 Recruit to 3 Veteran
  bool scoring = false;        // of the campaign: points for each player ("Competitive Co-Op")
} g_set;
struct Row { float x, y; int w; };  // a line the game has drawn: where, how wide
struct MenuLook {
  void *font = nullptr, *titleFont = nullptr;
  float sx = 1, sy = 1, titleX = 0, titleY = 0, titleSx = 1, titleSy = 1;
  Row quit{}, above{}, first{}, second{};
  int kind = 0;               // which menu with an entry of ours is in front: 1 COOPERATIVE, 2 OPTIONS
  DWORD aboveAt = 0, firstAt = 0, secondAt = 0;
  DWORD at = 0;               // when QUIT was last drawn: only then is the entry there
} g_look;
bool g_page = false;          // the page is open
int g_lines[2] = {};         // selected line of each player: both columns are used at the same time
struct MenuText { float x, end, y, sx, sy; void* font; } g_menuTexts[96];  // of the picture being made
int g_menuTextCount = 0;
extern bool g_ours;
void note_menu_text(const char* s, void* font, float x, float y, float sx, float sy) {  // every text the game draws
  if (!g_ours && g_menuTextCount < 96 && *s) g_menuTexts[g_menuTextCount++] = {x, x + float(raw_width(s, 0, font)) * sx, y, sx, sy, font};
  if (!strcmp(s, "QUIT")) g_look.font = font, g_look.sx = sx, g_look.sy = sy, g_look.quit = {x, y, raw_width(s, 0, font)}, g_look.at = GetTickCount();
  else if (!strcmp(s, "RESTART LEVEL")) g_look.above = {x, y, 0}, g_look.aboveAt = GetTickCount();
  else if (!strcmp(s, g_look.kind == 2 ? "GRAPHICS" : "HOST ONLINE")) g_look.first = {x, y, 0}, g_look.firstAt = GetTickCount();
  else if (!strcmp(s, g_look.kind == 2 ? "TEXTURE SETTINGS" : "HOST LAN")) g_look.second = {x, y, 0}, g_look.secondAt = GetTickCount();
  else if (!strcmp(s, "PAUSED") || !strcmp(s, "SOLO/CO-OP")) g_look.titleFont = font, g_look.titleSx = sx, g_look.titleSy = sy, g_look.titleX = x, g_look.titleY = y;
}
bool g_entryMenu = false;       // one of the menus with our entry is in front
bool entry_there() {
  const DWORD now = GetTickCount();
  if (!g_entryMenu || !g_look.font || !g_look.titleFont) return false;
  return now - g_look.firstAt < 200 && now - g_look.secondAt < 200 && g_look.second.y > g_look.first.y;
}
float line_step() { return (g_look.second.y - g_look.first.y) / (g_look.kind == 1 ? 2 : 1); }  // HOST LAN was moved down by one line for us
float entry_base() { return g_look.first.y + line_step() * (g_look.kind == 1 ? 1.f : 7.f); }    // OPTIONS has a free line there
const float kGold[4] = {0.95f, 0.68f, 0.17f, 1}, kGrey[4] = {0.69f, 0.69f, 0.69f, 1}, kDark[4] = {0.45f, 0.46f, 0.46f, 1}, kWhite[4] = {1, 1, 1, 1};
float text_w(const char* s, void* font, float sx) { return raw_width(s, 0, font) * sx; }
bool g_hideTexts = false, g_ours = false;  // the texts of the main menu rest below our pages
void shadowed(const float* c, const char* s, void* font, float x, float y, float sx, float sy) { g_ours = true, on_text(c, s, 0x7fffffff, font, x, y, sx, sy, 0, 3); g_ours = false; }
// The game's own pictures behind a line of a menu: a faint one always, a light one for the selected line. 22 of 480 high, from 19 above the text's line.
struct LineArt { void *back = nullptr, *light = nullptr; bool right = false; } g_art;  // of the menu in front; right: they fade to the left
void line_art(float x, float y, float u, bool on, bool right) {
  static const float faint[4] = {0.1f, 0.1f, 0.1f, 0.5f}, light[4] = {0.9f, 0.95f, 1, 0.5f};
  const float s = g_art.right != right ? 1.f : 0.f;  // the other side: mirrored
  const auto draw = reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, const float*, void*)>(0x6f58e0);
  if (g_art.back) draw(x, y, 218.5f * u, 22 * u, s, 0, 1 - s, 1, faint, g_art.back);
  if (on && g_art.light) draw(x, y, 218.5f * u, 22 * u, s, 0, 1 - s, 1, light, g_art.light);
}
// Our pages stand where the console has its own: measured there, in lines of a picture 720 high. "base" is the line a text stands on.
constexpr float kLeft = 129, kFirst = 146, kUnder = 177, kStep = 36, kStripTop = 60, kStripEnd = 98, kPictureEnd = 629, kSmall = 0.78f;
void put(const float* c, const char* s, float x, float base, float k, float size = 1) { shadowed(c, s, g_look.font, x * k, (base + 6 * size) * k, g_look.sx * size, g_look.sy * size); }
float put_w(const char* s, float size) { return float(on_width(s, 0, g_look.font)) * g_look.sx * size; }  // in the picture
void fade(float x, float y, float w, float h, float r, float g, float b, float a1, float a2) {  // from one opacity to another, to the right
  constexpr int n = 24;
  for (int i = 0; i < n; i++) {
    const float c[4] = {r, g, b, a1 + (a2 - a1) * (float(i) + 0.5f) / n}, l = float(int(x + w * float(i) / n));
    ui_rect(l, y, float(int(x + w * float(i + 1) / n)) - l, h, c);
  }
}
void page_frame(float w, float h, float k, const float* back, const char* under = nullptr) {  // black above and below, the stripe with the title; under: the title of a page below it
  const float black[4] = {0, 0, 0, 1}, line[4] = {0.3f, 0.32f, 0.32f, 1}, low[4] = {0.17f, 0.17f, 0.17f, 1}, a = under ? 0.3f : 1;
  ui_rect(0, 0, w, kStripTop * k, black);
  ui_rect(0, kStripTop * k, w, (kPictureEnd - kStripTop) * k, back);
  ui_rect(0, kPictureEnd * k, w, h - kPictureEnd * k, black);
  if (under) ui_rect(0, kStripTop * k, w, (kStripEnd - kStripTop) * k, black);
  fade(0, kStripTop * k, w * 0.3f, (kStripEnd - kStripTop) * k, 0.13f, 0.15f, 0.15f, 0, a);  // brightest at a third, gone at both sides
  fade(float(int(w * 0.3f)), kStripTop * k, w - float(int(w * 0.3f)), (kStripEnd - kStripTop) * k, 0.13f, 0.15f, 0.15f, a, 0);
  ui_rect(0, kStripEnd * k, w, 1, line);
  static const float dim[4] = {0.25f, 0.25f, 0.25f, 1};
  shadowed(under ? dim : kWhite, "SPLIT-SCREEN", g_look.titleFont, kLeft * k, 101 * k, g_look.titleSx, g_look.titleSy);
  if (under) shadowed(kWhite, under, g_look.titleFont, kLeft * k, 142 * k, g_look.titleSx, g_look.titleSy), ui_rect(0, 665 * k, w, 1, low);
}
void page_foot(const char* text, float k) {  // a small arrow, then what the buttons do
  for (int i = 0; i < 8; i++) ui_rect((116 + float(i)) * k, (648.5f - float(i)) * k, 1.05f * k, (2 * float(i) + 1) * k, kWhite);
  put(kWhite, text, 134, 656, k, kSmall);
}
void line_back(float base, bool on, bool ps, float k, float left = kLeft) {
  line_art((left - 33) * k, (base - 22.5f) * k, 1.5f * k, on, false);
  if (on) put(kWhite, ps ? "\x01""a" : "\x01""A", left - 34, base - 1, k, 0.85f);
}
struct EntryBox { float l, t, r, b, right, u; };
EntryBox entry_box() {  // just as the game's own lines
  const float base = entry_base(), u = line_step() / 24, l = g_look.first.x - 22 * u;  // u: 1 of 480
  return {l, base - 19 * u, l + 218.5f * u, base + 3 * u, l, u};
}
bool over_entry(float x, float y) {
  const EntryBox b = entry_box();
  return entry_there() && x >= b.l && x <= b.r && y >= b.t && y <= b.b;
}
void draw_entry(float px, float py) {
  if (!entry_there() || g_page) return;
  const EntryBox b = entry_box();
  const bool on = over_entry(px, py);
  line_art(b.l, b.t, b.u, on, false);
  shadowed(on ? kGold : kGrey, "SPLIT-SCREEN", g_look.font, g_look.first.x, entry_base(), g_look.sx, g_look.sy);
}

const char* pad_name(int player);  // lobby.h
enum { L_SENS, L_INVERT, L_AIM, L_FOV, L_RUMBLE, L_LAYOUT, L_PLACE, L_HUD, L_PICTURE, L_SWAP, L_COUNT };
const char* line_name(int i) {
  static const char* const names[] = {"Sensitivity", "Look Inversion", "Aim Assist", "Field of View", "Vibration", "Split-Screen Layout", "Player 1 Position", "HUD Size", "Console Picture", "Player 1 Controller"};
  return names[i];
}
const char* line_help(int i) {
  static const char* const help[] = {"How fast the view turns.", "Turns up and down around.", "Helps to stay on a target.", "How much you see to the sides.", "Lets the controller shake.",
                                     "One player above the other, or side by side.", "Which half belongs to player 1.", "Size of points, ammo and texts in each half.", "Contrast and shadows as on the console.", "Swaps the controllers of both players."};
  return help[i];
}
void line_value(int i, int p, char (&v)[40]) {
  switch (i) {
    case L_SENS: snprintf(v, sizeof v, "%d", g_set.sens[p]); break;
    case L_INVERT: snprintf(v, sizeof v, "%s", g_set.invert[p] ? "Enabled" : "Disabled"); break;
    case L_PICTURE: snprintf(v, sizeof v, "%s", g_set.console ? "Enabled" : "Disabled"); break;
    case L_AIM: snprintf(v, sizeof v, "%s", g_set.aim[p] ? "Enabled" : "Disabled"); break;
    case L_FOV: snprintf(v, sizeof v, "%d", g_set.fov[p]); break;
    case L_RUMBLE: snprintf(v, sizeof v, "%s", g_rumble[p] ? "Enabled" : "Disabled"); break;
    case L_LAYOUT: snprintf(v, sizeof v, "%s", g_set.classic ? "Classic" : g_set.sideBySide ? "Side by Side" : "Top and Bottom"); break;
    case L_PLACE: snprintf(v, sizeof v, "%s", g_set.sideBySide || g_set.classic ? (g_set.swapped ? "Right" : "Left") : g_set.swapped ? "Bottom" : "Top"); break;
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
    case L_PICTURE: g_set.console = !g_set.console; break;
    case L_AIM: g_set.aim[p] = !g_set.aim[p]; break;
    case L_FOV: g_set.fov[p] = step(g_set.fov[p], 5, 65, 90); break;
    case L_RUMBLE: g_rumble[p] = !g_rumble[p]; break;
    case L_LAYOUT: {  // Top and Bottom, Side by Side, Classic
      const int now = g_set.classic ? 2 : g_set.sideBySide, next = around ? (now + 1) % 3 : now + by < 0 ? 0 : now + by > 2 ? 2 : now + by;
      g_set.classic = next == 2, g_set.sideBySide = next == 1;
      break;
    }
    case L_PLACE: g_set.swapped = !g_set.swapped; break;
    case L_SWAP: swap_controllers(); break;
    default: g_set.hud = step(g_set.hud, 10, 70, 150);
  }
}
// Player 1 on the left with the lines for both players below their own, player 2 on the right with theirs.
constexpr float kColumn[2] = {kLeft, 742}, kValue[2] = {400, 1010};
int page_lines(int player) { return player ? int(L_LAYOUT) : int(L_COUNT); }
float page_base(int i) { return kUnder + 40 + kStep * float(i) + (i >= L_LAYOUT ? 24 : 0); }
int page_line_at(float x, float y, int h, int* player) {
  const float k = float(h) / 720;
  *player = x / k > kColumn[1] - 40;
  for (int i = 0; i < page_lines(*player); i++)
    if (const float b = page_base(i); y / k > b - 25 && y / k <= b + 11) return i;
  return -1;
}
void draw_page(int w, int h, bool ps) {
  if (!g_page || !g_look.font || !g_look.titleFont) return;
  const float k = float(h) / 720, back[4] = {0.035f, 0.042f, 0.042f, 1}, line[4] = {0.3f, 0.32f, 0.32f, 1};
  page_frame(float(w), float(h), k, back, "SETTINGS");
  ui_rect(690 * k, (kUnder - 20) * k, 1, (kPictureEnd - kUnder) * k, line);
  for (int p = 0; p < 2; p++) {
    const bool there = !p || g_pads[1].slot >= 0;
    put(there ? kWhite : kDark, p ? "PLAYER 2" : "PLAYER 1", kColumn[p], kUnder, k);
    put(kDark, there ? pad_name(p) : "Connect a second controller", kColumn[p] + 130, kUnder, k, kSmall);
    for (int i = 0; i < page_lines(p); i++) {
      const float y = page_base(i);
      const bool on = there && i == g_lines[p];
      line_back(y, on, slot_ps(g_pads[p].slot), k, kColumn[p]);
      char v[40];
      line_value(i, p, v);
      put(on ? kGold : there ? kGrey : kDark, line_name(i), kColumn[p], y, k);
      put(on ? kGold : there ? kGrey : kDark, v, kValue[p], y, k);
    }
    if (there) put(kGrey, line_help(g_lines[p]), kColumn[p], 606, k, kSmall);
  }
  char t[80];
  snprintf(t, sizeof t, "%s Back", ps ? "\x01""b" : "\x01""B");
  page_foot(t, k);
}

void settings_path(char (&path)[MAX_PATH + 20]);
void settings_save() {
  char path[MAX_PATH + 20];
  settings_path(path);
  FILE* f = fopen(path, "w");
  if (!f) return logf("cannot write the settings");
  fputs("# World at War split screen. Delete this file for the standard values.\n", f);
  for (int p = 0; p < 2; p++) fprintf(f, "p%d_sensitivity %d\np%d_invert %d\np%d_aim_assist %d\np%d_fov %d\np%d_rumble %d\n", p + 1, g_set.sens[p], p + 1, g_set.invert[p], p + 1, g_set.aim[p], p + 1, g_set.fov[p], p + 1, g_rumble[p]);
  fprintf(f, "classic_layout %d\nside_by_side %d\nplayer1_second_half %d\nhud_size %d\nplayer1_controller %d\ngraphics_checked %d\nconsole_picture %d\nsave_memory %d\ncampaign %d\ncampaign_difficulty %d\ncampaign_scoring %d\n", g_set.classic, g_set.sideBySide, g_set.swapped, g_set.hud, g_firstSlot, g_set.looks, g_set.console, g_set.memory, g_set.campaign, g_set.skill, g_set.scoring);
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
      if (!strcmp(key + 3, "aim_assist")) g_set.aim[p] = v != 0;
      if (!strcmp(key + 3, "fov")) g_set.fov[p] = in(v, 65, 90);
      if (!strcmp(key + 3, "rumble")) g_rumble[p] = v != 0;
    }
    if (!strcmp(key, "player1_controller")) g_firstSlot = in(v, -1, kSlots - 1);
    if (!strcmp(key, "classic_layout")) g_set.classic = v != 0;
    if (!strcmp(key, "side_by_side")) g_set.sideBySide = v != 0;
    if (!strcmp(key, "player1_second_half")) g_set.swapped = v != 0;
    if (!strcmp(key, "save_memory")) g_set.memory = v != 0;
    if (!strcmp(key, "campaign")) g_set.campaign = v != 0;
    if (!strcmp(key, "campaign_difficulty")) g_set.skill = in(v, 0, 3);
    if (!strcmp(key, "campaign_scoring")) g_set.scoring = v != 0;
    if (!strcmp(key, "console_picture")) g_set.console = v != 0;
    if (!strcmp(key, "graphics_checked")) g_set.looks = v != 0;
    if (!strcmp(key, "hud_size")) g_set.hud = in(v, 70, 150);
  }
  fclose(f);
}
