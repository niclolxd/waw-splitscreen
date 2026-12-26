// Questions of a map: menus that are answered with the number keys only (TMG Castle Defence: "1 Normal, 2 Hard, 3 Survival", then the class, then the weapons). With controllers
// nobody could, and player 2 is asked, too, but sees no menu of their own. So one chooses a number at the foot of the menu. Are both asked the same, both choose there; else they
// take turns, and each sees their own menu.
#pragma once
struct Ask {
  uintptr_t menu = 0;
  int count = 0, key[9] = {}, pick[2] = {}, asked2 = -1;  // asked2: number of the menu the server has opened for player 2
  std::string name, answer[9];
  bool chosen[2] = {}, of2 = false;  // of2: the menu in front is that of player 2, opened by us
  DWORD asked = 0, answered = 0;  // answered: when player 1 did; then it is the turn of player 2
  std::string rest;               // the menu of player 1 that made room for that of player 2
  std::string say, sayMenu;  // the answer of player 2, given in second_player()
} g_ask;
const char* asked_name(int i) {  // the menus of a map by number, as player 1 has them
  if (i < 0 || i > 31) return "";
  const int o = at<int>(0x305cfc4 + uintptr_t(i) * 4);
  return o ? reinterpret_cast<const char*>(0x305d5fc + o) : "";
}
void ask_note(const char* text) {  // from the server to player 2: "t N" opens menu N, "u" closes it
  int n = 0;
  if (sscanf(text, "t %d", &n) == 1) g_ask.asked2 = n, g_ask.asked = GetTickCount();
  else if (text[0] == 'u' && (text[1] == ' ' || !text[1]) && GetTickCount() - g_ask.asked > 25) g_ask.asked2 = -1;  // not the one opened in the same moment
}
bool g_closing = false;
void menu_close() {
  g_closing = true;
  __asm__ volatile("xorl %%eax, %%eax; xorl %%ecx, %%ecx; movl $0x459a40, %%edx; call *%%edx" : : : "eax", "ecx", "edx", "memory", "cc");
  g_closing = false;
}
bool menu_open(const char* name) { return reinterpret_cast<int (*)(int, const char*, int)>(0x5bbb40)(0, name, 1) != 0; }
// The script of a map closes a menu of player 1 (0x459a40). Which one it does not say: one opened in the same moment stays, and that of player 2, too.
extern "C" int on_menu_close() {
  if (g_closing || g_second < 0 || at<int>(0x305842c) != 10 || !menu_up()) return 0;
  if (g_ask.of2) return g_ask.rest.clear(), 1;
  return g_ask.count && front_menu() != g_ask.menu;
}
__attribute__((naked)) void hook_menu_close() { __asm__("pushal; call _on_menu_close; testl %eax, %eax; popal; jnz 1f; cmpl $0x10, 0x20981f8; pushl $0x459a47; ret; 1: ret"); }
bool install_menu_close() {
  static const uint8_t was[] = {0x83, 0x3d, 0xf8, 0x81, 0x09, 0x02, 0x10};
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x459a40);
  if (memcmp(p, was, 7)) return false;
  uint8_t now[7] = {0xe9, 0, 0, 0, 0, 0x90, 0x90};
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_menu_close) - (0x459a40 + 5));
  memcpy(now + 1, &way, 4);
  DWORD old;
  if (!VirtualProtect(p, 7, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(p, now, 7);
  VirtualProtect(p, 7, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), p, 7), true;
}
void ask_look() {  // which menu is in front, and the numbers it takes
  const uintptr_t m = menu_up() && at<int>(0x305842c) == 10 ? front_menu() : 0;
  if (m == g_ask.menu) return;
  g_ask.menu = m, g_ask.count = 0, g_ask.pick[0] = g_ask.pick[1] = 0, g_ask.chosen[0] = g_ask.chosen[1] = false;
  if (!m || !at<const char*>(m)) return;
  for (uintptr_t k = at<uintptr_t>(m + 0xd4); k && g_ask.count < 9; k = at<uintptr_t>(k + 8)) {  // key, what it does, the next one
    const int key = at<int>(k);
    const char* const act = at<const char*>(k + 4);
    const char* a = act && key >= '1' && key <= '9' ? strstr(act, "scriptMenuResponse\"") : nullptr;
    char word[64];
    if (!a || sscanf(a + 19, " \"%63[^\"]\"", word) + sscanf(a + 19, " %63[^ ;\"]", word) < 1) continue;
    int i = g_ask.count++;
    for (; i > 0 && g_ask.key[i - 1] > key; i--) g_ask.key[i] = g_ask.key[i - 1], g_ask.answer[i] = g_ask.answer[i - 1];
    g_ask.key[i] = key, g_ask.answer[i] = word;
  }
  if (g_ask.count < 2) g_ask.count = 0;
  g_ask.name = at<const char*>(m);
  if (g_ask.count) logf("a question for player %d: %s, %d answers; player 2 is asked: %s", g_ask.of2 + 1, g_ask.name.c_str(), g_ask.count, asked_name(g_ask.asked2));
}
bool ask_open() { return g_ask.count > 0; }
// The menu in front is one of those a script opens (the vote of Comosea, a trader): no pause, or the script does not hear the answers.
bool script_menu() {
  const uintptr_t m = front_menu();
  const char* const name = m ? at<const char*>(m) : nullptr;
  if (!name || !*name || !_stricmp(name, "pausedmenu")) return false;
  for (int i = 0; i < 32; i++)
    if (!_stricmp(asked_name(i), name)) return true;
  return false;
}
bool ask_both() { return g_second >= 0 && !g_ask.of2 && g_ask.asked2 >= 0 && !strcmp(asked_name(g_ask.asked2), g_ask.name.c_str()); }
void ask_say();
void ask_back() {  // the menu of player 2 goes, that of player 1 comes back
  menu_close(), g_ask.of2 = false, g_ask.answered = 0;
  if (!g_ask.rest.empty()) menu_open(g_ask.rest.c_str()), g_ask.rest.clear();
}
void ask_frame() {  // the menu of player 2 comes and goes
  ask_say();
  const uintptr_t m = menu_up() ? front_menu() : 0;
  const char* const front = m && at<const char*>(m) ? at<const char*>(m) : "";
  const char* const theirs = asked_name(g_ask.asked2);
  const DWORD now = GetTickCount();
  if (g_ask.of2 && !*theirs && !_stricmp(front, g_ask.name.c_str())) ask_back();
  else if (g_ask.of2 && _stricmp(front, theirs)) g_ask.of2 = false, g_ask.answered = 0, g_ask.rest.clear();  // closed, or player 1 is asked something now
  const bool turn = !*front || (ask_open() && g_ask.answered && now - g_ask.answered > 300 && _stricmp(front, theirs));
  if (g_ask.of2 || !*theirs || !turn || at<int>(0x305842c) != 10 || now - g_ask.asked < 300) return;
  g_ask.rest = front;
  if (!g_ask.rest.empty()) menu_close();
  g_ask.of2 = menu_open(theirs);
  if (!g_ask.of2) return g_ask.rest.clear();
  g_ask.menu = 1, ask_look();
  if (!g_ask.count) logf("menu %s has no numbers: not for player 2", theirs), g_ask.asked2 = -1, ask_back();
}
void key_event(int key, bool down);
bool ask_pads(WORD pressed1, WORD pressed2) {  // true: the menu itself gets nothing
  ask_look();
  if (!ask_open()) return false;
  const bool two = ask_both(), first = !g_ask.of2, second = g_ask.of2 || two;
  const WORD pressed[2] = {pressed1, pressed2};
  for (int p = 0; p < 2; p++) {
    if (!(p ? second : first)) continue;
    if (!g_ask.chosen[p]) {
      if (pressed[p] & (X_LEFT | X_UP)) g_ask.pick[p] = (g_ask.pick[p] + g_ask.count - 1) % g_ask.count;
      if (pressed[p] & (X_RIGHT | X_DOWN)) g_ask.pick[p] = (g_ask.pick[p] + 1) % g_ask.count;
    }
    if (pressed[p] & X_A) g_ask.chosen[p] = true;
    if (pressed[p] & X_B) g_ask.chosen[p] = false;
  }
  if ((first && !g_ask.chosen[0]) || (second && !g_ask.chosen[1])) return true;
  logf("answers: %s, %s", first ? g_ask.answer[g_ask.pick[0]].c_str() : "-", second ? g_ask.answer[g_ask.pick[1]].c_str() : "-");
  if (second) g_ask.say = g_ask.answer[g_ask.pick[1]], g_ask.sayMenu = g_ask.name, g_ask.asked2 = -1;
  if (first) g_ask.answered = (GetTickCount() - 1) | 1, key_event(g_ask.key[g_ask.pick[0]], true), key_event(g_ask.key[g_ask.pick[0]], false);
  if (g_ask.of2) ask_back();
  g_ask.chosen[0] = g_ask.chosen[1] = false;
  g_ask.menu = 1;  // looked at anew: the next question may stand in the same menu
  return true;
}
void script_word(const char* s) { __asm__ volatile("pushl %0; xorl %%eax, %%eax; movl $0x69a7e0, %%ecx; call *%%ecx; addl $4, %%esp" : : "r"(s) : "eax", "ecx", "edx", "memory", "cc"); }
void ask_say() {  // as the server does when a menu of a player is answered (0x4f4a50)
  if (g_ask.say.empty()) return;
  script_word(g_ask.say.c_str()), script_word(g_ask.sayMenu.c_str());
  const int who = at<int>(0x176c6f0 + uintptr_t(g_second) * 0x378), word = at<uint16_t>(0x1f33d92);
  __asm__ volatile("pushl $2; pushl %1; pushl $0; pushl %0; xorl %%eax, %%eax; movl $0x698cc0, %%ecx; call *%%ecx; addl $16, %%esp" : : "r"(who), "r"(word) : "eax", "ecx", "edx", "memory", "cc");
  g_ask.say.clear();
}
void draw_ask(int w, int h, bool ps, bool ps2) {
  if (!ask_open() || g_page || !g_look.font) return;
  const float k = float(h) / 720, mid = float(w) / k / 2, back[4] = {0, 0, 0, 0.6f};
  const bool two = ask_both();
  ui_rect((mid - 230) * k, (two ? 548 : 584) * k, 460 * k, (two ? 88 : 52) * k, back);
  for (int p = g_ask.of2; p < (two || g_ask.of2 ? 2 : 1); p++) {
    const float y = two ? 583 + 36 * float(p) : 618;
    char t[40];
    put(kGrey, p ? "Player 2" : "Player 1", mid - 200, y, k);
    snprintf(t, sizeof t, g_ask.chosen[p] ? "%c" : "<  %c  >", g_ask.key[g_ask.pick[p]]);
    put(g_ask.chosen[p] ? kWhite : kGold, t, g_ask.chosen[p] ? mid - 20 : mid - 45, y, k);
    snprintf(t, sizeof t, g_ask.chosen[p] ? "Ready" : "%s Select", (p ? ps2 : ps) ? "\x01""a" : "\x01""A");
    put(g_ask.chosen[p] ? kWhite : kGrey, t, mid + 100, y, k);
  }
}
