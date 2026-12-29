// Split screen for the PC version of Call of Duty: World at War (2008), solo / co-op / zombies: CoDWaW.exe 1.7.1263, 32 bit.
// Loaded into the running game by wawss.exe. Addresses are those of the program at its fixed place 0x400000.
#include <algorithm>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

char g_dir[MAX_PATH] = "";
FILE* g_log = nullptr;
CRITICAL_SECTION g_logLock;
void logf(const char* f, ...) {
  if (!g_log) return;
  EnterCriticalSection(&g_logLock);
  SYSTEMTIME t;
  GetLocalTime(&t);
  fprintf(g_log, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
  va_list a;
  va_start(a, f);
  vfprintf(g_log, f, a);
  va_end(a);
  fputc('\n', g_log);
  fflush(g_log);
  LeaveCriticalSection(&g_logLock);
}
template <class T> T& at(uintptr_t a) { return *reinterpret_cast<T*>(a); }

#ifdef WAWSS_TEST
struct ThingLog { uint32_t slot, thread, from[5]; DWORD at; uint8_t half, made; } g_things[4096];
volatile long g_thingCount = 0;
extern "C" bool g_inP2c;
void thing_note(uintptr_t d, bool made, const uint32_t* sp) {
  ThingLog& t = g_things[InterlockedIncrement(&g_thingCount) & 4095];
  t.slot = uint32_t(d - 0x1f978c8) / 0x68, t.thread = GetCurrentThreadId(), t.at = GetTickCount(), t.half = g_inP2c, t.made = made;
  int k = 0;
  for (int i = 0; i < 60 && k < 5; i++)
    if (sp[i] > 0x401000 && sp[i] < 0x7ea000 && *reinterpret_cast<uint8_t*>(sp[i] - 5) == 0xe8) t.from[k++] = sp[i];
}
void things_tell(uintptr_t d) {
  if (d < 0x1f978c8 || d >= 0x1f978c8 + 0xc00 * 0x68) return;
  const uint32_t slot = uint32_t(d - 0x1f978c8) / 0x68;
  for (int i = 0, k = 0; i < 4096 && k < 6; i++)
    if (const ThingLog& t = g_things[(g_thingCount - i) & 4095]; t.slot == slot && t.at) k++, logf("  thing %u %s %lu ms ago, half %d, thread %u, by %x %x %x %x %x", slot, t.made ? "made" : "GONE", GetTickCount() - t.at, t.half, t.thread, t.from[0], t.from[1], t.from[2], t.from[3], t.from[4]);
}
#endif
LONG WINAPI on_crash(EXCEPTION_POINTERS* e) {
  static int n = 0;
  const DWORD code = e->ExceptionRecord->ExceptionCode;
  if ((code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != EXCEPTION_STACK_OVERFLOW) || n++ > 4) return EXCEPTION_CONTINUE_SEARCH;
  const CONTEXT& c = *e->ContextRecord;
  logf("CRASH %08lx at %08lx, data %08lx, thread %lu; eax %lx ebx %lx ecx %lx edx %lx esi %lx edi %lx", code, c.Eip, e->ExceptionRecord->NumberParameters > 1 ? DWORD(e->ExceptionRecord->ExceptionInformation[1]) : 0,
       GetCurrentThreadId(), c.Eax, c.Ebx, c.Ecx, c.Edx, c.Esi, c.Edi);
  HMODULE in = nullptr;
  char file[MAX_PATH] = "?";
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(c.Eip), &in)) GetModuleFileNameA(in, file, sizeof file);
  const char* name = strrchr(file, '\\');
  logf("  in %s + %lx", name ? name + 1 : file, c.Eip - DWORD(uintptr_t(in)));
  auto s = reinterpret_cast<const DWORD*>(c.Esp);
  char line[400] = "";
  for (int i = 0, k = 0; i < 400 && k < 14 && !IsBadReadPtr(s + i, 4); i++)
    if (s[i] > 0x401000 && s[i] < 0x7ea000) k++, snprintf(line + strlen(line), sizeof line - strlen(line), " %lx", s[i]);
  logf("  stack:%s", line);
  {
    extern bool in_second_half();
    logf("  in the half of player %d", in_second_half() ? 2 : 1);
  }
#ifdef WAWSS_TEST
  if ((c.Eip > 0x4a0000 && c.Eip < 0x4b5000) || (c.Eip > 0x71a000 && c.Eip < 0x71b000)) {  // effects: what the numbers around are
    const uintptr_t fx = 0x16d7100, store = at<uintptr_t>(fx + 0x170);
    logf("  effects: first %d, new %d, free %d, readers %d, picture %d, store %x; main thread %d, half %d", at<int>(fx + 0x1b0), at<int>(fx + 0x1b4), at<int>(fx + 0x1b8), at<int>(fx + 0x9cc), at<int>(fx + 0x9d8), unsigned(store), GetCurrentThreadId() == at<DWORD>(0x1ff51c8), g_inP2c);
    for (int i = 0; i < 160 && !IsBadReadPtr(s + i, 4); i++)
      if (s[i] >= store && s[i] < store + 1024 * 0xb4) {
        const uintptr_t e = store + (s[i] - store) / 0xb4 * 0xb4, def = at<uintptr_t>(e);
        const bool good = def > 0x10000 && !IsBadReadPtr(reinterpret_cast<void*>(def), 0x24) && !IsBadStringPtrA(at<const char*>(def), 64);
        logf("  effect %d (stack +%x): made of %x %.60s, state %x, on %x, seen in %x", int((e - store) / 0xb4), i * 4, unsigned(def), good ? at<const char*>(def) : "?", at<uint32_t>(e + 4), at<uint32_t>(e + 0x18), at<uint32_t>(e + 0x1c));
      }
  }
  if (c.Eip == 0x74c3cc && !IsBadReadPtr(s, 0xe0)) {  // a part of a model without its shape: which one in the list, and how full the lists are
    const uintptr_t draw = s[1], ctx = s[7], data = IsBadReadPtr(reinterpret_cast<void*>(ctx + 0x1044), 4) ? 0 : at<uintptr_t>(ctx + 0x1044);
    if (data && !IsBadReadPtr(reinterpret_cast<void*>(draw), 16)) {
      const uintptr_t entry = data + (at<uint32_t>(draw) & 0xffff) * 4;
      logf("  part %x of the list (%x %x), its place %x; the list goes to %x of 40000, the other picture's to %x; pictures %d, now building %d", at<uint32_t>(draw) & 0xffff, at<uint32_t>(draw), at<uint32_t>(draw + 4),
           unsigned(entry - data), at<int>(data + 0x13b158), at<int>((data == 0x3dcb900 ? 0x3dcb900 + 0x144f00 : 0x3dcb900) + 0x13b158), at<int>(data + 0x13b150), at<int>(0x3bf697c));
      char t[300] = "";
      for (int i = -14; i < 28; i++) snprintf(t + strlen(t), sizeof t - strlen(t), "%s%x", i ? " " : " | ", at<uint32_t>(entry + uintptr_t(i) * 4));
      logf("  around it:%s", t);
      logf("  data %x, being built %x, thread of the pictures %d", unsigned(data), at<uint32_t>(0x3dcb498), int(GetCurrentThreadId() == at<DWORD>(0x1ff51c8)));
      const uint32_t list = s[0xcc / 4];
      for (uintptr_t v = 0x4055700; v < 0x4055700 + 2 * 0x1b600; v += 4)
        if (at<uint32_t>(v) <= list && list < at<uint32_t>(v) + at<uint32_t>(v + 4) * 8 && at<uint32_t>(v + 4) < 0x8001 && at<uint32_t>(v) >= 0x3dcb900) {
          const uintptr_t of = (v - 0x4055700) % 0x1b600;
          logf("  drawn from stage at +%x of view %d, set %d: %x orders at %x; its words %x %x %x %x %x; %x orders made in this picture", unsigned(of % 0x6d80), int(of / 0x6d80), int((v - 0x4055700) / 0x1b600), at<uint32_t>(v + 4), at<uint32_t>(v), at<uint32_t>(v - 20),
               at<uint32_t>(v - 16), at<uint32_t>(v - 12), at<uint32_t>(v - 8), at<uint32_t>(v - 4), at<int>(data + 0x13b154));
        }
      for (int set = 0; set < 2; set++)
        for (int view = 0; view < 2; view++) {
          const uintptr_t v = 0x4055700 + uintptr_t(set) * 0x1b600 + uintptr_t(view) * 0x6d80;
          logf("  set %d view %d: 13a4 %x, 13a8 %x, 1390 %x, 55e0.. %x %x %x %x, sun %x %x / %x %x", set, view, at<int>(v + 0x13a4), at<int>(v + 0x13a8), at<int>(v + 0x1390), at<int>(v + 0x55e0), at<int>(v + 0x55e4), at<int>(v + 0x55e8), at<int>(v + 0x55ec), at<int>(v + 0x5ad4),
               at<int>(v + 0x5ad8), at<int>(v + 0x5cd4), at<int>(v + 0x5cd8));
        }
      char path[MAX_PATH];
      snprintf(path, sizeof path, "%swawss_picture.bin", g_dir);
      if (FILE* f = fopen(path, "wb")) {  // the picture drawn, the one being made, the scene, the registers
        fwrite(reinterpret_cast<void*>(data), 1, 0x144f00, f), fwrite(reinterpret_cast<void*>(data == 0x3dcb900 ? 0x3f10800 : 0x3dcb900), 1, 0x144f00, f);
        fwrite(reinterpret_cast<void*>(0x3d60000), 1, 0x60000, f), fwrite(s, 1, 0x400, f), fclose(f);
      }
    }
  }
  uintptr_t seen = 0;
  for (const uintptr_t r : {uintptr_t(c.Eax), uintptr_t(c.Esi), uintptr_t(c.Edi), uintptr_t(c.Ebx), uintptr_t(c.Ecx)}) things_tell(r);
  for (int i = 0; i < 200 && !IsBadReadPtr(s + i, 4); i++)
    if (s[i] >= 0x1f978c8 && s[i] < 0x1f978c8 + 0xc00 * 0x68 && s[i] != seen) things_tell(seen = s[i]);
#endif
  return EXCEPTION_CONTINUE_SEARCH;
}

// ---- commands for the game's console ----
void console(const char* text, int client = 0) {  // 0x594200: text in eax, client in ecx
  const uintptr_t fn = 0x594200;
  __asm__ volatile("call *%2" : "+a"(text), "+c"(client) : "r"(fn) : "edx", "cc", "memory");
}

#include <mmsystem.h>
#include <tlhelp32.h>
#include "pads.h"
#include "buttons.h"
#include "settings.h"
#include "lobby.h"
#include "dogs.h"
#include "scripts.h"
#include "vendetta.h"
#include "limits.h"
#include "textures.h"
#ifdef WAWSS_TEST
XPad g_fake{};
DWORD g_fakeUntil = 0;
bool g_fakeOn = false;
#endif
bool g_menuOf2 = false;
WORD g_heldFromMenu[2] = {};
void not_from_menu(int player, XPad& p) { p.buttons &= ~(g_heldFromMenu[player] &= p.buttons); }
bool menu_up() { return *reinterpret_cast<int*>(0x3058424) & 0x10; }
XPad second_pad();
// Reload and revive are one button. Beside a teammate who is down, with rounds missing in the gun: a tap reloads, holding revives.
bool reload_beside_downed(int player);
int use_button(int player, bool down) {  // 0 nothing, 1 use (or reload, as usual), 2 only reload
  static struct { bool was, wait; DWORD at, pulse; } s[2];
  auto& u = s[player];
  const DWORD now = GetTickCount();
  if (down && !u.was) u.at = now, u.wait = reload_beside_downed(player);
  if (!down && u.was && u.wait && now - u.at < 250) u.pulse = now + 100;
  u.was = down;
  if (u.pulse && int(u.pulse - now) > 0) return 2;
  u.pulse = 0;
  return down && (!u.wait || now - u.at >= 250);
}
void use_filter(XPad& p) {  // player 1: their buttons go to the game, only the reload is a command
  static bool reload = false;
  const int u = menu_up() ? (p.buttons & X_X ? 1 : 0) : use_button(0, p.buttons & X_X);
  if (u != 1) p.buttons &= WORD(~X_X);
  if ((u == 2) != reload) reload = u == 2, console(reload ? "+reload\n" : "-reload\n");
}
DWORD WINAPI hook_xget(DWORD i, XPad* out) {  // the game asks for controller 0 only
  if (!i && g_menuOf2 && menu_up()) {  // player 2 opened the menu: it listens to them, but only while it is there (their START closed it, was seen again, and opened it anew)
    static DWORD n = 0;
    *out = second_pad();
    out->packet = ++n;
    return ERROR_SUCCESS;
  }
#ifdef WAWSS_TEST
  static int asked = 0;
  if (asked++ < 2) logf("the game asks for controller %lu: %lu", i, g_xget(i, out));
  if (g_fakeOn) {
    static DWORD n = 0;
    *out = GetTickCount() < g_fakeUntil ? g_fake : XPad{};
    if (!menu_up()) not_from_menu(0, *out);
    use_filter(*out);
    out->packet = ++n;
    return ERROR_SUCCESS;
  }
#endif
  if (i || !g_pads[0].on) return i ? g_xget(i, out) : DWORD(ERROR_DEVICE_NOT_CONNECTED);
  static DWORD count = 0;
  *out = g_pads[0].now;
  out->packet = ++count;
  if (!menu_up()) not_from_menu(0, *out);
  use_filter(*out);
  return ERROR_SUCCESS;
}

using XInputGetCapabilities_t = DWORD(WINAPI*)(DWORD, DWORD, void*);
XInputGetCapabilities_t g_xcaps = nullptr;
DWORD WINAPI hook_xcaps(DWORD i, DWORD flags, void* out) {  // by this the game decides whether there is a controller (0x5f8e60)
  bool on = !i && g_pads[0].on;
#ifdef WAWSS_TEST
  on |= g_fakeOn;
#endif
  if (!on) return i ? g_xcaps(i, flags, out) : DWORD(ERROR_DEVICE_NOT_CONNECTED);
  memset(out, 0xff, 20);
  *static_cast<BYTE*>(out) = 1, static_cast<BYTE*>(out)[1] = 1;
  return ERROR_SUCCESS;
}

extern int g_views;
extern float g_hudScale;
extern bool g_joinSoon;
void go_to(int player, float x, float y, float z, float yaw);
void give(int player, const char* name);
void quest_line(const char* line);
void go_near(int player);
extern bool g_angles;
extern bool g_strong;
void nuke(); void many_lines(int, bool);
void heaps_tell();
uintptr_t setting(const char* name);
extern bool g_marksLog;
extern float g_film[4];
bool g_healthLog = false;
int g_pointsAt = 0x20bc;
bool g_strong1 = false;  // only player 1
bool g_weakNow = false;
bool g_soundLog = false;
extern bool g_smooth;
extern int g_fakeDead;
extern bool g_compare;
extern int g_fxAll;
extern bool g_scriptError;
uintptr_t front_menu();
uintptr_t setting(const char* name);
extern int g_handsTest, g_handsWho, g_hideNow;
extern XPad g_fake2;
extern DWORD g_fake2Until;
bool join();
#ifdef WAWSS_TEST
// wawss_cmd.txt beside the mod: lines for the console, or with "!" for the mod.
void mailbox() {
  static DWORD last = 0;
  if (GetTickCount() - last < 100) return;
  last = GetTickCount();
  char path[MAX_PATH + 20], line[512];
  snprintf(path, sizeof path, "%swawss_cmd.txt", g_dir);
  FILE* f = fopen(path, "r");
  if (!f) return;
  static char lines[32][512];
  int n = 0;
  while (n < 32 && fgets(line, sizeof line, f)) {
    line[strcspn(line, "\r\n")] = 0;
    if (line[0]) strcpy(lines[n++], line);
  }
  fclose(f);
  DeleteFileA(path);
  for (int i = 0; i < n; i++) {
    logf("command: %s", lines[i]);
    int b = 0, lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0, ms = 0;
    if (lines[i][4] == ' ' && sscanf(lines[i], "!pad %x %d %d %d %d %d %d %d", &b, &lx, &ly, &rx, &ry, &lt, &rt, &ms) == 8) {
      g_fake = {0, WORD(b), BYTE(lt), BYTE(rt), SHORT(lx), SHORT(ly), SHORT(rx), SHORT(ry)};
      g_fakeUntil = GetTickCount() + DWORD(ms), g_fakeOn = true;
    }
    if (!strcmp(lines[i], "!join")) join();
    if (extern int g_kind[2]; sscanf(lines[i], "!kind %d %d", &g_kind[0], &g_kind[1]) == 2) {}
    if (!strcmp(lines[i], "!glyphs"))  // which button pictures read, and how big they come out (file or carried inside the mod)
      for (const char* p = "ABCDabcdefghijklmnouvwxyzsq"; *p; p++)
        for (int ps = 0; ps < 2; ps++)
          if (const Glyph* g = glyph_for(*p, ps)) logf("glyph %c %s %d x %d", *p, ps ? "ps3" : "xbox", g->w, g->h);
    if (!strcmp(lines[i], "!diff")) {  // player 1: as the server has it, as it arrives
      int n = 0;
      for (int o = 0x40; o < 0x20ac && n < 60; o += 4) {
        const uintptr_t s = at<uintptr_t>(0x23d4ae8) + o, c = at<uintptr_t>(0x34732e0) + 0xc + o;
        if (at<int>(s) != at<int>(c)) n++, logf("diff %x: %x (%.3f) -> %x (%.3f)", o, at<int>(s), double(at<float>(s)), at<int>(c), double(at<float>(c)));
      }
    }
    extern int g_slowLine, g_oneView;
    if (sscanf(lines[i], "!line %d", &b) == 1) g_slowLine = b;  // 1: player 2 waits for a line, as before 0.1.2
    if (sscanf(lines[i], "!one %d", &b) == 1) g_oneView = b;    // only the view of player 1
    if (!strncmp(lines[i], "!dead ", 6)) g_fakeDead = atoi(lines[i] + 6);
    if (extern int g_runLog; sscanf(lines[i], "!run %d", &g_runLog) == 1) {}
    if (extern int g_onlyLog; sscanf(lines[i], "!only %d", &g_onlyLog) == 1) {}
    if (extern int g_camLog; sscanf(lines[i], "!cam %d", &g_camLog) == 1) {}
    if (extern bool g_toldOff; !strcmp(lines[i], "!told")) g_toldOff = !g_toldOff;
    if (int n, gap; sscanf(lines[i], "!shots %39s %d %d", g_shots.name, &n, &gap) == 3) g_shots.n = 0, g_shots.gap = gap, g_shots.next = 0, g_shots.left = n;
    if (!strcmp(lines[i], "!smooth")) g_smooth = !g_smooth;
    if (!strcmp(lines[i], "!sounds")) g_soundLog = !g_soundLog;
    if (!strncmp(lines[i], "!sound ", 7)) dogs_sound(lines[i] + 7);
    if (!strcmp(lines[i], "!health")) g_healthLog = true;
    if (!strcmp(lines[i], "!jug")) at<int>(at<uintptr_t>(0x23d4ad8) + 0x1c8) = at<int>(at<uintptr_t>(0x23d4ad8) + 0x1cc) = 160;  // health as with Juggernog
    if (float f[4]; sscanf(lines[i], "!film %f %f %f %f", &f[0], &f[1], &f[2], &f[3]) == 4) memcpy(g_film, f, sizeof f);
    if (!strcmp(lines[i], "!marks")) g_marksLog = true;
    if (char what[64]; sscanf(lines[i], "!on %63s %d", what, &b) == 2)  // a switch the console keeps to itself
      if (const uintptr_t v = setting(what)) at<uint8_t>(v + 0x10) = uint8_t(b);
    if (float f; sscanf(lines[i], "!speed %f", &f) == 1)
      if (const uintptr_t v = setting("timescale")) at<float>(v + 0x10) = f;
    if (sscanf(lines[i], "!hide %d", &b) == 1) g_hideNow = b;
    if (sscanf(lines[i], "!hands %d %d", &b, &lx) == 2) g_handsTest = b, g_handsWho = lx;  // hide and show them every b pictures; who: 1, 2, 3 both
    if (sscanf(lines[i], "!compare %d", &b) == 1) g_compare = b != 0;
    if (sscanf(lines[i], "!allfx %d", &b) == 1) g_fxAll = b;
    if (!strcmp(lines[i], "!scripterror")) g_scriptError = true;
    if (!strcmp(lines[i], "!heaps")) heaps_tell();
    if (char what[64]; sscanf(lines[i], "!see %63s", what) == 1)
      if (const uintptr_t v = setting(what)) logf("%s: %x %.3f", what, at<int>(v + 0x10), double(at<float>(v + 0x10)));
    if (char a[64], c[64]; sscanf(lines[i], "!mod %63[^|]|%63s", a, c) == 2) g_lobby.playing = false, mod_load(a, c);
    if (char a[64], c[64]; sscanf(lines[i], "!mod2 %63[^|]|%63s", a, c) == 2) g_lobby.open = false, g_lobby.playing = g_lobby.joined = true, mod_load(a, c);  // for two
    if (!strcmp(lines[i], "!nuke")) nuke();
    if (!strcmp(lines[i], "!swap")) pads_swap(), logf("controllers changed: slots %d %d", g_pads[0].slot, g_pads[1].slot);
    if (int l, w; sscanf(lines[i], "!layout %d %d", &l, &w) == 2) g_set.sideBySide = l == 1, g_set.classic = l == 2, g_set.swapped = w != 0;  // 0 above each other
    if (extern void hurt_second(int); sscanf(lines[i], "!hurt2 %d", &b) == 1) hurt_second(b);
    if (int n, guard; sscanf(lines[i], "!lines %d %d", &n, &guard) == 2) many_lines(n, guard);
    if (!strcmp(lines[i], "!dogsoon")) g_dogsSoon = true;
    if (!strcmp(lines[i], "!strong")) g_strong = true;
    if (!strcmp(lines[i], "!strong1")) g_strong = g_strong1 = true, g_weakNow = true;
    if (!strcmp(lines[i], "!menus"))  // the menu in front: its names, its numbers, and lists of keys (key, action, next)
      if (const uintptr_t m = front_menu()) {
        logf("menu %s, %d items", at<const char*>(m), at<int>(m + 0xa4));
        for (int o = 0; o < 0x120; o += 4)
          if (uintptr_t k = at<uintptr_t>(m + o); k > 0x10000 && !IsBadReadPtr(reinterpret_cast<void*>(k), 12))
            for (int n = 0; n < 12 && k && !IsBadReadPtr(reinterpret_cast<void*>(k), 12) && at<uint32_t>(k) < 400 && at<uintptr_t>(k + 4) > 0x10000 && !IsBadStringPtrA(at<const char*>(k + 4), 60); n++, k = at<uintptr_t>(k + 8))
              logf("  +%x key %d: %.120s", o, at<int>(k), at<const char*>(k + 4));
      }
    if (int on = 0; sscanf(lines[i], "!hidef %d", &on) == 1)
      if (const uintptr_t v = setting("hiDef")) logf("hiDef was %d, kind %d", at<uint8_t>(v + 0x10), at<uint8_t>(v + 10)), at<uint8_t>(v + 0x10) = uint8_t(on);
    if (extern int g_saidY, g_saidMode; sscanf(lines[i], "!said %d %d", &g_saidY, &g_saidMode) == 2) {}
    if (!strcmp(lines[i], "!weak")) g_strong = false;
    if (!strcmp(lines[i], "!angles")) g_angles = !g_angles;
    if (!strcmp(lines[i], "!rich"))  // the points of both, wherever 500 stands behind the playerState
      for (int k = 0; k < 2; k++)
        for (int o = 0x20ac; o < at<int>(0x23d4aec); o += 4)
          if (int& v = at<int>(at<uintptr_t>(0x23d4ae8) + k * at<int>(0x23d4aec) + o); v == 500) logf("points of player %d at %x", k + 1, o), v = 20000;
    quest_line(lines[i]);
    if (sscanf(lines[i], "!near %d", &b) == 1) go_near(b);
    if (char what[64]; sscanf(lines[i], "!give %d %63s", &b, what) == 2) give(b, what);
    if (float x, y, z, yaw; sscanf(lines[i], "!go %d %f %f %f %f", &b, &x, &y, &z, &yaw) == 5) go_to(b, x, y, z, yaw);
    if (!strcmp(lines[i], "!ps"))
      for (int k = 0; k < 2; k++) {
        char t[2000] = "";
        for (int o = 0x28; o < 0x240; o += 4) {
          const uintptr_t p = at<uintptr_t>(0x23d4ae8) + k * at<int>(0x23d4aec) + o;
          const int v = at<int>(p);
          const float f = at<float>(p);
          if (v) ((f > 1e-3f && f < 1e6f) || (f < -1e-3f && f > -1e6f)) ? snprintf(t + strlen(t), sizeof t - strlen(t), " %x:%.2f", o, double(f)) : snprintf(t + strlen(t), sizeof t - strlen(t), " %x:#%x", o, v);
        }
        logf("ps %d:%s", k + 1, t);
        const auto c = reinterpret_cast<const int*>(0x2547090 + k * 0x58d30 + 0x11108);
        logf("cmd %d: %d %x %x %x %x %x %x %x %x %x %x %x %x %x", k + 1, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8], c[9], c[10], c[11], c[12], c[13]);
      }
    if (!strcmp(lines[i], "!joinsoon")) g_joinSoon = true;
    if (sscanf(lines[i], "!pad2 %x %d %d %d %d %d %d %d", &b, &lx, &ly, &rx, &ry, &lt, &rt, &ms) == 8) {
      g_fake2 = {0, WORD(b), BYTE(lt), BYTE(rt), SHORT(lx), SHORT(ly), SHORT(rx), SHORT(ry)};
      g_fake2Until = GetTickCount() + DWORD(ms);
    }
    if (!strncmp(lines[i], "!hud ", 5)) g_hudScale = float(atof(lines[i] + 5));
    if (!strncmp(lines[i], "!views ", 7)) g_views = atoi(lines[i] + 7);
    if (lines[i][0] != '!') strcat(lines[i], "\n"), console(lines[i]);
  }
}
#endif


// ---- hooks: a call in the program goes to our function instead ----
bool patch_call(uintptr_t site, uintptr_t was, void* now) {
  auto p = reinterpret_cast<uint8_t*>(site);
  if (*p != 0xe8 || site + 5 + *reinterpret_cast<int32_t*>(p + 1) != was) return logf("call at %x: not as expected", unsigned(site)), false;
  DWORD old;
  VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old);
  *reinterpret_cast<int32_t*>(p + 1) = int32_t(uintptr_t(now) - site - 5);
  VirtualProtect(p, 5, old, &old);
  FlushInstructionCache(GetCurrentProcess(), p, 5);
  return true;
}

// ---- two pictures ----
struct Refdef { int x, y, w, h; float tanX, tanY, unknown, eye[3], more, axis[9]; };  // 0x3520338; the eye at +0x1c, its axes at +0x2c
extern int g_second;
uintptr_t player_state(int n);
extern float g_p2Zoom, g_p2Gun[2], g_p2Most[2];
float g_p2Look[2] = {};  // as last sent
extern bool g_p2GunKnown;
uintptr_t client(int n);
extern "C" bool g_inP2c;  // player 2's client game is in place
int g_views = 1;  // how many halves are drawn
extern "C" { extern int g_viewsShown; }
int g_pass = 0;   // which one is being drawn
Refdef g_whole;
// How the screen is shared, as on the console: who pauses gets all of it, quickly, and so does, slowly, the one who is left when the other has
// died; it slides back when the menu closes or the other returns.
bool g_both = false;      // two pictures are being made
float g_share = 0.5f;     // of player 1
float share_of(int player) { return player ? 1 - g_share : g_share; }
struct Box { int x, y, w, h; };
Box box_of(int player, int w, int h) {
  // Player 2 is drawn last and may cover player 1, whose picture has to be made in any case (the world lives from it).
  const float s = fmaxf(share_of(player), player ? 0.02f : 0.1f);
  const bool second = (player == 1) != g_set.swapped;
  Box b{0, 0, w, h};
  if (g_set.classic) {  // as measured on the console, in 1280 x 720: 640 x 458 each, 77 from the top on the left, 181 on the right. Who gets the screen grows from there on
    // all sides at even speed, over the other, who stays in place.
    const float g = fmaxf(0.f, share_of(player) * 2 - 1), l = second ? 0.5f : 0.f, t = (second ? 181 : 77) / 720.f, r = l + 0.5f, u = t + 458 / 720.f;
    b.x = int(float(w) * l * (1 - g) + 0.5f) & ~1, b.y = int(float(h) * t * (1 - g) + 0.5f) & ~1;
    b.w = (int(float(w) * (r + (1 - r) * g) + 0.5f) & ~1) - b.x, b.h = (int(float(h) * (u + (1 - u) * g) + 0.5f) & ~1) - b.y;
    return b;
  }
  if (g_set.sideBySide) b.w = int(float(w) * s + 0.5f) & ~1, b.x = second ? w - b.w : 0;
  else b.h = int(float(h) * s + 0.5f) & ~1, b.y = second ? h - b.h : 0;
  return b;
}
int kind_of(int player);
// The end of the campaign: whoever carries the flag up to the roof of the Reichstag gets the whole screen, the other sees the same anyway. The script asks for it, as it did on the console.
int g_screenOf = -1, g_screenSince = 0;
void share_frame() {
  static float from = 0.5f, to = 0.5f, dead = 0.5f;
  static DWORD at = 0, length = 1;
  static bool wasMenu = false;
  if (g_second < 0 || g_views < 2) return void((g_share = from = to = dead = 0.5f, wasMenu = false, g_screenOf = -1));
  const int k1 = kind_of(0), k2 = kind_of(1);  // 0 playing, 4 watching, 5 the end, 6 down
  const auto alive = [](int k) { return k != 4 && k != 5; };
  if (k1 != 5 && k2 != 5) dead = k1 == 4 && alive(k2) ? 0.f : k2 == 4 && alive(k1) ? 1.f : 0.5f;
  if (g_screenOf >= 0 && ::at<int>(0x351df34) < g_screenSince) g_screenOf = -1;  // begun anew, or back at a checkpoint
  const bool menu = menu_up();
  const float want = menu ? (g_menuOf2 ? 0.f : 1.f) : g_screenOf == 0 ? 1.f : g_screenOf == 1 ? 0.f : dead;
  const DWORD now = GetTickCount();
  if (want != to) from = g_share, to = want, at = now, length = menu || wasMenu ? 150 : 900;
  wasMenu = menu;
  const float t = fminf(1.f, float(now - at) / float(length));
  g_share = from + (to - from) * t;
}
// Measured in the same place on both: the console's picture has 1.17 times the contrast, its shadows are deeper (Nacht der Untoten, window and shelf at the start).
// The game makes contrast * colour + (1 - contrast) / 2 + brightness of a colour. 1.17 times all of it, 0.051 less, is 1.17 times the contrast and 1.17 times the
// brightness + 0.034. Without the second 1.17 maps with a brightness of their own (Der Riese: 0.34) came out too dark.
float g_film[4] = {1.17f, 0.034f, 1, 1};  // times the contrast and the brightness, plus to the brightness, times the colours lost, times the tint of the dark
// Black Cats: both change guns at once and meet in the narrow way through the boat. Each leans to the left, turns the shoulder and is jostled, the more the closer they are.
bool in_the_boat();
void sail();
void squeeze(Refdef& r, int half) {
  static float eye[2][3], lean[2];
  static int when[2], last[2];
  static bool walks[2];
  const int now = at<int>(0x351df34);
  memcpy(eye[half], r.eye, 12), when[half] = now;
  walks[half] = !(at<int>(0x351df50 + 0xcc) & 0x4000);  // at no gun
  const int o = !half;
  float want = 0;
  if (walks[0] && walks[1] && abs(now - when[o]) < 100) {
    const float x = eye[0][0] - eye[1][0], y = eye[0][1] - eye[1][1], z = eye[0][2] - eye[1][2], d = sqrtf(x * x + y * y + z * z) / 110;
    if (d < 1) want = (1 - d * d) * (1 - d * d);
  }
  const float t = float(now - last[half]) / 1000;
  last[half] = now;
  if (t < 0 || t > 0.5f) lean[half] = 0;
  else lean[half] += (want - lean[half]) * (1 - expf(-t * 12));
  const float k = lean[half];
  if (k < 0.01f) return;
#ifdef WAWSS_TEST
  static int said = 0;
  if (said++ % 10 == 0) logf("SQUEEZE %d: %.2f", half + 1, double(k));
#endif
  const float s = float(now % 100000) / 1000, side = 12 * k + 1.2f * k * sinf(s * 31 + float(half)), up = 1.4f * k * sinf(s * 23 + 2 * float(half));
  for (int i = 0; i < 3; i++) r.eye[i] += r.axis[3 + i] * side + r.axis[6 + i] * up;
  const float a = 0.10f * k + 0.025f * k * sinf(s * 27 + float(half)), c = cosf(a), n = sinf(a);
  for (int i = 0; i < 3; i++) {
    const float left = r.axis[3 + i], top = r.axis[6 + i];
    r.axis[3 + i] = left * c - top * n, r.axis[6 + i] = top * c + left * n;
  }
}
extern int g_camLog;
// Through a scope the game draws only the part of the picture that is seen in it (0x42c0 after the camera, whether at 0x42d0). It is noted before the camera gets its half:
// in the lower one nothing was left of it, and the scope of player 2 was black.
int g_scopeMoved[2] = {};
void scope_part(int x, int y) {
  if (!at<uint8_t>(0x3524608)) x = y = 0;
  at<int>(0x35245f8) += x, at<int>(0x35245fc) += y;
  g_scopeMoved[0] = x, g_scopeMoved[1] = y;
}
float g_hipTan[2] = {};  // half the height of each player's view without a gun up, as a tangent
extern "C" void scene_begin() {  // before 0x438b10 hands the finished camera to the renderer
  Refdef& r = at<Refdef>(0x3520338);
  if (g_second >= 0 && g_set.console && at<uint8_t>(0x35203e5)) {
    at<float>(0x35203dc) *= g_film[0], at<float>(0x35203d8) = at<float>(0x35203d8) * g_film[0] + g_film[1], at<float>(0x35203e0) *= g_film[2];
    for (int i = 0; i < 3; i++) at<float>(0x35203cc + i * 4) *= g_film[3];
  }
  if (at<float>(0x351df50 + 0x110) == 0) g_hipTan[g_pass & 1] = r.tanY;
  static int said = 0;
  if (said++ < 4) logf("scene %d: %d %d %d x %d, tan %.3f %.3f, view %d", g_pass, r.x, r.y, r.w, r.h, r.tanX, r.tanY, at<int>(at<uintptr_t>(0x3dcb498) + 0x144dd0));
#ifdef WAWSS_TEST
  if (g_camLog > 0 && (!g_both || !g_inP2c == !g_pass)) {
    if (g_pass) g_camLog--;
    const uintptr_t sp = at<uintptr_t>(0x23d4ae8) ? player_state(g_pass && g_second >= 0 ? g_second : 0) : 0;
    if (const int v = at<int>(0x351df50 + 0x83c); at<int>(0x351df50 + 0xcc) & 0x4000 && v > 0 && v < 0x3ff) {  // the gun in the hands of whose half it is
      const uintptr_t e = 0x35d39f0 + uintptr_t(v) * 0x2d4;
      const int seat = at<int>(0x351df50 + 0x840) - 1;
      if (seat >= 0 && seat < 4)
        logf("ZOOM half %d aim %.3f wide %.3f eye %.1f %.1f %.1f buttons %x lt %d", g_inP2c + 1, at<float>(0x351df50 + 0x110), at<float>(0x3520338 + 0x10), at<float>(0x3520338 + 0x1c) - at<float>(e + 0x24), at<float>(0x3520338 + 0x20) - at<float>(e + 0x28), at<float>(0x3520338 + 0x24) - at<float>(e + 0x2c), g_pads[g_inP2c].now.buttons, g_pads[g_inP2c].now.lt), logf("GUNPOSE half %d seat %d view %.1f %.1f camera %.1f | gun %.1f %.1f old %.1f %.1f, turned to %d %d (plane %.1f), other guns %.1f %.1f %.1f %.1f", g_inP2c + 1, seat + 1, at<float>(0x351df50 + 0x124), at<float>(0x351df50 + 0x128), atan2f(at<float>(0x3520338 + 0x30), at<float>(0x3520338 + 0x2c)) * 57.29578f,
             at<float>(e + 0x250 + seat * 8), at<float>(e + 0x254 + seat * 8), at<float>(e + 0x140 + seat * 8), at<float>(e + 0x144 + seat * 8), at<int16_t>(e + 0x54 + seat * 2) * 360 / 65536, at<int16_t>(e + 0x5c + seat * 2) * 360 / 65536, at<float>(e + 0x34),
             at<float>(e + 0x254), at<float>(e + 0x25c), at<float>(e + 0x264), at<float>(e + 0x26c));
    }
    logf("cam %d eye %.2f %.2f %.2f fwd %.4f %.4f %.4f now %d was %d next %d f %.3f | TILT cg %.3f delta %.3f sv %.3f delta %.3f cmd %d cl %.3f %.3f | roll %.4f up %.4f tan %.4f %.4f at %d %d %d %d | cg %.2f %.2f delta %.2f %.2f | sv %.2f %.2f delta %.2f %.2f cmd %d", g_pass + 1, double(r.eye[0]), double(r.eye[1]), double(r.eye[2]), double(r.axis[0]), double(r.axis[1]), double(r.axis[2]),
         at<int>(0x351df34), at<int>(at<uintptr_t>(0x34732dc) + 8), at<int>(at<uintptr_t>(0x34732e0) + 8), double(at<float>(0x351df2c)), double(at<float>(0x351df50 + 0x12c)), double(at<float>(0x351df50 + 0x84)), sp ? double(at<float>(sp + 0x12c)) : 0, sp ? double(at<float>(sp + 0x84)) : 0, at<int>(0x351df50 + 0xc), double(at<float>(0x351df50 + 0x54)), double(at<float>(0x351df50 + 0x58)), double(r.axis[5]), double(r.axis[8]), double(r.tanX), double(r.tanY), r.x, r.y, r.w, r.h, double(at<float>(0x351df50 + 0x124)), double(at<float>(0x351df50 + 0x128)), double(at<float>(0x351df50 + 0x7c)), double(at<float>(0x351df50 + 0x80)),
         sp ? double(at<float>(sp + 0x124)) : 0, sp ? double(at<float>(sp + 0x128)) : 0, sp ? double(at<float>(sp + 0x7c)) : 0, sp ? double(at<float>(sp + 0x80)) : 0, at<int>(0x30ff300));
  }
#endif
  if (g_both && g_second >= 0 && g_inP2c == bool(g_pass) && in_the_boat()) squeeze(r, g_pass ? 1 : 0);
  g_whole = r;
  if (!g_both) return;
  if (g_pass && g_second >= 0 && !g_inP2c) {  // through the eyes of player 2
    Refdef& r = at<Refdef>(0x3520338);
    const uintptr_t ps = player_state(g_second);
    for (int i = 0; i < 3; i++) r.eye[i] = at<float>(ps + 0x20 + i * 4);
    r.eye[2] += at<float>(ps + 0x134);  // height of the eyes
    const float k = 3.14159265f / 180, p = at<float>(ps + 0x124) * k, y = at<float>(ps + 0x128) * k;
    const float axes[9] = {cosf(p) * cosf(y), cosf(p) * sinf(y), -sinf(p), -sinf(y), cosf(y), 0, sinf(p) * cosf(y), sinf(p) * sinf(y), cosf(p)};
    memcpy(r.axis, axes, sizeof axes);
  }
#ifdef WAWSS_TEST
  if (g_views == 3 && g_pass) {  // another direction, to see that nothing is shared: a quarter turn to the left
    float* a = &at<float>(0x3520338 + 0x2c);
    float forward[3];
    memcpy(forward, a, 12);
    memcpy(a, a + 3, 12);
    for (int i = 0; i < 3; i++) a[3 + i] = -forward[i];
  }
#endif
#ifdef WAWSS_TEST
  static float eye1[3], look1[3];
  if (!g_pass) memcpy(eye1, r.eye, 12), memcpy(look1, r.axis, 12);
  else if (g_second >= 0 && at<uintptr_t>(0x23d4ae8)) {
    const uintptr_t a = player_state(0), c = player_state(g_second);
    const float eyes = fabsf(r.eye[0] - eye1[0]) + fabsf(r.eye[1] - eye1[1]) + fabsf(r.eye[2] - eye1[2]);
    const float players = fabsf(at<float>(a + 0x20) - at<float>(c + 0x20)) + fabsf(at<float>(a + 0x24) - at<float>(c + 0x24));
    const float turn = fabsf(r.axis[0] - look1[0]) + fabsf(r.axis[1] - look1[1]) + fabsf(r.axis[2] - look1[2]);
    static DWORD last = 0;
    if (eyes < 6 && GetTickCount() - last > 500) last = GetTickCount(), logf("SAME EYES: %.1f apart, turn %.2f, players %.0f apart, own %d, kinds %d %d, flags %x %x, seen player %d kind %d, camera of %x", double(eyes), double(turn), double(players), g_inP2c, at<int>(a + 4), at<int>(c + 4), at<int>(a + 0xcc), at<int>(c + 0xcc), at<int>(0x351e048), at<int>(0x351df54), at<int>(0x351df48));
  }
#endif
  const Box b = box_of(g_pass, g_whole.w, g_whole.h);
  r.x = g_whole.x + b.x, r.y = g_whole.y + b.y, r.w = b.w, r.h = b.h;
  scope_part(b.x, b.y);
  if (g_set.classic) {
    r.tanY = g_whole.tanY, r.tanX = r.tanY * float(r.w) / float(r.h);  // on the console the same height of view, less at the sides
  } else if (g_set.sideBySide) {
    // Half the width at the same height shows very little to the sides: both ways a quarter more.
    r.tanY = g_whole.tanY * (1.5f - 0.5f * fmaxf(share_of(g_pass), 0.5f));
    r.tanX = r.tanY * float(r.w) / float(r.h);
  } else {
    r.tanY = g_whole.tanY * float(r.h) / float(g_whole.h);
  }
}
extern "C" void scene_end() {
  at<Refdef>(0x3520338) = g_whole;
  at<int>(0x35245f8) -= g_scopeMoved[0], at<int>(0x35245fc) -= g_scopeMoved[1];
  g_scopeMoved[0] = g_scopeMoved[1] = 0;
}
// How far away small things (benches, lamps) are still drawn goes by the height of the view: 1.0 for the 65 degrees the levels were made with, 1.33 for the whole picture of a wide screen,
// 1.67 side by side, where the height is a quarter more. They came and went before the eyes. Each half is drawn with 1.0 now, less only when the player aims. The game also
// remembers the largest height until it changes a lot, against flicker: each half remembers its own.
extern "C" void on_far(float* lod, int after) {
  static float kept[2][2];
  const int half = g_pass ? 1 : 0;
  if (!g_both) return;
  if (!after) {
    lod[5] = kept[half][0], lod[8] = kept[half][1];
    return;
  }
  kept[half][0] = lod[5], kept[half][1] = lod[8];
  const float whole = g_whole.tanY, now = at<Refdef>(0x3520338).tanY;
  if (whole <= 0 || now <= 0) return;
  const float k = fminf(1.f, 0.76f * whole / now);
  lod[3] *= k, lod[6] *= k;
#ifdef WAWSS_TEST
  static DWORD last[2];
  if (GetTickCount() - last[half] > 60000) last[half] = GetTickCount(), logf("far things, half %d: height %.3f of %.3f, factor %.3f, so %.3f", half + 1, double(now), double(whole), double(k), double(lod[3]));
#endif
}
__attribute__((naked)) void hook_far() {  // 0x6ded6b, instead of 0x6de9d0: view in eax, what it finds out to esi
  __asm__("pushal; pushl $0; pushl %esi; call _on_far; addl $8, %esp; popal; pushl $1f; pushl $0x6de9d0; ret; 1: pushal; pushl $1; pushl %esi; call _on_far; addl $8, %esp; popal; ret");
}
// The world's triangles of a frame are gathered in one buffer. Every view emptied it, and the first was drawn with those of the last.
struct BatchBuffer { int used, capacity; void** ib; void* data; };
extern "C" void on_lock_batches() {  // instead of 0x6dd4ce..0x6dd50f
  BatchBuffer* b = at<BatchBuffer*>(0x42c2030);
  const bool first = at<int>(at<uintptr_t>(0x3dcb498) + 0x144dcc) == 0;
  void* data = nullptr;
  auto lock = reinterpret_cast<long(__stdcall*)(void*, unsigned, unsigned, void**, unsigned long)>((*reinterpret_cast<void***>(b->ib))[11]);
  const long hr = lock(b->ib, 0, unsigned(b->capacity) * 2, &data, first ? 0x2000 : 0x1000);  // discard; no overwrite
  if (hr < 0) logf("batches: lock failed %lx", hr), data = nullptr;
  static int most = 0;
  if (first && b->used > most + 200000) logf("batches: %d of %d used", most = b->used, b->capacity);
  if (first) b->used = 0;
  b->data = data;
  if (!data) b->used = b->capacity;  // full: the game then draws without batches
}
__attribute__((naked)) void hook_lock_batches() { __asm__("pushal; call _on_lock_batches; popal; ret"); }
bool put_lock_batches() {
  auto p = reinterpret_cast<uint8_t*>(0x6dd4ce);
  static const uint8_t want[6] = {0xa1, 0x30, 0x20, 0x2c, 0x04, 0x8b}, end[6] = {0xc7, 0x00, 0, 0, 0, 0};
  if (memcmp(p, want, 6) || memcmp(reinterpret_cast<void*>(0x6dd50a), end, 6)) return logf("batches: not as expected"), false;
  uint8_t code[10] = {0xe8, 0, 0, 0, 0, 0xe9, 0, 0, 0, 0};
  const int32_t to = int32_t(uintptr_t(hook_lock_batches) - 0x6dd4ce - 5), on = 0x6dd510 - 0x6dd4d3 - 5;
  memcpy(code + 1, &to, 4), memcpy(code + 6, &on, 4);
  DWORD old;
  VirtualProtect(p, 10, PAGE_EXECUTE_READWRITE, &old);
  memcpy(p, code, 10);
  VirtualProtect(p, 10, old, &old);
  FlushInstructionCache(GetCurrentProcess(), p, 10);
  return true;
}
// The drawing part prepares and draws only the last view of a frame: here every one, and only the first clears the colours.
extern "C" { int g_drawing = 0; }
bool g_turned = false;  // player 2 is drawn first: the picture of player 1 grows over theirs (classic layout)
extern "C" uintptr_t which_view(uintptr_t view) {  // the flat things of a view, in the same order
  if (!g_turned) return view;
  const uintptr_t first = at<uintptr_t>(at<uintptr_t>(0x3dcb4cc) + 0x144dd4);
  return view == first ? first + 0x6d80 : first;
}
extern "C" void __cdecl on_prepare(uintptr_t) {  // 0x6fc112, 0x6fc4f8, instead of 0x6e8b90
  const uintptr_t frame = at<uintptr_t>(0x3dcb4cc), views = at<uintptr_t>(frame + 0x144dd4);
  const int n = at<int>(frame + 0x144dd0);
  static int said = 0;
  if (n > 1 && said++ < 2) logf("drawing %d views, the last is %d", n, at<int>(frame + 0x144dcc));
  g_turned = n == 2 && g_set.classic && g_share > 0.5f;
  for (g_drawing = 0; g_drawing < n; g_drawing++) reinterpret_cast<void(__cdecl*)(uintptr_t)>(0x6e8b90)(views + uintptr_t(g_turned ? 1 - g_drawing : g_drawing) * 0x6d80);
  g_drawing = 0;
}
// There is one picture of depths (for the blur while aiming) and both views are prepared before either is finished: the second one clears its own half only,
// or the first loses its depths.
struct View { DWORD x, y, w, h; float near_, far_; } g_viewWas;
extern "C" void own_half(void** device) {
  if (!g_drawing) return;
  const auto table = static_cast<void**>(*device);
  const uintptr_t view = at<uintptr_t>(at<uintptr_t>(0x3dcb4cc) + 0x144dd4) + uintptr_t(g_turned ? 1 - g_drawing : g_drawing) * 0x6d80;
  reinterpret_cast<HRESULT(WINAPI*)(void*, View*)>(table[48])(device, &g_viewWas);
  const View half{at<DWORD>(view + 0x154), at<DWORD>(view + 0x158), at<DWORD>(view + 0x15c), at<DWORD>(view + 0x160), 0, 1};
  const HRESULT r = reinterpret_cast<HRESULT(WINAPI*)(void*, const View*)>(table[47])(device, &half);
#ifdef WAWSS_TEST
  static int said = 0;
  if (said++ < 3) logf("depths of view %d cleared: %lu %lu %lu x %lu (%lx)", g_drawing, half.x, half.y, half.w, half.h, r);
#else
  (void)r;
#endif
}
extern "C" void whole_again(void** device) {
  if (g_drawing) reinterpret_cast<HRESULT(WINAPI*)(void*, const View*)>(static_cast<void**>(*device)[47])(device, &g_viewWas);
}
__attribute__((naked)) void hook_clear_depths() {  // 0x6e8439, instead of 0x72bb30: colour in eax, 4 on the stack, the device first
  __asm__("pushal; pushl 36(%esp); call _own_half; addl $4, %esp; popal;"
          "pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl 16(%esp); pushl $1f; pushl $0x72bb30; ret; 1: addl $16, %esp;"
          "pushal; pushl 36(%esp); call _whole_again; addl $4, %esp; popal; ret");
}
__attribute__((naked)) void hook_view_flat() {  // 0x6e8a09, instead of 0x6e81b0: the view in edi, not used by the loop after that
  __asm__("pushl %edi; pushl %edi; call _which_view; addl $4, %esp; movl %eax, %edi; movl $0x6e81b0, %eax; call *%eax; popl %edi; ret");
}
__attribute__((naked)) void hook_clear() {  // calls of 0x72bb30 (device, what: 1 colours, 2 depth, 4 stencil, ..)
  __asm__("pushl %eax; cmpl $0, _g_drawing; je 1f; andl $6, 12(%esp); 1: popl %eax; pushl $0x72bb30; ret");
}
// Before the depths of a view are drawn a sheet over the whole view sets them to "far away", or the sky would count as right before the eyes and be smeared
// while aiming. The sheet is kept for each number of a player, four of them, and both views have number 0; and it is placed
// from the corner of the screen, but drawn from the corner of the view: for the second half it lay outside.
extern "C" int g_sheet;
int g_sheet = 0;
__attribute__((naked)) void hook_sheet() { __asm__("pushl 0x154(%eax); pushl 0x158(%eax); pushl %eax; movl $0, 0x154(%eax); movl $0, 0x158(%eax); movl _g_sheet, %ecx; movl $0x6dc4e0, %edx; call *%edx;"
                                                        "popl %eax; popl 0x158(%eax); popl 0x154(%eax); ret"); }  // 0x6dd33f: view in eax, number in ecx
__attribute__((naked)) void hook_scene() {  // 0x462918, instead of 0x438b10
  __asm__("pushal; call _scene_begin; popal; movl $0x438b10, %eax; call *%eax; pushal; call _scene_end; popal; ret");
}
__attribute__((naked)) int __cdecl call_draw_frame(int time, int client, int a, int b, int c, int running) {  // 0x4621e0 wants the time in eax
  __asm__("movl 4(%esp), %eax; pushl 24(%esp); pushl 24(%esp); pushl 24(%esp); pushl 24(%esp); pushl 24(%esp); movl $0x4621e0, %ecx; call *%ecx; addl $20, %esp; ret");
}
// ---- player 2's own client game ----
// The PC version has one client game. World, effects and animations stay shared; eyes, gun and HUD of player 2 have a copy that lies in
// place while their half is made. It is fed with what the server would send them (docs/NOTES.md).
int g_p2Weapon = 0;  // in hand, as player 2 wants it
struct Region { uintptr_t at; uint32_t size; };
constexpr Region kOwn[] = {
    {0x34732b8, 0x2c},                 // client game: number of the player, snapshots in use
    {0x351df24, 0x3530420 - 0x351df24},  // time, predicted state, body, camera, HUD
    {0x3463c40, 0x2400},               // guns in hand, 0x48 each
    {0x1fe68c8, 0x100},                // objects 0x800..: the gun in hand
    {0x92c0ec, 8},  // behind it lie settings
    {0x8e8690, 0xe3c}, {0x8e9a80, 0x1608},  // aim assist: what it knows of the view, the targets
    {0x30fd700, 0x1c04},               // the last 128 commands and their number: the prediction runs them
    {0x35cd864, 0xf80}, {0x35d0d60, 4},  // colours of the picture (vision sets): normal, night, berserker, last stand, death
    {0x3bf8984, 0x90},  // fog
    {0x90829c, 0x44},  // burning, blur, electrified
    {0x35ce804, 0x18},  // how the thing a player is tied to (a scene) was turned in their last picture
    {0x4decbb4, 4},  // when the black that fades (start of a match, the end) was last drawn: with one note for both, player 2's hardly moved
    {0x4e05840, 0x24},  // how far the eye behind the gun of a vehicle lags, and the view of the last picture: with one note for both, the sight wandered off by the turn between the two players
};
constexpr uint32_t own_size() {
  uint32_t n = 0;
  for (const Region& r : kOwn) n += r.size;
  return n;
}
constexpr uint32_t kSnapSize = 0x55620, kPs = 0x20ac;
alignas(16) uint8_t g_own[own_size()];
alignas(16) uint8_t g_snaps[2][kSnapSize];
int g_snapNow = 0, g_snapCount = 0, g_snapTime = 0;
bool g_ownReady = false;
bool g_inP2c = false;
#define g_inP2 g_inP2c
bool pad_for_hints(bool* playstation) {
  const Pad& p = g_pads[g_inP2 ? 1 : 0];
  *playstation = is_ps(p);
#ifdef WAWSS_TEST
  if (extern int g_kind[2]; g_kind[g_inP2] >= 0) return true;
  if (g_inP2 || g_fakeOn) return true;
#endif
  return p.on;
}
// The game ends a match with 0x59ac50(kind, text, ...) when something is wrong: into our log, for reports.
extern "C" { void* g_errorOn = nullptr; }
bool g_scriptError = false;  // now and then (about one start in ten on one evening) a community map broke off with "unknown function" though all its files were there
extern "C" void on_error(const int* a) {  // a[0] from where, a[1] kind, a[2] text, then what goes into it
  char t[600];
  _vsnprintf(t, sizeof t, reinterpret_cast<const char*>(a[2]), reinterpret_cast<va_list>(const_cast<int*>(a + 3)));
  t[sizeof t - 1] = 0;
  if (!t[0]) return;  // a change of map ends the old one this way, without a text
  logf("GAME ERROR %d from %x, player 2's half %d: %s", a[1], a[0], g_inP2, t);
  if (a[1] == 5 || (a[1] == 1 && !strncmp(t, "Could not find ", 15))) g_scriptError = true;  // the second: "Could not find label 'main' in script ..", the same thing in Abandoned School
}
__attribute__((naked)) void hook_error() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; call _on_error; addl $4, %esp; popal; jmp *_g_errorOn"); }
#ifdef WAWSS_TEST
// What the script part of the game prints (channel 0x17): scripts that run 2.5 seconds without a wait are ended by the game (0x6962b0), and the whole game stands still for that time.
extern "C" { void* g_printOn = nullptr; }
extern "C" void on_print(int channel, const char* text) {
  static int n = 0;
  if (channel == 0x17 && text && n++ < 300) logf("script says: %.300s", text);
  if (channel == 0x17 && text && text[0] == '@') {  // who called: places in the code, the innermost first
    const uintptr_t code = at<uintptr_t>(0x3882bb8);
    uintptr_t frame = at<uintptr_t>(0x3bd470c);
    char t[400] = "";
    for (int i = at<int>(0x3bd4708); i > 0 && strlen(t) < 380 && !IsBadReadPtr(reinterpret_cast<void*>(frame), 24); i--, frame -= 0x18) snprintf(t + strlen(t), sizeof t - strlen(t), " %d", int(at<uintptr_t>(frame) - code));
    logf("called by:%s", t);
  }
}
__attribute__((naked)) void hook_print() { __asm__("pushal; pushl 40(%esp); pushl 40(%esp); call _on_print; addl $8, %esp; popal; jmp *_g_printOn"); }
#endif
bool install_buttons() {
#ifdef WAWSS_TEST
  static const uint8_t print[] = {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8};
  logf("what scripts say: %s", detour(0x59a170, print, sizeof print, reinterpret_cast<void*>(hook_print), &g_printOn) ? "ok" : "FAILED");
#endif
  static const uint8_t error[] = {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8};
  logf("errors of the game: %s", detour(0x59ac50, error, sizeof error, reinterpret_cast<void*>(hook_error), &g_errorOn) ? "ok" : "FAILED");
  static const uint8_t text[] = {0x8b, 0x44, 0x24, 0x04, 0x80, 0x38, 0x00}, width[] = {0x83, 0xec, 0x08, 0x53, 0x55}, key[] = {0x81, 0xec, 0x00, 0x01, 0x00, 0x00};
  return detour(0x6f5f10, text, sizeof text, reinterpret_cast<void*>(hook_text), &g_bridge[0]) && detour(0x6e8da0, width, sizeof width, reinterpret_cast<void*>(hook_width), &g_bridge[1]) &&
         detour(0x5c7530, key, sizeof key, reinterpret_cast<void*>(hook_key), &g_bridge[2]);
}
#include "told.h"
#include "bones.h"
#include "sounds.h"
template <class T> T& in(void* p, uint32_t o) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + o); }
void swap_own() {
  uint8_t* q = g_own;
  for (const Region& r : kOwn) std::swap_ranges(q, q + r.size, reinterpret_cast<uint8_t*>(r.at)), q += r.size;
  // The joints of all figures are kept as seen from the eye of the last picture, whoever's it was. This place says where that eye was: it stays with the joints. With a copy for each player,
  // things that hang on a joint between two pictures (doors of a wrecked truck) were off by the way from one player to the other.
  uint8_t* const eye = reinterpret_cast<uint8_t*>(0x3520388);
  std::swap_ranges(eye, eye + 12, g_own + kOwn[0].size + (0x3520388 - 0x351df24));
}
// The marks of the objectives on the compass (16 of 0x490 bytes) lie among what each player has for themself, and the game fills them once: player 2's compass had none. Called before
// player 2's things are put in place. With them goes the time of the last "new objective" sound (0x352b70c), or it would be heard twice.
void same_objectives() {
  uint8_t* const mine = g_own + kOwn[0].size - 0x351df24;
  memcpy(mine + 0x352b728, reinterpret_cast<void*>(0x352b728), 16 * 0x490);
  memcpy(mine + 0x352b70c, reinterpret_cast<void*>(0x352b70c), 4);
}
void ring(void* to, uintptr_t list, int size, int length, int first, int n) {
  for (int i = 0; i < n; i++) memcpy(static_cast<uint8_t*>(to) + i * size, reinterpret_cast<void*>(list + uintptr_t((first + i) % length) * size), size);
}
void own_forget();
extern bool g_p2New;
#ifdef WAWSS_TEST
extern int g_onlyLog;
#endif
void take_snapshot() {  // the newest picture of the server for player 2
  const uintptr_t cl = client(g_second);
  // A checkpoint sets the clock of the server back. The pictures from before are "newer" then: player 2 got none for as long as they had played, and stayed in the moment they had died in
  // (red, the view on the ground, no gun).
  const int clock = at<int>(0x2547084);
  if (g_snapTime > clock + 200) {
    logf("the clock went back from %d to %d: player 2 begins anew", g_snapTime, clock);
    own_forget();
    g_p2New = true;
  }
  // The next one may be there a moment before the time of the last has come. Taken at once, there was nothing to go between: the view of player 2 jumped ahead for one picture and back.
  if (const int early = g_snapCount >= 2 ? in<int>(g_snaps[g_snapNow], 8) - at<int>(0x351df34) : 0; early > 0 && early <= 50) return;
  uintptr_t f = 0;
  for (int i = 0; i < 16; i++) {
    const uintptr_t k = cl + 0x11624 + i * 0x20dc;
    if (at<int>(k + 0x20d8) > g_snapTime && at<int>(k + 0x20d8) <= clock + 200 && (!f || at<int>(k + 0x20d8) > at<int>(f + 0x20d8))) f = k;
  }
  const int lengths[4] = {at<int>(0x300dc14), at<int>(0x300dc18), at<int>(0x300dc1c), at<int>(0x300dc84)};
  if (!f || lengths[0] <= 0 || lengths[1] <= 0 || lengths[2] <= 0 || lengths[3] <= 0) return;
  g_snapTime = at<int>(f + 0x20d8);
  g_snapNow ^= 1, g_snapCount++;
  uint8_t* s = g_snaps[g_snapNow];
  const auto most = [](int n, int m) { return n < 0 ? 0 : n > m ? m : n; };
  const int c = g_second, n[4] = {most(at<int>(f + 0x20ac), 0x200), most(at<int>(f + 0x20b0), 4), most(at<int>(f + 0x20b4), 32), most(at<int>(f + 0x20c4), 0x1000)};
  in<int>(s, 0) = at<int>(0x300dc10) & 4;
  in<int>(s, 4) = 0;
  in<int>(s, 8) = g_snapTime;
  memcpy(s + 0xc, reinterpret_cast<void*>(f), kPs);
  // Sizes of texts go over the network as tenths above 1 in six bits: 32 arrives as 6.4, and the texts were made to look right that way.
  for (int i = 0; i < 31; i++) {  // texts of the scripts: +0xbd4, 0xac each, size at +0x14
    float& size = in<float>(s, 0xc + 0xbd4 + i * 0xac + 0x14);
    if (in<int>(s, 0xc + 0xbd4 + i * 0xac)) size = 1 + float(int(floorf((size - 1) * 10 + 0.5f)) & 63) / 10;
  }
  for (int i = 0; i < 3; i++) in<int>(s, 0x20b8 + i * 4) = n[i];
  in<int>(s, 0x20c4) = 0;  // orders to play an animation (0x672560), 0x2c each: the shared bodies have them already
  s[0xe0c8] = 0;
  memset(s + 0xe0c9, 0, 0x400);
  ring(s + 0xe4cc, at<uintptr_t>(0x300dc30 + c * 4), 0x118, lengths[0], at<int>(f + 0x20b8), n[0]);
  ring(s + 0x544cc, at<uintptr_t>(0x300dc40 + c * 4), 0x94, lengths[1], at<int>(f + 0x20bc), n[1]);
  ring(s + 0x5471c, at<uintptr_t>(0x300dc50 + c * 4), 0x78, lengths[2], at<int>(f + 0x20c0), n[2]);
#ifdef WAWSS_TEST
  static int said = 0;
  if (static int n = 0; n < 24 && at<uint8_t*>(0x34732e0)) {  // what the scripts write on the screen, for both, at the start
    n++;
    for (int who = 0; who < 2; who++) {
      const uint8_t* q = who ? s : at<uint8_t*>(0x34732e0);
      for (int i = 0; i < 31; i++) {
        const uint32_t* e = reinterpret_cast<const uint32_t*>(q + 0xc + 0xbd4 + i * 0xac);
        if (!e[0]) continue;
        char t[700] = "";
        for (int k = 0; k < 0xac / 4; k++) if (e[k]) snprintf(t + strlen(t), sizeof t - strlen(t), " %x:%x", k * 4, e[k]);
        logf("write %d time %d no %d:%s", who + 1, *reinterpret_cast<const int*>(q + 8), i, t);
      }
    }
  }
  if (g_onlyLog > 0) {  // what is in the list of one and not of the other
    const uint8_t* a = at<uint8_t*>(0x34732e0);
    static DWORD told = 0;
    if (a && GetTickCount() - told > 1000) {
      told = GetTickCount(), g_onlyLog--;
      char t[900] = "";
      const auto miss = [&](const uint8_t* x, const uint8_t* y, const char* who) {
        snprintf(t + strlen(t), sizeof t - strlen(t), " | only %s:", who);
        for (int i = 0; i < *reinterpret_cast<const int*>(x + 0x20b8); i++) {
          const int* e = reinterpret_cast<const int*>(x + 0xe4cc + i * 0x118);
          bool there = false;
          for (int j = 0; j < *reinterpret_cast<const int*>(y + 0x20b8); j++) there |= *reinterpret_cast<const int*>(y + 0xe4cc + j * 0x118) == e[0];
          if (!there && strlen(t) < 800) snprintf(t + strlen(t), sizeof t - strlen(t), " %d/t%d/m%d/f%x", e[0], e[1], e[0xb4 / 4 - 0], e[2]);
        }
      };
      miss(s, a, "2"), miss(a, s, "1");
      logf("lists %d and %d%s", *reinterpret_cast<const int*>(a + 0x20b8), n[0], t);
    }
  }
  if (said++ < 3) logf("snapshot %d of player 2: %d entities, %d players, %d actors, %d small; player %d", g_snapTime, n[0], n[1], n[2], n[3], in<int>(s, 0x104));
#endif
}
// A script can hide a thing from one player (setInvisibleToPlayer): the server leaves it out of that player's pictures. In Abandoned School every player sees a symbol of their own on the
// monitors. The world of both comes from player 1's pictures, so player 2 saw that of player 1. The server's things: 0x176c6f0, 0x378 each, +0x120 one bit for each player who does not
// get it. What only player 2 gets is added to the list (on_got_snapshot), and in each half the things not meant for that player are marked "not drawn" for as long as it is made.
bool hidden_from(int thing, int client) { return client >= 0 && at<uint32_t>(0x176c6f0 + uintptr_t(thing) * 0x378 + 0x120) >> (client & 31) & 1; }
int g_hidden[64], g_hiddenCount = 0;
void hidden_show() {
  while (g_hiddenCount > 0) at<uint32_t>(0x35d39f0 + uintptr_t(g_hidden[--g_hiddenCount]) * 0x2d4 + 0xd8) &= ~0x20u;
}
void hidden_hide(int client) {
  hidden_show();
  for (int i = 4; i < 0x3ff && g_hiddenCount < 64; i++)
    if (uint32_t& flags = at<uint32_t>(0x35d39f0 + uintptr_t(i) * 0x2d4 + 0xd8); hidden_from(i, client) && !(flags & 0x20)) flags |= 0x20, g_hidden[g_hiddenCount++] = i;
}
// In a scene a player is tied to an invisible thing, each to their own, and the server sends it to that player alone. The world comes from player 1's pictures of the server, so
// player 2's was missing: their view was made up instead and tilted to and fro 20 times a second. It is added here. Everything else is in both lists.
extern "C" void on_got_snapshot(uint8_t* s) {  // player 1's, just copied (0x674436)
  if (g_second < 0 || !at<uintptr_t>(0x23d4ae8) || at<int>(client(g_second)) != 4) return;
  uintptr_t f = 0;
  for (int i = 0; i < 16 && !f; i++)
    if (const uintptr_t k = client(g_second) + 0x11624 + i * 0x20dc; at<int>(k + 0x20d8) == in<int>(s, 8)) f = k;
  const int length = at<int>(0x300dc14), first = f ? at<int>(f + 0x20b8) : 0, have = f ? at<int>(f + 0x20ac) : 0;
  const uintptr_t list = at<uintptr_t>(0x300dc30 + g_second * 4);
  if (!f || length <= 0 || first < 0 || !list) return;
  for (int i = 0; i < have && i < 0x400; i++) {
    const uint8_t* e = reinterpret_cast<const uint8_t*>(list + uintptr_t((first + i) % length) * 0x118);
    const int number = *reinterpret_cast<const int*>(e);
    if (number < 4 || number >= 0x3ff || (!(*reinterpret_cast<const int*>(e + 8) & 0x20) && !hidden_from(number, 0))) continue;  // not drawn, or hidden from player 1: only such a one can be for player 2 alone
    int& n = in<int>(s, 0x20b8);
    int place = 0;
    while (place < n && in<int>(s, 0xe4cc + place * 0x118) < number) place++;
    if (n >= 0x400 || (place < n && in<int>(s, 0xe4cc + place * 0x118) == number)) continue;
    memmove(s + 0xe4cc + (place + 1) * 0x118, s + 0xe4cc + place * 0x118, size_t(n - place) * 0x118);
    memcpy(s + 0xe4cc + place * 0x118, e, 0x118);
    n++;
    // and what it is to play: orders of 0x2c bytes, the number of the thing at +0x10
    const int orders = at<int>(0x300dc84), from = at<int>(f + 0x20c8);
    const uintptr_t ring = at<uintptr_t>(0x300dc88 + g_second * 4);
    int& m = in<int>(s, 0x20c4);
    for (int k = 0; orders > 0 && from >= 0 && ring && k < at<int>(f + 0x20c4) && m >= 0 && m < 0x400; k++)
      if (const uintptr_t o = ring + uintptr_t((from + k) % orders) * 0x2c; at<int>(o + 0x10) == number) memcpy(s + 0x20c8 + m++ * 0x2c, reinterpret_cast<const void*>(o), 0x2c);
  }
}
__attribute__((naked)) void hook_got_snapshot() {  // instead of 0x63a490: where to in esi, number on the stack
  __asm__("pushl 4(%esp); movl $0x63a490, %eax; call *%eax; addl $4, %esp; testl %eax, %eax; jz 1f; pushal; pushl %esi; call _on_got_snapshot; addl $4, %esp; popal; 1: ret");
}
// When such a thing is shown or changed the game builds its body anew, with nothing playing, while the order to play counts as carried out: the view fell back to the first place of the
// scene (Semper Fi, before leaving the hut). The orders are given again then; the game goes to the right moment of the animation by itself.
#ifdef WAWSS_TEST
void run_log();
#endif
extern "C" void on_orders(int world, uint8_t* s) {  // before 0x672560 carries out the orders of the older snapshot (0x46248b)
#ifdef WAWSS_TEST
  run_log();
#endif
  static int things[2] = {-1, -1}, trees[2] = {}, objects[2] = {};
  if (g_second < 0 || !at<uintptr_t>(0x46de3b0)) return;
  hidden_hide(g_inP2 ? g_second : 0);
  uint8_t* const both[2] = {s, at<uint8_t*>(0x34732e0)};
  // The same for every figure a scene is played with: the soldier on the roof of the Reichstag is shown a moment after his part has begun, stood there with his arms out and was not seen
  // in the fight with Reznov at all.
  static int16_t bodies[0x400];
  for (uint8_t* one : both)
    for (int i = 0; one && one[0xe0c8] && i < in<int>(one, 0x20c4) && i < 0x400; i++) {
      const int* o = in<int*>(one, 0xd0c8 + i * 4);
      if (!o || o[4] < 4 || o[4] >= 0x3ff || at<int>(0x35d39f0 + uintptr_t(o[4]) * 0x2d4 + 0xd4) != 6) continue;
      const int object = at<int16_t>(0x1fe58c8 + o[4] * 2);
      if (object <= 0 || !bodies[o[4]] || bodies[o[4]] == object || !at<int>(0x1f978c8 + object * 0x68) || !one[0xe0c9 + i]) continue;
      at<int>(0x35c1fa0 + o[0] * 0x2c) = -1, one[0xe0c9 + i] = 0;
#ifdef WAWSS_TEST
      logf("order again: figure %d object %d (was %d) kind %d, half %d", o[4], object, bodies[o[4]], o[1], g_inP2 ? 2 : 1);
#endif
    }
  for (int i = 0; i < 0x400; i++) bodies[i] = at<int16_t>(0x1fe58c8 + i * 2);
  for (int k = 0; k < 2; k++) {
    const uintptr_t body = 0x35d39f0 + uintptr_t(k ? g_second : 0) * 0x2d4;
    const int thing = at<int>(body + 0xd4) == 1 ? at<int>(at<uintptr_t>(0x46de3b0) + 0x87a28 + at<int>(body + 0x17c) * 0x594 + 0x520) : 0x3ff;
    const int object = thing >= 4 && thing < 0x3ff ? at<int16_t>(0x1fe58c8 + thing * 2) : 0, tree = object ? at<int>(0x1f978c8 + object * 0x68) : 0;
    // also when a player has only just been tied to it: the number of the thing may have belonged to another a moment ago, and the order went to that one's body (Black Cats, climbing to
    // another gun: player 1's view stood still at one place of the plane)
    const bool vehicle = tree && at<uint32_t>(0x35d39f0 + uintptr_t(thing) * 0x2d4 + 0xd8) & 0x4000;  // one that somebody sits in goes on as it is
    if (tree && ((things[k] != thing && !vehicle) || (things[k] == thing && trees[k] != tree) || (things[k] == thing && !vehicle && objects[k] != object)))
      for (uint8_t* one : both)
        for (int i = 0; one && i < in<int>(one, 0x20c4) && i < 0x400; i++)
          if (const int* o = in<int*>(one, 0xd0c8 + i * 4); one[0xe0c8] && o && o[4] == thing) {
            at<int>(0x35c1fa0 + o[0] * 0x2c) = -1, one[0xe0c9 + i] = 0;
#ifdef WAWSS_TEST
            logf("order again for player %d: thing %d (was %d) object %d (was %d) kind %d", k + 1, thing, things[k], object, objects[k], o[1]);
#endif
          }
    if (tree || things[k] != thing) things[k] = thing, trees[k] = tree, objects[k] = object;
    // What the one looking is tied to gets its orders a moment ahead, from the next snapshot, before their time has come: that is player 1. Player 2's view hung on a body that began one
    // step of the server late, whenever one animation of a scene followed another (Vendetta, under the beam: a jerk to the side and back). So theirs are carried out here, before the game
    // does all others at their time.
    if (uint8_t* next = both[1]; k == 1 && tree && next && next != s && next[0xe0c8]) {
      static uint8_t done[0x400];
      const auto waits = [thing](uint8_t* q, int i) {
        const int* o = in<int*>(q, 0xd0c8 + i * 4);
        return o && o[4] == thing && !q[0xe0c9 + i];
      };
      const int n = std::clamp(in<int>(next, 0x20c4), 0, 0x400), now = at<int>(0x351df34);
      bool ahead = false, older = false;
      for (int i = 0; s[0xe0c8] && i < in<int>(s, 0x20c4) && i < 0x400; i++) older |= waits(s, i);  // those first
      for (int i = 0; i < n; i++) ahead |= waits(next, i);
      if (ahead && !older) {
        memcpy(done, next + 0xe0c9, size_t(n));
        for (int i = 0; i < n; i++)
          if (!waits(next, i)) next[0xe0c9 + i] = 1;
        at<int>(0x351df34) = 0x7fffffff;
        reinterpret_cast<void (*)(int, uint8_t*)>(0x672560)(world, next);
        at<int>(0x351df34) = now;
        for (int i = 0; i < n; i++)
          if (const int* o = in<int*>(next, 0xd0c8 + i * 4); !o || o[4] != thing) next[0xe0c9 + i] = done[i];
#ifdef WAWSS_TEST
        logf("orders ahead for player 2: thing %d, now %d, next %d", thing, now, in<int>(next, 8));
#endif
      }
    }
  }
}
__attribute__((naked)) void hook_orders() {
  __asm__("pushal; pushl 40(%esp); pushl 40(%esp); call _on_orders; addl $8, %esp; popal; pushl $0x672560; ret");
}
uint8_t g_cmds2[128 * 0x38];  // player 2's
int g_cmd2 = 0;
void looks_forget();
void own_forget() { looks_forget(); g_ownReady = false, g_cmd2 = 0, g_snapCount = g_snapTime = 0, at<uint8_t>(0x4dc2ec4) = 0, at<int>(0x4dc2ed8) = 0; }  // and no second pair of ears
// What the server says to one player about their picture: colours (vision sets: normal, night, berserker, last stand) and fog. It comes as "d NUMBER LENGTH TEXT ..." to that
// player alone, with their number in the text. The game's own functions read it, in player 2's own state (after own_in); without this they stayed as player 1 was: not grey
// when down, no other fog under water.
struct Look { int number; uintptr_t read; bool fresh; char text[256]; };
Look g_looks[] = {{0x588, 0x4635d0, false, ""}, {0x589, 0x4636c0, false, ""}, {0xbb3, 0x4637b0, false, ""}, {0xbb4, 0x4638c0, false, ""}, {0xbb5, 0x4639d0, false, ""}, {9, 0x458ff0, false, ""}};
void look_message(const char* t) {  // behind "d "; numbers in hex, as 0x459690
  while (*t) {
    char* e;
    const long number = strtol(t, &e, 16);
    if (e == t) return;
    const long length = strtol(t = e, &e, 16);
    if (e == t || !*e || length < 0 || length > long(strlen(e + 1))) return;
    for (Look& l : g_looks)
      if (l.number == number && length < long(sizeof l.text) && (strlen(l.text) != size_t(length) || memcmp(l.text, e + 1, size_t(length)))) memcpy(l.text, e + 1, size_t(length)), l.text[length] = 0, l.fresh = true;
    t = e + 1 + length;
  }
}
// What else is for the eyes of one player: hands hidden or shown again, blur, drops of water, shaking, burning, electrified. The game's own reader (0x45ac30) does them in
// player 2's own state; the text is cut into words (0x594ca0) and given back as it does it for player 1 (0x45b8a0).
// Some maps change the colours of the picture through their client script ("9 0 ugx_cabin": it waits for that word and sets the vision set of the same name). There is one client script,
// player 1's: for player 2 the vision set is set here, over two seconds as such scripts do it.
void word_look(const char* t) {  // behind "9 "
  char name[48], path[80];
  if (sscanf(t, "%*d %47s", name) != 1 || strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != strlen(name)) return;
  snprintf(path, sizeof path, "vision/%s.vision", name);
  if (!reinterpret_cast<const char* (*)(const char*)>(0x596600)(path)) return;
  Look& l = g_looks[0];
  snprintf(l.text, sizeof l.text, "\\%d\\%s 2000", g_second, name), l.fresh = true;
}
char g_sights[32][128];
int g_sightCount = 0;
void sight_message(const char* text) {
  if (strlen(text) >= sizeof g_sights[0]) return;
  if (g_sightCount == 32) memmove(g_sights, g_sights + 1, sizeof g_sights - sizeof g_sights[0]), g_sightCount--;  // full (a checkpoint sends dozens at once): the oldest goes, the last word counts
  strcpy(g_sights[g_sightCount++], text);
}
__attribute__((naked)) void cut_words(const char*, int) {  // the words in ecx, their number in esi
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; pushl 24(%esp); pushl 24(%esp); movl $0x1f529c8, %ecx; movl $0x1f41670, %esi; movl $0x594ca0, %eax; call *%eax;"
          "addl $8, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
void read_message(const char* text) {
  cut_words(text, 0x200 - at<int>(0x1f551e8));
  reinterpret_cast<void (*)(int)>(0x45ac30)(0);
  int& depth = at<int>(0x1f41670);
  at<int>(0x1f551e8) -= at<int>(0x1f416b4 + uintptr_t(depth) * 4), at<int>(0x1f551ec) -= at<int>(0x1f551c8 + uintptr_t(depth) * 4), depth--;
}
void looks_forget() { g_sightCount = 0;
  for (Look& l : g_looks) l.fresh = false, l.text[0] = 0;
}
void own_looks() {
  for (int i = 0; i < g_sightCount; i++) {
    read_message(g_sights[i]);
#ifdef WAWSS_TEST
    logf("sight of player 2: %s", g_sights[i]);
#endif
  }
  g_sightCount = 0;
  for (Look& l : g_looks) {
    if (!l.fresh) continue;
    l.fresh = false;
    int& place = at<int>(0x305a63c + uintptr_t(l.number) * 4);  // where the text stands, counted from 0x305d5fc
    const int was = place;
    place = int(reinterpret_cast<uintptr_t>(l.text) - 0x305d5fc);
    reinterpret_cast<void (*)()>(l.read)();
    place = was;
#ifdef WAWSS_TEST
    logf("look %x of player 2: %.80s", unsigned(l.number), l.text);
#endif
  }
}
void own_begin() {  // player 1's as a start, with the state of player 2 and no gun yet
  uint8_t* q = g_own;
  for (const Region& r : kOwn) memcpy(q, reinterpret_cast<void*>(r.at), r.size), q += r.size;
  uint8_t* cg = g_own + kOwn[0].size;  // at 0x351df24
  in<int>(g_own, 0) = g_second;
  memset(cg + (0x352b4f4 - 0x351df24), 0, 8);  // no change of the speed of time that player 1's picture is in the middle of
  memcpy(cg + (0x351df50 - 0x351df24), g_snaps[g_snapNow] + 0xc, kPs);
  memset(g_own + kOwn[0].size + kOwn[1].size, 0, kOwn[2].size + kOwn[3].size + kOwn[4].size);
  q = g_own;
  for (const Region& r : kOwn) {  // a blur player 1 is in the middle of (Heart of the Reich begins so) would stay for good: only player 1 is told of its end
    if (r.at == 0x90829c) memset(q, 0, r.size);
    q += r.size;
  }
  g_ownReady = true;
}
bool own_there() { return g_second >= 0 && at<uintptr_t>(0x23d4ae8) && g_snapCount >= 2 && at<int>(client(g_second)) == 4; }
void own_weapons();
void points_now() {  // both players' points as the server has them; from its pictures they come only while the players see each other
  for (const int n : {0, g_second}) at<int>(0x352b40c + n * 0x34) = at<int>(player_state(n) + 0x20bc);
}
void own_in() {
  if (!g_ownReady) own_begin();
  static uint8_t points[0xd0];  // of all players, brought up to date in player 1's half only (0x673380)
  points_now();
  memcpy(points, reinterpret_cast<void*>(0x352b408), sizeof points);
  same_objectives();
  swap_own();
  memcpy(reinterpret_cast<void*>(0x352b408), points, sizeof points);
  told_in();
  g_inP2 = true;
  own_weapons();
  if (g_p2Weapon && at<int>(0x352b584) != g_p2Weapon) at<int>(0x352b584) = g_p2Weapon, at<int>(0x352b588) = at<int>(0x351df34);  // ammo and name are about this one
  memcpy(reinterpret_cast<void*>(0x30fd700), g_cmds2, sizeof g_cmds2);
  at<int>(0x30ff300) = g_cmd2;
  at<void*>(0x34732dc) = g_snaps[g_snapNow ^ 1];
  at<void*>(0x34732e0) = g_snaps[g_snapNow];
}
__attribute__((naked)) void set_hands(int w, int variant, int client, int hands, int a, int b, int c, int again) {  // 0x464f90: gun in eax, variant in cl, 6 on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl %esp, %ebp; pushl 48(%ebp); pushl 44(%ebp); pushl 40(%ebp); pushl 36(%ebp); pushl 32(%ebp); pushl 28(%ebp);"
          "movl 20(%ebp), %eax; movl 24(%ebp), %ecx; movl $0x464f90, %edx; call *%edx; movl %ebp, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
int hands_of(uintptr_t ps) {  // the model of a player's hands, as at 0x674271
  const int i = at<int>(ps + 0x120);
  if (i <= 0) return 0;
  const auto find = reinterpret_cast<int (*)(const char*, int, int)>(at<uint8_t>(at<uintptr_t>(0x1f552fc) + 0x10) ? 0x618eb0 : 0x618e20);
  return find(reinterpret_cast<const char*>(0x305d5fc + at<int>(0x305bc74 + i * 4)), 0x6d9a30, 0x6d9a30);
}
void own_weapons() {  // every weapon in one of the two bags has to be prepared in player 2's client game, too, before anything happens with it
  const int hands = hands_of(player_state(g_second));
  for (int k = 0; k < 2; k++) {
    const uintptr_t ps = player_state(k ? g_second : 0);
    for (int w = 1; w <= at<int>(0x46de3bc) && w < 128; w++)
      if ((at<uint32_t>(ps + 0x7fc + (w >> 5) * 4) >> (w & 31) & 1) && !at<int>(0x3463c74 + w * 0x48)) reinterpret_cast<void (*)(int, int)>(0x464bf0)(0, w);
  }
  for (int w = 1; hands && w <= at<int>(0x46de3bc) && w < 128; w++)  // the game does this with each snapshot of player 1 only
    if (const uintptr_t e = 0x3463c40 + w * 0x48, def = at<uintptr_t>(0x8f6770 + w * 4); at<int>(e + 0x34) && def && at<int>(def + 0xc) && (!at<int>(e) || at<int>(e + 4) != hands))  // none yet: a weapon that comes without hands of its own (the grenade of Leviathan, thrown by player 2, was a crash)
      set_hands(w, at<uint8_t>(e + 0x14), 0, hands, at<int>(e + 8), at<int>(e + 12), at<int>(e + 16), 1);
}
void own_out() {
  told_out();
  swap_own();
  g_inP2 = false;
}
extern "C" int own_snapshots() {  // instead of 0x674480 in player 2's half
  hidden_show();
  if (!g_inP2) return 0;
  const int was = in<int>(g_snaps[g_snapNow ^ 1], 8), next = in<int>(g_snaps[g_snapNow], 8), now = at<int>(0x351df34);
  float f = next > was ? float(now - was) / float(next - was) : 1.f;
  at<float>(0x351df2c) = f < 0 ? 0 : f > 1 ? 1 : f;
  // Player 1's own body is not in player 1's list, and player 1's half writes something of its own there in every picture (they seemed to
  // spin): both states, the last and the next, come from player 2's pictures of the server, every time.
  const auto find = [](uint8_t* s) -> uint8_t* {
    for (int i = 0, n = in<int>(s, 0x20b8); i < n; i++)
      if (in<int>(s, 0xe4cc + i * 0x118) == 0) return s + 0xe4cc + i * 0x118;
    return nullptr;
  };
  if (uint8_t* e = find(g_snaps[g_snapNow])) {
    const uintptr_t cent = 0x35d39f0;
    uint8_t* before = find(g_snaps[g_snapNow ^ 1]);
    memcpy(reinterpret_cast<void*>(cent + 0x1e8), (before ? before : e) + 8, 0x8c);
    memcpy(reinterpret_cast<void*>(cent + 0xd0), e, 0x118);
  }
  return 1;
}
__attribute__((naked)) void hook_snapshots() {  // 0x4622e1
  __asm__("pushal; call _own_snapshots; testl %eax, %eax; popal; jnz 1f; pushl $0x674480; ret; 1: ret");
}
__attribute__((naked)) void hook_anims() {  // 0x462498, 0x461170: the animations move on once per picture
  __asm__("cmpb $0, _g_inP2c; jne 1f; pushl $0x461170; ret; 1: ret");
}

// ---- the HUD of a half ----
extern "C" int g_splitMission;
// Everything flat is placed by a structure of 18 numbers at 0x957318: [0] [1] pixels per unit (of 640 x 480), [2] [3] the same for what fills
// the picture, [4] [5] the reverse, [10] [11] width and height, [12..15] safe edges left, top, right, bottom, [16] [17] corner of the 4:3 area.
float g_hudScale = 1.3f;  // for half the height alone everything would be half as big
__attribute__((naked)) void place_(float*, float, float, float, float) {  // 0x47a1c0: structure in edi, x y w h on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 20(%esp), %edi; pushl 36(%esp); pushl 36(%esp); pushl 36(%esp); pushl 36(%esp);"
          "movl $0x47a1c0, %eax; call *%eax; addl $16, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
void saved_part(int player) {  // which part of the saved screen the effects of a shock blend into a picture: x, y, w, h from 0 to 1. For the console's halves.
  float* t = &at<float>(0x92c088);
  const int w = at<int>(0x3bed830), h = at<int>(0x3bed834);
  if (player < 0 || w <= 0 || h <= 0) return void((t[0] = t[1] = 0, t[2] = t[3] = 1));
  const Box b = box_of(player, w, h);
  t[0] = float(b.x) / float(w), t[1] = float(b.y) / float(h), t[2] = float(b.w) / float(w), t[3] = float(b.h) / float(h);
}
// Some maps (Abandoned School) paint the frame of their whole HUD as one picture over all of the screen. In a half it was stretched, and the numbers stood beside their boxes. With such
// a map everything stands as on the full screen, and the picture is drawn in three parts that keep their shape: left, middle, right, at the lower edge.
DWORD g_frameSeen = 0;
bool g_framed = false;
void frame_place(float* p, float w, float h) {  // the edges as on the full screen, in the size of this half
  float t[18];
  const float sw = float(at<int>(0x3bed830)), sh = float(at<int>(0x3bed834));
  place_(t, 0, 0, sw, sh);
  p[0] = p[1] = fminf(p[0], w * sh / (480 * sw)), p[4] = 1 / p[0], p[5] = 1 / p[1];
  const float k = p[1] * 480 / sh;
  p[12] = t[12] * k, p[13] = t[13] * k, p[14] = w - (sw - t[14]) * k, p[15] = h - (sh - t[15]) * k;
}
extern "C" int on_frame(const uint32_t* a) {  // a[1..4] x, y, w, h, [5..8] the part of the picture, [9] colour, [10] material; 1: drawn here
  const float* const f = reinterpret_cast<const float*>(a);
  const float* const p = &at<float>(0x957318);
  if (g_viewsShown < 2 || !a[10] || f[3] < p[10] - 2 || f[4] < p[11] - 2) return 0;
  const char* const name = *reinterpret_cast<const char* const*>(a[10]);
  if (!name || strncmp(name, "hud_back", 8)) return 0;
  g_frameSeen = GetTickCount();
  if (!g_framed) return 1;  // the places follow with the next picture
  const float tall = 480 * p[1], wide = tall * float(at<int>(0x3bed830)) / float(at<int>(0x3bed834)), h = fminf(tall, p[11]);
  for (int i = 0; i < 3; i++)
    reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, uint32_t, uint32_t)>(0x6f58e0)((p[10] - wide) / 2 * float(i) + wide / 3 * float(i), p[11] - h, wide / 3, h, float(i) / 3, 1 - h / tall, float(i + 1) / 3, 1, a[9], a[10]);
  return 1;
}
__attribute__((naked)) void hook_frame() {  // 0x44cd1c, instead of 0x6f58e0
  __asm__("pushal; leal 32(%esp), %eax; pushl %eax; call _on_frame; addl $4, %esp; testl %eax, %eax; popal; jz 1f; ret; 1: pushl $0x6f58e0; ret");
}
void hud_place(int player) {  // -1: the whole screen
  saved_part(player);
  float* p = &at<float>(0x957318);
  const int sw = at<int>(0x3bed830), sh = at<int>(0x3bed834);
  if (player < 0) return place_(p, 0, 0, float(sw), float(sh));
  const Box b = box_of(player, sw, sh);
  const float w = float(b.w), h = float(b.h), whole = fmaxf(0.f, share_of(player) * 2 - 1);  // 0 a half, 1 all of it
  place_(p, 0, 0, w, h);
  // texts as large in both ways of splitting; towards the usual size when the picture grows
  const float half = g_set.classic ? 458.f / 720 * float(sh) / 480 : float(sh) / 2 / 480 * g_hudScale, full = float(sh) / 480;
  p[0] = p[1] = (half + (full - half) * whole) * float(g_set.hud) / 100;
  p[4] = 1 / p[0], p[5] = 1 / p[1];
  const float edge = float(sh) * 0.012f;  // the ammo and the D-pad were cut off at the bottom
  p[12] = edge, p[13] = edge, p[14] = w - edge, p[15] = h - edge;
  if (g_set.classic) p[12] = edge + 0.135f * w * (1 - whole) * fminf(1.f, float(150 - g_set.hud) / 50), p[14] = w - p[12], p[15] -= 0.0895f * h * (1 - whole) * fminf(1.f, float(150 - g_set.hud) / 50);  // on the console everything stands further inside
  else if (g_splitMission) p[12] += 0.02f * h * (1 - whole), p[14] = w - p[12], p[15] -= 47 * p[1] * (1 - whole);  // the console's HUD counts on the edge of a TV
  g_framed = g_frameSeen && GetTickCount() - g_frameSeen < 1000;
  if (g_framed) frame_place(p, w, h);
  p[16] = (w - 640 * p[0]) / 2, p[17] = (h - 480 * p[1]) / 2;
}

// Makers of maps place things near the middle of the screen from its right or left edge ("-458 from the right": the hints of Leviathan), which holds for their 16:9 screen only. In a
// picture of another shape such a place is counted from the middle, as it was meant: 427 is half of a 16:9 screen in units of 480 for the height.
extern "C" { void *g_placeX = nullptr, *g_placeAll = nullptr; }
extern "C" void on_place(const float* p, float* x, int how) {
  if (g_viewsShown < 2 || p != &at<float>(0x957318) || (how != 1 && how != 3)) return;
  const float middle = p[10] / 2;
  if (how == 3 && *x < -340) *x = *x > -700 ? (middle - p[14]) / p[0] + 427 + *x : (p[12] - p[14]) / p[0] + 854 + *x;  // a text in the middle begins far to its left
  if (how == 1 && *x > 340) *x = *x < 600 ? (middle - p[12]) / p[0] - 427 + *x : (p[14] - p[12]) / p[0] - 854 + *x;
}
__attribute__((naked)) void hook_place_x() {  // 0x47a300: structure in eax, kind in ecx, x on the stack
  __asm__("pushal; leal 36(%esp), %edx; pushl %ecx; pushl %edx; pushl %eax; call _on_place; addl $12, %esp; popal; jmp *_g_placeX");
}
__attribute__((naked)) void hook_place_all() {  // 0x47a450: width at ecx, x at edx; structure and kinds on the stack
  __asm__("pushal; pushl 40(%esp); pushl %edx; pushl 44(%esp); call _on_place; addl $12, %esp; popal; jmp *_g_placeAll");
}
extern "C" { void* g_placeHud = nullptr; }
extern "C" void on_place_hud(const float* p, int kinds, int align, float* x) {  // a wide screen has 107 units left of the 4:3 area, a half hardly any: texts from there lost their beginning (UGX Cabin)
  if (g_viewsShown < 2 || p != &at<float>(0x957318) || (kinds >> 3 & 7) || (align >> 2 & 3) || *x >= 0 || *x <= -107) return;
  const float most = p[16] / p[0] - 4;
  *x = most > 0 ? *x * most / 107 : -most;
}
__attribute__((naked)) void hook_place_hud() {  // 0x44c070: structure in eax, kinds in edx; how it is aligned, x, y, w, h on the stack
  __asm__("pushal; leal 40(%esp), %ecx; pushl %ecx; pushl 40(%esp); pushl %edx; pushl %eax; call _on_place_hud; addl $16, %esp; popal; jmp *_g_placeHud");
}
bool install_place() {
  static const uint8_t hud[] = {0x8b, 0xca, 0xc1, 0xf9, 0x03};
  if (!detour(0x44c070, hud, sizeof hud, reinterpret_cast<void*>(hook_place_hud), &g_placeHud)) return false;
  static const uint8_t x[] = {0xff, 0x24, 0x8d, 0x84, 0xa3, 0x47, 0x00}, all[] = {0x8b, 0x44, 0x24, 0x04, 0xf3, 0x0f, 0x10, 0x05, 0x78, 0xb6, 0x82, 0x00};
  return detour(0x47a300, x, sizeof x, reinterpret_cast<void*>(hook_place_x), &g_placeX) && detour(0x47a450, all, sizeof all, reinterpret_cast<void*>(hook_place_all), &g_placeAll);
}

// ---- the saved picture behind the effects of a shock ----
// Stunned (a landing in Leviathan, an explosion) a player sees the pictures before run into the new one. There is one saved picture and one note of its age (0x3bf39d8, the
// first of a row that is otherwise unused): player 1 saved the whole screen before player 2 was drawn, and player 2 saw nothing of it. Now each saves their own part.
#include <d3d9.h>
const RECT* g_savePart = nullptr;
RECT g_savePartIs{};
extern "C" void __cdecl save_part(IDirect3DDevice9* device, int target, IDirect3DSurface9* to) {  // inside 0x6f78e0
  IDirect3DSurface9* const from = at<IDirect3DSurface9*>(0x46583cc + uintptr_t(target) * 20);
  D3DSURFACE_DESC a{}, b{};
  if (g_savePart && SUCCEEDED(from->GetDesc(&a)) && SUCCEEDED(to->GetDesc(&b)) && a.Width == b.Width && a.Height == b.Height && g_savePart->right <= LONG(a.Width) && g_savePart->bottom <= LONG(a.Height) &&
      SUCCEEDED(device->StretchRect(from, g_savePart, to, g_savePart, D3DTEXF_LINEAR)))
    return;
  device->StretchRect(from, nullptr, to, nullptr, D3DTEXF_LINEAR);
}
__attribute__((naked)) void hook_save_part() { __asm__("pushl %edi; pushl %ecx; pushl %eax; call _save_part; addl $12, %esp; ret"); }  // device in eax, number of the target in ecx, surface in edi
void __cdecl on_save(int* command) {  // instead of 0x6f8c90: the order to save, +4 whose
  g_savePart = nullptr;
  if (g_viewsShown > 1) {
    const Box b = box_of(at<int>(uintptr_t(*command) + 4) == 1, at<int>(0x3bed830), at<int>(0x3bed834));
    g_savePartIs = {b.x, b.y, b.x + b.w, b.y + b.h};
    if (b.w > 0 && b.h > 0) g_savePart = &g_savePartIs;
  }
  reinterpret_cast<void(__cdecl*)(int*)>(0x6f8c90)(command);
  g_savePart = nullptr;
}
extern "C" void whose_save() {
  if (const uintptr_t c = g_inP2c ? at<uintptr_t>(at<uintptr_t>(0x3dcb4c4) + 0xc) : 0) at<int>(c + 4) = 1;
}
__attribute__((naked)) void hook_save() { __asm__("movl $0x6f6b50, %eax; call *%eax; pushal; call _whose_save; popal; ret"); }  // 0x45c412, 0x45c569, 0x4618da
__attribute__((naked)) void hook_blend() { __asm__("cmpb $0, _g_inP2c; je 1f; movl $1, 16(%esp); 1: pushl $0x6f6b90; ret"); }    // 0x45c408: the last argument, whose
bool install_save() {
  static const uint8_t was[21] = {0x6a, 0x02, 0x6a, 0x00, 0x57, 0x8d, 0x0c, 0x89, 0x8b, 0x0c, 0x8d, 0xcc, 0x83, 0x65, 0x04, 0x6a, 0x00, 0x51, 0x50, 0xff, 0xd2};
  uint8_t now[21];
  memset(now, 0x90, sizeof now);
  now[0] = 0xe8;
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_save_part) - (0x6f793f + 5));
  memcpy(now + 1, &way, 4);
  if (memcmp(reinterpret_cast<void*>(0x6f793f), was, sizeof was) || at<uintptr_t>(0x82a860) != 0x6f8c90) return false;
  DWORD old;
  if (!VirtualProtect(reinterpret_cast<void*>(0x82a860), 4, PAGE_READWRITE, &old)) return false;
  at<void*>(0x82a860) = reinterpret_cast<void*>(on_save);
  VirtualProtect(reinterpret_cast<void*>(0x82a860), 4, old, &old);
  if (!VirtualProtect(reinterpret_cast<void*>(0x6f793f), sizeof now, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(reinterpret_cast<void*>(0x6f793f), now, sizeof now);
  VirtualProtect(reinterpret_cast<void*>(0x6f793f), sizeof now, old, &old);
  FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(0x6f793f), sizeof now);
  return patch_call(0x45c412, 0x6f6b50, reinterpret_cast<void*>(hook_save)) && patch_call(0x45c569, 0x6f6b50, reinterpret_cast<void*>(hook_save)) &&
         patch_call(0x4618da, 0x6f6b50, reinterpret_cast<void*>(hook_save)) && patch_call(0x45c408, 0x6f6b90, reinterpret_cast<void*>(hook_blend));
}

// The scope is drawn in units of the HUD, made larger for the halves: its circle was cut off above and below. It fits the height exactly.
float g_placeWas[6];
extern "C" { void* g_scopeBack = nullptr; void scope_on(); void scope_off(); }
void scope_on() {
  float* p = &at<float>(0x957318);
  memcpy(g_placeWas, p, sizeof g_placeWas);
  if (g_views < 2) return;
  const float s = fminf(p[11] / 480, p[10] / 640);
  p[0] = p[1] = s, p[4] = p[5] = 1 / s;
}
void scope_off() { memcpy(&at<float>(0x957318), g_placeWas, sizeof g_placeWas); }
__attribute__((naked)) void hook_scope() {  // 0x43d7b5, 0x43e154: around 0x43d3e0, whose arguments stay where they are
  __asm__("popl _g_scopeBack; pushal; call _scope_on; popal; movl $0x43d3e0, %edx; call *%edx; pushal; call _scope_off; popal; jmp *_g_scopeBack");
}
// What the client game notes for the next command (gun, turning speed, where the gun points) is player 1's: 0x307d668..0x307d6ec.
uint8_t g_notes[0x88];
float g_p2Zoom = 1, g_p2Gun[2] = {}, g_p2Most[2] = {};
bool g_p2GunKnown = false;
#ifdef WAWSS_TEST
bool g_angles = false;  // "!angles": how player 2 sees player 1 turn
void log_angles() {
  static DWORD last = 0;
  if (!g_angles || GetTickCount() - last < 150) return;
  last = GetTickCount();
  const uintptr_t e = 0x35d39f0, i = 0x35b7e48;
  char t[600] = "";
  for (int o = 0x380; o < 0x420; o += 4) snprintf(t + strlen(t), sizeof t - strlen(t), " %.0f", double(at<float>(i + o)));
  logf("ANGLES server %.0f, new %d %.0f, old %d %.0f, entity %.0f, between %.2f, info 380:%s", double(at<float>(player_state(0) + 0x128)), at<int>(e + 0x100), double(at<float>(e + 0x110)), at<int>(e + 0x210),
       double(at<float>(e + 0x220)), double(at<float>(e + 0x34)), double(at<float>(0x351df2c)), t);
}
#endif
void notes_keep() { memcpy(g_notes, reinterpret_cast<void*>(0x307d668), sizeof g_notes); }
float p2_yaw();
#ifdef WAWSS_TEST
extern int g_camLog;
int g_onlyLog = 0;
int g_runLog = 0;  // "!run N": animation of both bodies, N pictures
void run_leaves(int i, char* t, size_t size, int depth) {
  for (int k = 0; i && k < 64 && depth < 12; k++) {
    const uintptr_t e = 0x22c3408 + uintptr_t(i) * 0x38;
    if (at<float>(e + 0x24) > 0.02f) {
      if (at<uint16_t>(e + 0xa)) {
        const char* name = at<const char*>(at<uintptr_t>(e + 0xc));
        snprintf(t + strlen(t), size - strlen(t), " %s time %.3f rate %.2f weight %.2f;", name, double(at<float>(e + 0x10)), double(at<float>(e + 0x28)), double(at<float>(e + 0x24)));
      } else run_leaves(at<uint16_t>(e + 4), t, size, depth + 1);
    }
    i = at<uint16_t>(e + 2);
  }
}
void run_log() {
  if (g_runLog <= 0 || g_second < 0) return;
  g_runLog--;
  char t[900] = "";
  for (int p = 0; p < 2; p++) {
    const int n = p ? g_second : 0, object = at<int16_t>(0x1fe58c8 + n * 2);
    const uintptr_t tree = object ? at<uintptr_t>(0x1f978c8 + object * 0x68) : 0;
    snprintf(t + strlen(t), sizeof t - strlen(t), " | body %d at %.0f %.0f:", p + 1, double(at<float>(0x35d39f0 + n * 0x2d4 + 0x24)), double(at<float>(0x35d39f0 + n * 0x2d4 + 0x28)));
    if (tree) run_leaves(at<uint16_t>(tree + 4), t, sizeof t, 0);
  }
  logf("run now %d%s", at<int>(0x351df34), t);
}
float g_tieWas[4];
extern "C" void tie_before() { memcpy(g_tieWas, reinterpret_cast<void*>(0x351df50 + 0x124), 12), g_tieWas[3] = at<float>(0x351df50 + 0x20); }
extern "C" void tie_after() {
  if (g_camLog <= 0) return;
  const int me = at<int>(0x34732b8);
  const uintptr_t cent = 0x35d39f0 + me * 0x2d4, ci = at<uintptr_t>(0x46de3b0) + 0x87a28 + at<int>(cent + 0x17c) * 0x594;
  const int parent = at<int>(cent + 0xd4) == 1 ? at<int>(ci + 0x520) : -1;
  if (parent > 0) {  // the object of a scene and the orders for it, whenever something changes
    static char was[2][400];
    const uint8_t* s = at<uint8_t*>(0x34732e0);
    const uint32_t* c = reinterpret_cast<const uint32_t*>(0x35d39f0 + parent * 0x2d4);
    const int object = reinterpret_cast<const int16_t*>(0x1fe58c8)[parent];
    char t[400];
    int j = snprintf(t, sizeof t, "scene %d: thing %d object %d tree %x flags %x linked %x", g_inP2c + 1, parent, object, object ? at<int>(0x1f978c8 + object * 0x68) : 0, c[0xd8 / 4], c[0x298 / 4] ? reinterpret_cast<const uint32_t*>(c[0x298 / 4])[12] : 0);
    for (int i = 0; s && i < *reinterpret_cast<const int*>(s + 0x20c4) && j < 330; i++)
      if (const int* o = reinterpret_cast<const int*>(s + 0x20c8 + i * 0x2c); o[4] == parent) j += snprintf(t + j, sizeof t - size_t(j), " | order slot %d kind %d time %d no %d anim %d flags %x, taken %d", o[0], o[1], o[2], o[3], o[5], o[10], at<int>(0x35c1fa0 + o[0] * 0x2c));
    if (strcmp(t, was[g_inP2c])) strcpy(was[g_inP2c], t), logf("%s, now %d", t, at<int>(0x351df34));
  }
  if (g_camLog % 100 == 0 && parent > 0) {
    const uint32_t* c = reinterpret_cast<const uint32_t*>(0x35d39f0 + parent * 0x2d4);
    char t[2600] = "";
    for (int i = 0; i < 0x2d4 / 4; i++) if (c[i]) snprintf(t + strlen(t), sizeof t - strlen(t), " %x:%x", i * 4, c[i]);
    for (int k = 0; k < 2600 && t[k]; k += 700) logf("thing %d: %.700s", parent, t + k);
    const uint32_t* q = reinterpret_cast<const uint32_t*>(c[0x298 / 4]);
    if (q) logf("thing %d linked: %x %x %x %x %x %x %x %x %x %x %x %x %x", parent, q[0], q[1], q[2], q[3], q[4], q[5], q[6], q[7], q[8], q[9], q[10], q[11], q[12]);
    const uint32_t was[6] = {c[9], c[10], c[11], c[12], c[13], c[14]};
    reinterpret_cast<void (*)(int, int)>(0x442b30)(0, parent);
    logf("thing %d moved by the game: %.3f %.3f %.3f, %.3f %.3f %.3f -> %.3f %.3f %.3f, %.3f %.3f %.3f", parent, double(reinterpret_cast<const float&>(was[0])), double(reinterpret_cast<const float&>(was[1])), double(reinterpret_cast<const float&>(was[2])), double(reinterpret_cast<const float&>(was[3])), double(reinterpret_cast<const float&>(was[4])), double(reinterpret_cast<const float&>(was[5])), double(at<float>(uintptr_t(c) + 0x24)), double(at<float>(uintptr_t(c) + 0x28)), double(at<float>(uintptr_t(c) + 0x2c)), double(at<float>(uintptr_t(c) + 0x30)), double(at<float>(uintptr_t(c) + 0x34)), double(at<float>(uintptr_t(c) + 0x38)));
    logf("thing %d: object %d, server %x", parent, reinterpret_cast<const int16_t*>(0x1fe58c8)[parent], at<int>(at<uintptr_t>(0x23d4ad8) + uintptr_t(parent) * at<int>(0x23d4adc)));
  }
  if (g_camLog % 40 == 0 && parent > 0) {  // what plays on it
    const int object = reinterpret_cast<const int16_t*>(0x1fe58c8)[parent];
    const uintptr_t tree = object ? at<uintptr_t>(0x1f978c8 + object * 0x68) : 0;
    char t[600] = "";
    if (tree) run_leaves(at<uint16_t>(tree + 4), t, sizeof t, 0);
    logf("PLAYS %d: thing %d object %d tree %x:%s", g_inP2c + 1, parent, object, unsigned(tree), t);
  }
  logf("tie %d: number %d, parent %d, client %d, cent type %d, tag %x | before %.3f %.3f %.3f after %.3f %.3f %.3f | on %d, flags %x %x, offs %x", g_inP2c + 1, me, parent, at<int>(cent + 0x17c), at<int>(cent + 0xd4), at<int>(ci + 0x524), double(g_tieWas[0]), double(g_tieWas[1]), double(g_tieWas[2]), double(at<float>(0x351e074)), double(at<float>(0x351e078)), double(at<float>(0x351e07c)), at<uint8_t>(0x35ce818), at<int>(0x351df5c), at<int>(0x351e01c), at<int>(0x351e79c));
}
extern "C" void on_damage(const int* a) {  // target, what, who, direction, place, points, flags, kind (0 unknown, 2 rifle, ... as MOD_ in the scripts)
  const uintptr_t base = at<uintptr_t>(0x23d4ad8);
  const int size = at<int>(0x23d4adc);
  if (g_second < 0 || !base || size <= 0) return;
  const bool second = uintptr_t(a[0]) == base + uintptr_t(g_second) * size;
  if (!second && uintptr_t(a[0]) != base) return;
  if (g_strong1 && !second && a[5] >= 100000) const_cast<int*>(a)[5] = 1;  // "!strong1": also what is meant to kill whatever the health is (held by a banzai soldier)
  const uintptr_t who = uintptr_t(a[2]);
  logf("player %d hit: %d points, kind %d, flags %x, by %d, with %d, health kind %d", second ? 2 : 1, a[5], a[7], a[6], who >= base ? int((who - base) / size) : -1, a[8], at<int>(player_state(second ? g_second : 0) + 4));
}
extern "C" void on_stand_gun(uintptr_t gun, uintptr_t who, const float* o) {  // a shot from a machine gun on its stand: o[0] ahead, o[9] from where, o[12] to where; asked for with "!marks"
  const uintptr_t base = at<uintptr_t>(0x23d4ad8);
  const int size = at<int>(0x23d4adc);
  if (!g_marksLog || g_second < 0 || size <= 0) return;
  const int n = int((who - base) / size);
  static int said[2] = {};
  if ((n && n != g_second) || said[n != 0]++ >= 60) return;
  const uintptr_t ps = player_state(n);
  logf("gun %d of player %d shoots from %.1f %.1f %.1f ahead %.3f %.3f %.3f, muzzle %.1f %.1f %.1f | looks %.2f %.2f at %.1f %.1f %.1f, turned to %.2f %.2f", int((gun - base) / size), n ? 2 : 1, double(o[12]), double(o[13]), double(o[14]), double(o[0]), double(o[1]), double(o[2]),
       double(o[9]), double(o[10]), double(o[11]), double(at<float>(ps + 0x124)), double(at<float>(ps + 0x128)), double(at<float>(ps + 0x20)), double(at<float>(ps + 0x24)), double(at<float>(ps + 0x28)), double(at<float>(gun + 0x54)), double(at<float>(gun + 0x58)));
}
__attribute__((naked)) void hook_stand_gun() {  // 0x567a1a: gun in eax, who and where to on the stack
  __asm__("pushl %eax; pushl 12(%esp); pushl 12(%esp); movl 8(%esp), %eax; pushl $1f; pushl $0x567760; ret; 1: addl $8, %esp; pushal; pushl 44(%esp); pushl 44(%esp); pushl 40(%esp); call _on_stand_gun; addl $12, %esp; popal; addl $4, %esp; ret");
}
__attribute__((naked)) void hook_damage() { __asm__("pushal; leal 36(%esp), %eax; pushl %eax; call _on_damage; addl $4, %esp; popal; pushl $0x4f5d70; ret"); }
__attribute__((naked)) void hook_tie() { __asm__("pushal; call _tie_before; popal; pushl $1f; pushl $0x460420; ret; 1: pushal; call _tie_after; popal; ret"); }
#endif
int g_camLog = 0;  // "!cam N": both cameras for N pictures
bool g_smooth = false;  // "!smooth": where player 2 is, picture by picture
void notes_back() {
#ifdef WAWSS_TEST
  if (g_smooth) {
    static char t[3000] = "";
    static float x = 0, yaw = 0;
    const float dx = hypotf(at<float>(0x351df70) - x, 0), nx = at<float>(0x351df74), ny = at<float>(0x351e078);
    (void)dx;
    static float y = 0;
    static float want = 0;
    static int last = 0, cg = 0;
    const int c2 = *reinterpret_cast<int*>(g_cmds2 + (g_cmd2 & 127) * 0x38);
    snprintf(t + strlen(t), sizeof t - strlen(t), " %.1f|%.2f,%.2f,c%d,g%d,s%d", double(hypotf(at<float>(0x351df70) - x, nx - y)), double(remainderf(ny - yaw, 360)), double(remainderf(p2_yaw() - want, 360)), c2 - last, at<int>(0x351df34) - cg, in<int>(g_snaps[g_snapNow], 8) - at<int>(0x351df34));
    want = p2_yaw(), last = c2, cg = at<int>(0x351df34);
    x = at<float>(0x351df70), y = nx, yaw = ny;
    if (strlen(t) > 700) logf("STEPS%s", t), t[0] = 0;
  }
  log_angles();
#endif
  const float z = at<float>(0x307d690);
  g_p2Most[0] = at<float>(0x307d694), g_p2Most[1] = at<float>(0x307d698);  // slower while stunned or at a mounted gun
  g_p2Zoom = z > 0.02f && z < 4 ? z : 1;
  g_p2Gun[0] = at<float>(0x307d67c), g_p2Gun[1] = at<float>(0x307d680), g_p2GunKnown = true;
  memcpy(reinterpret_cast<void*>(0x307d668), g_notes, sizeof g_notes);
}
// "Reload" has no key on PC; on the console its button stood in front, and it was higher up in the two pictures (measured in pictures of the PS3 version).
char g_reload[80] = "";
void reload_place(const char* s, float* x, float* y) {
  if (!g_reload[0] || strcmp(s, g_reload) || !g_set.classic || g_viewsShown < 2 || g_splitMission || menu_up()) return;
  const float k = 1 - fmaxf(0.f, share_of(g_pass) * 2 - 1), *const p = &at<float>(0x957318);
  *x -= 39 * p[0] * k, *y -= 60 * p[1] * k;
}
const char* hook_reload(const char* name, const char* what, int how) {  // 0x42d1a5, instead of 0x5acf20
  const char* text = reinterpret_cast<const char* (*)(const char*, const char*, int)>(0x5acf20)(name, what, how);
  bool ps = false;
  if (!text || strcmp(name, "PLATFORM_RELOAD") || strchr(text, '\x01') || !pad_for_hints(&ps)) return text;
  snprintf(g_reload, sizeof g_reload, "%s %s", ps ? "\x01""c" : "\x01""C", text);
  return g_reload;
}
float g_fovNow = 0;  // what holds for this picture. A mission that sets something of its own every moment (Black Cats, from the first boats on) sends all it has set along, the angle, too:
// for one picture in five player 1 had 65 again, and the gun jumped
void fov_again() {
  if (g_fovNow > 0) at<float>(at<uintptr_t>(0x368eb70) + 0x10) = g_fovNow;
}
struct OwnFov {  // the angle of view of a player, for the time of their picture; 65 is the game's own
  float *v, was;
  explicit OwnFov(int p) : v(at<uintptr_t>(0x368eb70) ? &at<float>(at<uintptr_t>(0x368eb70) + 0x10) : nullptr), was(v ? *v : 0) {
    if (v && g_second >= 0 && (g_set.fov[p] != 65 || g_set.fov[1 - p] != 65)) *v = g_fovNow = float(g_set.fov[p]);
  }
  ~OwnFov() {
    g_fovNow = 0;
    if (v) *v = was;
  }
};
// ---- once per picture ----
// Steps of 0x4621e0 that belong to the picture as a whole: with two halves they ran twice (physics at double speed, player 1's inputs taken twice).
#define ONCE(name, target) \
  __attribute__((naked)) void name() { __asm__("cmpb $0, _g_inP2c; jne 1f; pushl $" #target "; ret; 1: ret"); }
ONCE(once_ropes, 0x6d90e0)     // at 0x4623cf
ONCE(once_physics, 0x5ec3f0)   // 0x4623e9
ONCE(once_own_body, 0x60f990)  // 0x46262b, and what comes of it at 0x46263d: player 2's body moves on with all others that player 1 sees; here a second time (sprinting at double speed)
ONCE(once_own_notes, 0x442320)
ONCE(once_mouse, 0x5fa850)     // 0x4625dc
ONCE(once_command, 0x63e940)   // 0x4625e3
ONCE(once_vehicles, 0x62a220)  // 0x462798
ONCE(once_debug, 0x461520)     // 0x4627af
// The sound part still knows two pairs of ears, 0x38 bytes each at 0x4dc2e58 (+0x34 in use), and takes the nearer one for every sound.
// In the game the second pair is there for amplify() of the scripts, which gives it a range (0x4dc2ed8). Nobody had set it for player 2: it was 0, and they heard their own gun only.
__attribute__((naked)) void hook_ear() {  // 0x462746: number of the player in edi
  __asm__("cmpb $0, _g_inP2c; je 1f; movl $1, %edi; movl $40000, 0x4dc2ed8; 1: pushl $0x6af610; ret");
}
// Beside the place of the ears the sound part takes their number for that of a client game, too: to see whether whoever makes the sound is a friend, and for the reverb. There is one client
// game, and with 2 it read what lies behind: wrong volumes, and in the end a crash.
bool one_client_of_sounds() {
  struct Place { uintptr_t at; uint8_t was[6]; int size; };
  static const Place places[] = {{0x6af280, {0xc1, 0xe0, 0x0a}, 3}, {0x6b5ca8, {0x8b, 0x81, 0x30, 0x01, 0, 0}, 6}, {0x6b6c0d, {0x8b, 0x86, 0x30, 0x01, 0, 0}, 6}};
  for (const Place& p : places)
    if (memcmp(reinterpret_cast<void*>(p.at), p.was, size_t(p.size))) return false;
  for (const Place& p : places) {
    uint8_t* const to = reinterpret_cast<uint8_t*>(p.at);
    DWORD old;
    if (!VirtualProtect(to, size_t(p.size), PAGE_EXECUTE_READWRITE, &old)) return false;
    memset(to, 0x90, size_t(p.size)), to[0] = 0x33, to[1] = 0xc0;  // xor eax, eax
    VirtualProtect(to, size_t(p.size), old, &old);
    FlushInstructionCache(GetCurrentProcess(), to, size_t(p.size));
  }
  return true;
}
int hook_check_paused();
extern "C" void on_predicted() {  // player 2 looks where the stick says, also in the picture after a step of the server
  fov_again();
  const uintptr_t ps = 0x351df50;
  // Tied to something that moves (the boats of Little Resistance): in the picture after a step of the server the view still has the tilt of the one before, and the game turns it by that
  // of the boat once more (0x460420). The two cancelled out for one picture, 20 times a second. Worked out anew, the view begins with this tilt every time.
  if (g_inP2c && at<int>(ps + 4) == 1) at<float>(ps + 0x12c) = remainderf(at<float>(ps + 0x84), 360);
  if (!g_inP2c || (at<int>(ps + 4) != 0 && at<int>(ps + 4) != 6)) return;
  const float pitch = remainderf(g_p2Look[0] + at<float>(ps + 0x7c), 360), yaw = remainderf(g_p2Look[1] + at<float>(ps + 0x80), 360);
  if (fabsf(remainderf(pitch - at<float>(ps + 0x124), 360)) < 25 && fabsf(remainderf(yaw - at<float>(ps + 0x128), 360)) < 25) at<float>(ps + 0x124) = pitch, at<float>(ps + 0x128) = yaw;
}
__attribute__((naked)) void hook_predict() {  // 0x4625ef
  __asm__("movl $0x666370, %ecx; call *%ecx; pushal; call _on_predicted; popal; ret");
}
// The scripts of the client game (background sounds, the breath of whoever is hurt) count pictures, not time: their "wait" is right at 60 a second. Run in both halves of 90 pictures a second
// everything went three times too fast, and the panting was heard double. With two views: once for both, 60 times a second at most.
extern "C" int client_scripts_now() {
  if (g_viewsShown < 2) return 1;
  if (g_inP2c) return 0;
  static LARGE_INTEGER often{}, next{};
  LARGE_INTEGER now;
  if (!often.QuadPart) QueryPerformanceFrequency(&often);
  QueryPerformanceCounter(&now);
  const long long step = often.QuadPart / 60;
  if (now.QuadPart < next.QuadPart && next.QuadPart - now.QuadPart <= step) return 0;
  next.QuadPart = now.QuadPart - next.QuadPart > step ? now.QuadPart + step : next.QuadPart + step;
  return 1;
}
__attribute__((naked)) void hook_client_scripts() {  // 0x4624e9: which scripts in eax
  __asm__("pushal; call _client_scripts_now; testl %eax, %eax; popal; jz 1f; pushl $0x69ade0; ret; 1: ret");
}
extern "C" void on_flames(int client);
bool install_once() {
  return patch_call(0x4624e9, 0x69ade0, reinterpret_cast<void*>(hook_client_scripts)) && patch_call(0x4623cf, 0x6d90e0, reinterpret_cast<void*>(once_ropes)) && patch_call(0x4623e9, 0x5ec3f0, reinterpret_cast<void*>(once_physics)) &&
         patch_call(0x4625ef, 0x666370, reinterpret_cast<void*>(hook_predict)) &&
         patch_call(0x4625dc, 0x5fa850, reinterpret_cast<void*>(once_mouse)) && patch_call(0x4625e3, 0x63e940, reinterpret_cast<void*>(once_command)) &&
         patch_call(0x462798, 0x62a220, reinterpret_cast<void*>(once_vehicles)) && patch_call(0x462784, 0x62a8d0, reinterpret_cast<void*>(on_flames)) && patch_call(0x4627af, 0x461520, reinterpret_cast<void*>(once_debug)) &&
         patch_call(0x462746, 0x6af610, reinterpret_cast<void*>(hook_ear)) && patch_call(0x636773, 0x635bb0, reinterpret_cast<void*>(hook_check_paused));
}
// Effects at the gun in hand (flash, smoke, casings) hang on object 0x800 + gun, and both players have such an object. An effect has two bits
// for the owner (+0x18, 20 and 21; type in 30 and 31, object in the lowest 12): 1 for player 2. Each is moved and drawn in its owner's half only.
extern "C" int gun_effect_owner() { return g_inP2 ? 1 : 0; }
__attribute__((naked)) void hook_effect_owner() { __asm__("pushl %ecx; pushl %edx; call _gun_effect_owner; popl %edx; popl %ecx; ret"); }  // 0x4b2500
bool of_other_half(uint32_t v, bool half2) {
  const int object = int(v & 0xfff);
  if (v >> 30 != 1 || object == 0xfff || g_second < 0) return false;
  if (object >= 0x800) return (v >> 20 & 3) != uint32_t(half2);
  return g_both && object < 4 && object == (half2 ? g_second : 0);  // on a player's own body, as the flash the others see: not for their own eyes
}
extern "C" int not_our_effect(uint32_t v) { return of_other_half(v, g_inP2); }
// They are drawn later by a helper, each half on its own: the job (eye and so on, 0x4a48d0) takes along whose it is, in a byte nobody uses.
extern "C" { int g_drawHalf = 0; void* g_effectDraw = nullptr; }
extern "C" void on_effect_job(uint8_t* job) { job[0x45] = g_inP2; }
extern "C" int not_drawn(uint32_t v) { return of_other_half(v, g_drawHalf == 1); }
__attribute__((naked)) void hook_effect_job() { __asm__("pushal; pushl %eax; call _on_effect_job; addl $4, %esp; popal; pushl $0x4a48d0; ret"); }          // 0x6f6f33: job in eax
__attribute__((naked)) void hook_effect_draw() { __asm__("pushl %ecx; movzbl 0x45(%eax), %ecx; movl %ecx, _g_drawHalf; popl %ecx; jmp *_g_effectDraw"); }  // 0x4a4740: job in eax
__attribute__((naked)) void hook_one_effect() {  // 0x4a4628, instead of 0x4a4240: effect in ecx
  __asm__("pushal; pushl 0x18(%ecx); call _not_drawn; addl $4, %esp; testl %eax, %eax; popal; jnz 1f; pushl $0x4a4240; ret; 1: ret");
}
extern "C" { void *g_effectOn1 = nullptr, *g_effectOn2 = nullptr; }
#define EFFECT(name, on) __attribute__((naked)) void name() { __asm__("pushal; pushl 0x18(%eax); call _not_our_effect; addl $4, %esp; testl %eax, %eax; popal; jnz 1f; jmp *_" #on "; 1: ret"); }
EFFECT(hook_effect1, g_effectOn1)  // 0x4b2ae0: effect in eax
EFFECT(hook_effect2, g_effectOn2)  // 0x4b2be0
// Player 2's half would add noises of the surroundings of its own to those of player 1: twice as many as there should be.
extern "C" { void* g_noiseOn = nullptr; }
extern "C" int on_noise(const uintptr_t* sound) {
  if (g_second < 0 || !sound || !*sound) return 0;
  const char* name = reinterpret_cast<const char*>(*sound);
#ifdef WAWSS_TEST
  if (!strncmp(name, "breathing", 9)) logf("breath: %s in half %d at %d", name, g_inP2 ? 2 : 1, at<int>(0x351df34));
#endif
  if (g_inP2 && !strncmp(name, "amb_", 4)) return 1;
  if (!strncmp(name, "weap_flamethrower", 17)) {  // its roar is called "_fireloop", for the one who holds it, too; whose it is: on_flames
#ifdef WAWSS_TEST
    static DWORD last = 0;
    if (GetTickCount() - last > 300) last = GetTickCount(), logf("flames: %s in half %d", name, g_inP2 ? 2 : 1);
#endif
    return 0;
  }
  if (!strncmp(name, "dryfire_", 8)) {  // the click of an empty gun: the same
#ifdef WAWSS_TEST
    logf("empty gun: %s in half %d", name, g_inP2 ? 2 : 1);
#endif
    return !strstr(name, "_plr");
  }
  if (!strcmp(name, "ammo_pickup") || !strcmp(name, "weap_pickup")) return 1;  // picked up by the other player: their own half says so with "_plr"
  return !strncmp(name, "weap_", 5) && strstr(name, "_fire") && !strstr(name, "_plr");  // a shot of the other player from outside: their own half plays it already
}
__attribute__((naked)) void hook_noise() {  // 0x6b23f0: sound in eax; -1 is "none"
  __asm__("pushal; pushl %eax; call _on_noise; addl $4, %esp; testl %eax, %eax; popal; jnz 1f; jmp *_g_noiseOn; 1: orl $-1, %eax; ret");
}
// 0x62a8d0 lets the flames of all flamethrowers grow, those of the one looking from the gun before their eye, all others from the gun their figure holds. Run in both halves, the same flame came
// from both places in turn. Now each player's own grows in their half, everything else in player 1's.
extern "C" void on_flames(int client) {
  const auto grow = reinterpret_cast<void (*)(int)>(0x62a8d0);
  if (g_viewsShown < 2 || g_second < 0) return grow(client);
  static uint8_t* off[0x400];
  int n = 0;
  for (int i = 0; i < 0x400; i++)
    if ((i == g_second) != g_inP2c)
      if (uint8_t* const there = reinterpret_cast<uint8_t*>(0x35d39f0 + i * 0x2d4 + 0x2d0); *there & 2) *there &= ~2, off[n++] = there;
  grow(client);
  while (n) *off[--n] |= 2;
}
// While the picture of a pause slides, its menu is drawn in two places in turn, and the pointer goes on and off a line with each: a rattle of clicks.
extern "C" { void* g_uiSoundOn = nullptr; }
extern "C" int on_ui_sound(const uintptr_t* sound) {
  static bool was = false;
  static DWORD since = 0;
  const DWORD now = GetTickCount();
  if (const bool up = menu_up(); up != was) was = up, since = now;
  return g_second >= 0 && sound && *sound && now - since < 400 && !strncmp(reinterpret_cast<const char*>(*sound), "mouse_over", 10);
}
__attribute__((naked)) void hook_ui_sound() {  // 0x6b24e0: sound in eax
  __asm__("pushal; pushl %eax; call _on_ui_sound; addl $4, %esp; testl %eax, %eax; popal; jnz 1f; jmp *_g_uiSoundOn; 1: orl $-1, %eax; ret");
}
// The shots of a vehicle's guns are heard and seen once, in player 1's half, and the game asks only whether the one looking sits at that gun: player 2's own gun made the thin noise of
// somebody else's. For a gun the other player sits at, it is asked with the state of that player.
extern "C" { void* g_shotOn = nullptr; bool g_shotTwice = false; }
extern "C" void on_shot(uint32_t* a) {  // a[1] the thing that fires, a[2] the event (0x1c: the main gun, seat 0; 0xa3..0xaa: gunner 1 to 4, twice), a[5] the state of the one looking
  g_shotTwice = false;
  if (g_second < 0 || !g_ownReady || g_inP2) return;
  g_shotTwice = at<int>(a[1] + 0xd4) == 1 && at<int>(a[1] + 0xd0) == g_second;
  const int kind = at<int>(a[1] + 0xd4);  // 0xb: a machine gun on its stand, 0xd: a vehicle
  if (kind != 0xb && (kind != 0xd || (a[2] != 0x1c && a[2] - 0xa3 > 7))) return;
  const uintptr_t other = reinterpret_cast<uintptr_t>(g_own) + kOwn[0].size + (0x351df50 - 0x351df24);
  if (kind == 0xb) {
    if (at<int>(other + 0xcc) & 0x300 && at<int>(other + 0x83c) == at<int>(a[1] + 0xd0)) {
      a[5] = other;
#ifdef WAWSS_TEST
      static DWORD last = 0;
      if (GetTickCount() - last > 1000) last = GetTickCount(), logf("shot of the machine gun player 2 holds");
#endif
    }
    return;
  }
  if (at<int>(other + 0xcc) & 0x4000 && at<int>(other + 0x83c) == at<int>(a[1] + 0xd0) && at<uint32_t>(other + 0x840) == (a[2] == 0x1c ? 0 : (a[2] - 0xa3) % 4 + 1)) {
    a[5] = other;
#ifdef WAWSS_TEST
    static DWORD last = 0;
    if (GetTickCount() - last > 1000) last = GetTickCount(), logf("shot of the gun player 2 sits at: event %x, seat %d", unsigned(a[2]), at<int>(other + 0x840));
#endif
  }
}
__attribute__((naked)) void hook_shot() { __asm__("pushal; leal 36(%esp), %eax; pushl %eax; call _on_shot; addl $4, %esp; popal; jmp *_g_shotOn"); }  // 0x46a7a0
// Player 2 hears their own gun in their own half. In that of player 1 the same shot was heard once more, as that of somebody else: there it is only seen.
__attribute__((naked)) void hook_shot_sound() { __asm__("cmpb $0, _g_shotTwice; jne 1f; pushl $0x6b76d0; 1: ret"); }  // 0x46aabc, the caller clears the stack
// The reload of player 2: their hands make its sounds, in their half. In that of player 1 the game added the reload of somebody else, one sound for all pistols and a third of a second late.
extern "C" int own_reload(int who) {
#ifdef WAWSS_TEST
  if (g_soundLog) logf("RELOAD of %d, player 2 is %d, own %d, half %d", who, g_second, g_ownReady, g_inP2);
#endif
  return who == g_second && g_ownReady && !g_inP2;
}
__attribute__((naked)) void hook_reload_sound() {  // 0x448ea7, instead of 0x448640: whose in edi, cl: the one looking
  __asm__("testb %cl, %cl; jnz 2f; pushal; pushl %edi; call _own_reload; addl $4, %esp; testl %eax, %eax; popal; jz 2f; ret; 2: pushl $0x448640; ret");
}
// The other kinds of a reload (0x448dd6, 0x448e11, 0x448e4c, 0x448e87), instead of 0x662ff0: whose in ecx, where in edx, the sound on the stack.
__attribute__((naked)) void hook_reload_other() {
  __asm__("pushal; pushl %ecx; call _own_reload; addl $4, %esp; testl %eax, %eax; popal; jz 2f; ret; 2: pushl $0x662ff0; ret");
}
// Whoever has no health left while somebody else is up goes down with a pistol and can be helped up: the game decides that by itself. In the flying boat of Black Cats they fell out
// of it into the sea. There they die, as in the mission for one, which has a scene for it at every gun.
extern "C" { void* g_downOn = nullptr; }
extern "C" int on_down();
__attribute__((naked)) void hook_down() { __asm__("pushal; call _on_down; testl %eax, %eax; popal; jnz 1f; jmp *_g_downOn; 1: xorl %eax, %eax; ret"); }  // 0x4f2950
// Under water a player drowns some time after their last breath, and that time is 0 for one who has just come in: when a mission follows others the clock is far on by then, and whoever begins
// in the sea is hit in every step until they are dead. Player 2 begins Black Cats there, for as long as it takes to seat them, and the mission failed at once.
extern "C" void on_breath(uintptr_t who) {
  const uintptr_t c = at<uintptr_t>(who + 0x180);
  if (const int now = at<int>(0x18f6dc8); c && now - at<int>(c + 0x2288) > 60000) at<int>(c + 0x2288) = now;
}
__attribute__((naked)) void hook_breath() { __asm__("pushal; pushl %eax; call _on_breath; addl $4, %esp; popal; pushl $0x4e7210; ret"); }  // instead of 0x4e7210: who in eax
// A machine gun on its stand: in every step of the server the game first turns it some way back to where it rests, also while somebody holds it, and then to where they look. Whatever asks
// for its bones in between (a shot passing by, a soldier looking) has them made, and they were kept for the rest of the step: the shot left up to 10 degrees of turn away, 8 units lower and
// 7 beside the eye, and hit the wall the gun stands on. The bones are made anew now, for either player.
extern "C" void on_gun_turned(const int* gun) {
  if (const int slot = at<int16_t>(0x1f964c8 + uintptr_t(*gun) * 2)) at<int>(0x1f978c8 + slot * 0x68 + 0x44) = 0;
}
__attribute__((naked)) void hook_gun_turned() {  // 0x568822, instead of 0x5684f0: gun in esi, who in eax
  __asm__("pushl $1f; pushl $0x5684f0; ret; 1: pushal; pushl %esi; call _on_gun_turned; addl $4, %esp; popal; ret");
}
// The picture of such a gun is turned by a pointer to where the one looking looks (0x440e50), a place that holds player 1's view again as soon as player 2's half is done. The shots of
// player 2 are drawn after that: the bullet holes were where player 1 looked, in the same spot whichever way player 2 turned the gun. Each player's gun keeps a copy of their own view.
extern "C" void on_gun_look(uintptr_t thing) {
  static float look[2][3];
  if (!at<uint8_t>(thing + 0x54)) return;
  float* const mine = look[at<int>(0x351df50 + 0xf8) != 0];
  memcpy(mine, reinterpret_cast<void*>(0x351df50 + 0x124), 12);
  at<const float*>(thing + 0x48) = mine;
}
__attribute__((naked)) void hook_gun_look() {  // 0x44106d and 0x672cc0, instead of 0x440e50: the thing in eax, one value on the stack, which the caller clears
  __asm__("pushl %eax; pushl 8(%esp); pushl $1f; pushl $0x440e50; ret; 1: addl $4, %esp; popl %eax; pushal; pushl %eax; call _on_gun_look; addl $4, %esp; popal; ret");
}
extern "C" { void* g_soundOn = nullptr; }
extern "C" void on_sound(const uintptr_t* a) {  // a[0] from where, a[1] the sound
  const char* name = a[1] ? at<const char*>(a[1]) : nullptr;
  if (name) dogs_sound(name);
#ifdef WAWSS_TEST
  if (g_soundLog) {
  logf("SOUND %s from %x, half %d", name ? name : "-", unsigned(a[0]), g_inP2);
  if (name && (!strcmp(name, "mouse_over") || strstr(name, "_3p"))) {
    char t[300] = "";
    for (int i = 2, n = 0; i < 4000 && n < 24; i++)
      if (a[i] > 0x401000 && a[i] < 0x7e0000 && (*reinterpret_cast<uint8_t*>(a[i] - 5) == 0xe8 || *reinterpret_cast<uint8_t*>(a[i] - 2) == 0xff || *reinterpret_cast<uint8_t*>(a[i] - 3) == 0xff || *reinterpret_cast<uint8_t*>(a[i] - 6) == 0xff)) snprintf(t + strlen(t), sizeof t - strlen(t), " %x", unsigned(a[i])), n++;
    logf("  by%s", t);
  }
  }
#endif
}
__attribute__((naked)) void hook_sound() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; call _on_sound; addl $4, %esp; popal; jmp *_g_soundOn"); }
extern "C" { uintptr_t g_scriptBack = 0, g_scriptOn = 0x68b040; }
extern "C" char* on_script(char* text) { return dogs_script(text), vendetta(scripts_repair(text)); }
__attribute__((naked)) void hook_script() {  // 0x689b53, instead of 0x68b040: gives the text of a script
  __asm__("popl _g_scriptBack; call *_g_scriptOn; pushl _g_scriptBack; pushal; pushl %eax; call _on_script; addl $4, %esp; movl %eax, 28(%esp); popal; ret");
}
extern "C" void __cdecl on_around(const float* eye, int who, struct Around* list);
#ifdef WAWSS_TEST
bool g_marksLog = false;
extern "C" { void *g_fxBegin = nullptr, *g_fxMark = nullptr; }
extern "C" void on_fx_begin(const uintptr_t* a) {  // a[0] from where, a[2] the effect
  static int said = 0;
  if (g_marksLog && a[2] && said++ < 200) logf("effect %s from %x, half %d, thread %lx", at<const char*>(a[2]), unsigned(a[0]), g_inP2, GetCurrentThreadId());
}
extern "C" void on_fx_mark() {
  static int said = 0;
  if (g_marksLog && said++ < 60) logf("a mark is asked for, half %d, holes %d", g_inP2, at<uint16_t>(0x16aa54e));
}
__attribute__((naked)) void hook_fx_begin() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; call _on_fx_begin; addl $4, %esp; popal; jmp *_g_fxBegin"); }
__attribute__((naked)) void hook_fx_mark() { __asm__("pushal; call _on_fx_mark; popal; jmp *_g_fxMark"); }
void marks_logged() {  // 0x71ea48, instead of 0x4a9800: the holes in the world
  const uintptr_t f = at<uintptr_t>(0x3dcb498);
  const int was = at<int>(f + 0x144d70);
  const uint16_t first = at<uint16_t>(0x16aa54e);
  reinterpret_cast<void (*)()>(0x4a9800)();
  static int said = 0;
  if (g_marksLog && first != 0xffff && said++ < 6) logf("marks: half %d pass %d view %d thread %lx, eye %.0f %.0f planes %d, first %d, indices %d -> %d, ref eye %.0f %.0f", g_inP2, g_pass, at<int>(f + 0x144dd0), GetCurrentThreadId(), double(at<float>(0x16d7100)), double(at<float>(0x16d7104)), at<int>(0x16d7194), first, was, at<int>(f + 0x144d70), double(at<Refdef>(0x3520338).eye[0]), double(at<Refdef>(0x3520338).eye[1]));
}
#endif
#ifdef WAWSS_TEST
// 0x60b790 makes the bones of a thing ready: is what it is made of still there?
extern "C" { void* g_bonesOn = nullptr; }
extern "C" void on_bones(uintptr_t d) {
  const auto fine = [](uintptr_t p) { return p > 0x100000 && !IsBadReadPtr(reinterpret_cast<void*>(p), 0x40); };
  const int n = at<uint8_t>(d + 9);
  const uintptr_t models = at<uintptr_t>(d + 0x64);
  int bad = at<uint16_t>(d + 4) ? -1 : 77;
  if (!fine(models)) bad = 99;
  for (int i = 0; bad < 0 && i < n; i++)
    if (!fine(at<uintptr_t>(models + i * 4))) bad = i;
  if (bad < 0) return;
  const int slot = int(d - 0x1f978c8) / 0x68;
  char t[400] = "";
  for (int o = 0; o < 0x880; o++)
    if (at<int16_t>(0x1fe58c8 + o * 2) == slot) snprintf(t + strlen(t), sizeof t - strlen(t), " object %x", o);
  for (int w = 0; w < 128; w++)
    if (at<uintptr_t>(0x3463c40 + w * 0x48) == d) snprintf(t + strlen(t), sizeof t - strlen(t), " gun %d (%s)", w, at<uintptr_t>(0x8f6770 + w * 4) ? at<const char*>(at<uintptr_t>(0x8f6770 + w * 4)) : "?");
  logf("BONES of slot %d: part %d of %d is gone (list %x: %x %x %x), half %d, by%s; guns %d; ent %d, dup %d, %d bones", slot, bad, n, unsigned(models), fine(models) ? at<int>(models) : 0, fine(models) ? at<int>(models + 4) : 0, fine(models) ? at<int>(models + 8) : 0, g_inP2, t, at<int>(0x46de3bc), at<uint16_t>(d + 6), at<uint16_t>(d + 4), at<uint8_t>(d + 8));
}
__attribute__((naked)) void hook_bones() { __asm__("pushal; pushl %eax; call _on_bones; addl $4, %esp; popal; jmp *_g_bonesOn"); }
#endif
#ifdef WAWSS_TEST
extern "C" { void *g_thingMade = nullptr, *g_thingGone = nullptr; }
extern "C" void on_thing_made(uintptr_t d, const uint32_t* sp) { thing_note(d, true, sp); }
extern "C" void on_thing_gone(uintptr_t d, const uint32_t* sp) { thing_note(d, false, sp); }
__attribute__((naked)) void hook_thing_made() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; pushl %esi; call _on_thing_made; addl $8, %esp; popal; jmp *_g_thingMade"); }
__attribute__((naked)) void hook_thing_gone() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; pushl %esi; call _on_thing_gone; addl $8, %esp; popal; jmp *_g_thingGone"); }
#endif
// The game does not begin effects out of sight, but asks the last camera only: hits of player 1 left no holes and no dust while player 2 looked elsewhere. Beginning all of them
// filled the store of 1024, and what is given up for a new one was now and then still in use (crashes 0x4ad647, 0x71a490). So both cameras are asked: 0x4ac700, part of the
// effect on the stack, camera in esi (0x16d71b0, the one of the picture before), place in edi; 1 is out of sight.
extern "C" { uint8_t g_fxCameras[2][0xb0]; int g_fxBoth = 0; void* g_fxOutOfSight = nullptr; }
__attribute__((naked)) void hook_out_of_sight() {
  __asm__("cmpl $0, _g_fxBoth; je 1f; cmpl $0x16d71b0, %esi; jne 1f;"
          "pushl %esi; pushl 8(%esp); movl $_g_fxCameras, %esi; call *_g_fxOutOfSight; addl $4, %esp; testb %al, %al; je 2f;"
          "pushl 8(%esp); movl $_g_fxCameras + 0xb0, %esi; call *_g_fxOutOfSight; addl $4, %esp; 2: popl %esi; ret;"
          "1: jmp *_g_fxOutOfSight");
}
void camera_keep(int player) { memcpy(g_fxCameras[player], reinterpret_cast<void*>(0x16d7100), sizeof g_fxCameras[0]); }
#ifdef WAWSS_TEST
int g_fxMost = 0, g_fxAll = 0;  // "!allfx 1": as before, all are begun
#endif
// The model of the weapon in hand may be gone for a picture: a grenade held at the moment a map takes the weapons away (the fall in Leviathan, 0x4643b7). It is left out then.
// How a thing is drawn if not plainly (in front of all, burning, fading) goes into a list of 128 for the whole picture, and what comes after that is not drawn at all. Two views with many
// soldiers fill it, and the gun of player 2, the last of all, was gone. Nearly all of them say the same: those share a place.
extern "C" int on_special(uint32_t flags, const float* x) {  // x: the registers xmm1, xmm2, xmm3 (4 floats each); 0: as the game does it
  if (g_viewsShown < 2) return 0;
  struct Special { uint32_t flags; float a, b, c; int place; };
  static Special had[32];
  static int n = 0, frame = 0;
  static uintptr_t list = 0;
  static DWORD thread = GetCurrentThreadId();
  if (thread != GetCurrentThreadId()) return 0;
  const uintptr_t now = at<uintptr_t>(0x3dcb498);
  volatile long* const used = &at<long>(now + 0x13b15c);
#ifdef WAWSS_TEST
  static int asked = 0, most = 0;
  static DWORD told = 0;
  asked++, most = *used > most ? int(*used) : most;
  if (GetTickCount() - told > 10000) logf("special places: %d asked for in 10 s, most in use %d of 128", asked, most), told = GetTickCount(), asked = most = 0;
#endif
  if (list != now || frame != at<int>(now + 0x13b150) || (n && had[n - 1].place >= *used)) list = now, frame = at<int>(now + 0x13b150), n = 0;
  for (int i = 0; i < n; i++)
    if (had[i].flags == flags && had[i].a == x[0] && had[i].b == x[8] && had[i].c == x[4]) return had[i].place;
  if (*used >= 0x80) return 0;
  const int place = InterlockedExchangeAdd(used, 1);
  if (place >= 0x80) return *used = 0x80, 0;
  const uintptr_t e = now + 0x13b160 + place * 0x18;
  at<uint32_t>(e) = flags, at<float>(e + 4) = x[0], at<float>(e + 8) = x[8], at<float>(e + 12) = 0, at<float>(e + 20) = x[4];
  if (n < 32) had[n++] = {flags, x[0], x[8], x[4], place};
  return place;
}
__attribute__((naked)) void hook_special() {  // 0x6da36f: flags in ecx, the place goes to ebp
  __asm__("pushl %ecx; pushl %edx; subl $64, %esp; movups %xmm0, 48(%esp); movups %xmm1, (%esp); movups %xmm2, 16(%esp); movups %xmm3, 32(%esp);"
          "movl %esp, %eax; pushl %eax; pushl %ecx; call _on_special; addl $8, %esp; movl %eax, %ebp;"
          "movups (%esp), %xmm1; movups 16(%esp), %xmm2; movups 32(%esp), %xmm3; movups 48(%esp), %xmm0; addl $64, %esp; popl %edx; popl %ecx;"
          "testl %ebp, %ebp; je 1f; pushl $0x6da3d1; ret; 1: movl 0x3dcb498, %eax; pushl $0x6da374; ret");
}
bool share_specials() {
  static const uint8_t was[] = {0xa1, 0x98, 0xb4, 0xdc, 0x03, 0x05, 0x5c, 0xb1, 0x13, 0x00};
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x6da36f);
  if (memcmp(p, was, sizeof was)) return false;
  DWORD old;
  if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_special) - (0x6da36f + 5));
  p[0] = 0xe9, memcpy(p + 1, &way, 4);
  VirtualProtect(p, 5, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), p, 5), true;
}
// Every piece of scenery in sight has a small patch of light in one picture for all of them: 64 in a row, 64 rows, 1024 for what moves and 3072 for what stands. Both views draw from it, player 1's
// first; where more is in sight, bunkers and bushes were missing in player 2's half (Hard Landing). Twice the rows make it 7168, and the three lists of who has which patch move to a larger place.
constexpr int kLit = 8192;
uint16_t g_litFree[kLit], g_litWho[kLit];
int g_litWhen[kLit];
int lit_place(uintptr_t model, uint32_t number) {  // 0x72d140. A picture has room for 4096 new patches, and one more ends the game
  static int when = 0, fresh = 0;
  if (when != at<int>(0x466608c)) when = at<int>(0x466608c), fresh = 0;
  if (!at<uint16_t>(model + 0x44) && ++fresh > 2600) return 0;
  const int got = reinterpret_cast<int(__cdecl*)(uintptr_t, uint32_t)>(0x72d140)(model, number) & 0xff;
#ifdef WAWSS_TEST
  static int most = 0, none = 0;
  static DWORD told = 0;
  most = at<int>(0x4666084) > most ? at<int>(0x4666084) : most, none += !got;
  if (GetTickCount() - told > 10000) logf("lit scenery: %d of %d places given, %d times none left", most, at<int>(0x4666080), none), told = GetTickCount(), most = none = 0;
#endif
  return got;
}
// The buttons that end a sprint (0x413145): the PC version leaves out aiming, so whoever aimed ran on. MW2 and MW3 have 0xcf35 in this place.
bool aiming_ends_sprint() {
  static const uint8_t was[7] = {0xf7, 0x40, 0x08, 0x35, 0xc7, 0, 0};
  void* const to = reinterpret_cast<void*>(0x413149);
  DWORD old;
  if (memcmp(reinterpret_cast<void*>(0x413145), was, sizeof was) || !VirtualProtect(to, 1, PAGE_EXECUTE_READWRITE, &old)) return false;
  *static_cast<uint8_t*>(to) = 0xcf;
  VirtualProtect(to, 1, old, &old);
  FlushInstructionCache(GetCurrentProcess(), to, 1);
  return true;
}
// The score board (0x6680b0) is drawn only at the end of a match or in an online one: Select showed no scores in split screen. In a zombies match for two it is told "online"
// here, and nowhere else. The scores one asks for are sent to player 1's client game only: player 2 gets a copy of the list.
uint8_t g_yesSetting[0x20];
uintptr_t g_scoreOnline = 0;  // what 0x6680c8 reads in place of 0x3058348 (onlinegame)
bool g_scores2 = false;       // player 2 holds Select
bool score_board_patch() {
  static const uint8_t was[6] = {0x8b, 0x15, 0x48, 0x83, 0x05, 0x03};
  void* const to = reinterpret_cast<void*>(0x6680ca);
  DWORD old;
  g_yesSetting[0x10] = 1;
  g_scoreOnline = reinterpret_cast<uintptr_t>(g_yesSetting);
  if (memcmp(reinterpret_cast<void*>(0x6680c8), was, sizeof was) || !VirtualProtect(to, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
  const uint32_t from = uint32_t(reinterpret_cast<uintptr_t>(&g_scoreOnline));
  memcpy(to, &from, 4);
  VirtualProtect(to, 4, old, &old);
  FlushInstructionCache(GetCurrentProcess(), to, 4);
  return true;
}
void score_board_when() {  // before the pictures are made
  const uintptr_t zombies = at<uintptr_t>(0x30520e4), online = at<uintptr_t>(0x3058348);
  g_scoreOnline = g_views > 1 && zombies && at<uint8_t>(zombies + 0x10) == 1 ? reinterpret_cast<uintptr_t>(g_yesSetting) : online ? online : reinterpret_cast<uintptr_t>(g_yesSetting);
}
void score_board_2() {  // player 2's state is in place, player 1's lies in g_own
  reinterpret_cast<void (*)()>(g_scores2 ? 0x435db0 : 0x435d80)();  // "+scores", "-scores"
  memcpy(reinterpret_cast<void*>(0x352b404), g_own + kOwn[0].size + (0x352b404 - 0x351df24), 0x352b4d8 - 0x352b404);
}
bool more_lit_scenery() {
  struct Place { uintptr_t at; uint32_t was, now; int size; };
  const uint32_t free_ = uint32_t(reinterpret_cast<uintptr_t>(g_litFree)), who = uint32_t(reinterpret_cast<uintptr_t>(g_litWho)), age = uint32_t(reinterpret_cast<uintptr_t>(g_litWhen));
  const Place places[] = {
      {0x72d1ac, 0x465c080, free_, 4}, {0x72d4ff, 0x465c080, free_, 4}, {0x72d1c3, 0x4660080, who, 4}, {0x72d1fb, 0x4660080, who, 4}, {0x72da04, 0x4660080, who, 4},
      {0x72d164, 0x4662080, age, 4}, {0x72d1b9, 0x4662080, age, 4}, {0x72d21d, 0x4662080, age, 4}, {0x72d4e9, 0x4662080, age, 4},
      {0x72d838, 0x800, 0x1000, 4}, {0x72d850, 0x800, 0x1000, 4},  // the least there must be for what stands: the size of the picture follows from it
      {0x71167a, 0x04, 0x05, 1}, {0x71167d, 0xfc, 0xfe, 1}, {0x71168d, 0xc002, 0x01b0, 2}};  // the row in 256 steps: 2 a row now, and its middle
  for (const Place& p : places)
    if (memcmp(reinterpret_cast<void*>(p.at), &p.was, size_t(p.size))) return logf("lit scenery at %x: not as expected", unsigned(p.at)), false;
  if (at<int>(0x4666080)) return logf("lit scenery: too late"), false;
  if (!patch_call(0x732d1b, 0x72d140, reinterpret_cast<void*>(lit_place)) || !patch_call(0x7332bc, 0x72d140, reinterpret_cast<void*>(lit_place)) ||
      !patch_call(0x733590, 0x72d140, reinterpret_cast<void*>(lit_place))) return false;
  for (const Place& p : places) {
    void* const to = reinterpret_cast<void*>(p.at);
    DWORD old;
    if (!VirtualProtect(to, size_t(p.size), PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(to, &p.now, size_t(p.size));
    VirtualProtect(to, size_t(p.size), old, &old);
    FlushInstructionCache(GetCurrentProcess(), to, size_t(p.size));
  }
  return true;
}
__attribute__((naked)) void hook_no_hands() {  // 0x469b0c: weapon in edi, its model first
  __asm__("addl $0x14, %esp; cmpl $0, (%edi); jne 1f; pushl $0x469b4a; ret; 1: pushl %edi; pushl $0x351df50; pushl $0x469b15; ret");
}
bool install_no_hands() {
  static const uint8_t was[9] = {0x83, 0xc4, 0x14, 0x57, 0x68, 0x50, 0xdf, 0x51, 0x03};
  if (memcmp(reinterpret_cast<void*>(0x469b0c), was, sizeof was)) return false;
  uint8_t now[9] = {0xe9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90};
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_no_hands) - (0x469b0c + 5));
  memcpy(now + 1, &way, 4);
  DWORD old;
  if (!VirtualProtect(reinterpret_cast<void*>(0x469b0c), sizeof now, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(reinterpret_cast<void*>(0x469b0c), now, sizeof now);
  VirtualProtect(reinterpret_cast<void*>(0x469b0c), sizeof now, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(0x469b0c), sizeof now), true;
}
// With all 1024 effects in use the game gives up an old one for each new one, and now and then the very one another thread is just making: without its description (+0) it
// crashed (0x4ad647). More are in use here than in the game, as those out of sight of one player are made, too. Such a one is let go: unlocked and left, as at the end.
__attribute__((naked)) void hook_effect_gone() {  // 0x4ad63f: effect in edi
  __asm__("movl 0x20(%edi), %eax; movl (%edi), %ebx; testl %ebx, %ebx; je 1f; pushl $0x4ad644; ret; 1: pushl $0x4ad693; ret");
}
bool install_effect_gone() {
  static const uint8_t was[] = {0x8b, 0x47, 0x20, 0x8b, 0x1f};
  if (memcmp(reinterpret_cast<void*>(0x4ad63f), was, sizeof was)) return false;
  uint8_t now[5] = {0xe9};
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_effect_gone) - (0x4ad63f + 5));
  memcpy(now + 1, &way, 4);
  DWORD old;
  if (!VirtualProtect(reinterpret_cast<void*>(0x4ad63f), 5, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(reinterpret_cast<void*>(0x4ad63f), now, 5);
  VirtualProtect(reinterpret_cast<void*>(0x4ad63f), 5, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(0x4ad63f), 5), true;
}
bool install_effects() {
#ifdef WAWSS_TEST
  static const uint8_t made_[] = {0x51, 0x53, 0x6a, 0x38, 0x33, 0xdb}, gone_[] = {0x8b, 0x46, 0x64, 0x53, 0x33, 0xdb};
  logf("things watched: %d %d", detour(0x609340, made_, 6, reinterpret_cast<void*>(hook_thing_made), &g_thingMade), detour(0x6093c0, gone_, 6, reinterpret_cast<void*>(hook_thing_gone), &g_thingGone));
#endif
#ifdef WAWSS_TEST
  static const uint8_t bones[] = {0x83, 0xec, 0x48, 0x53, 0x8b, 0x5c, 0x24, 0x50};
  logf("bones watched: %d", detour(0x60b790, bones, sizeof bones, reinterpret_cast<void*>(hook_bones), &g_bonesOn));
#endif
#ifdef WAWSS_TEST
  patch_call(0x567a1a, 0x567760, reinterpret_cast<void*>(hook_stand_gun));
  patch_call(0x71ea48, 0x4a9800, reinterpret_cast<void*>(marks_logged));
  static const uint8_t begin[] = {0xa1, 0x68, 0x20, 0x6a, 0x01}, mark[] = {0x83, 0xec, 0x3c, 0x53, 0x8b, 0x5c, 0x24, 0x4c};
  logf("effects told: %d %d", detour(0x4ad180, begin, sizeof begin, reinterpret_cast<void*>(hook_fx_begin), &g_fxBegin), detour(0x4a8740, mark, sizeof mark, reinterpret_cast<void*>(hook_fx_mark), &g_fxMark));
#endif
  static const uint8_t sound[] = {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8};
  detour(0x6b1c70, sound, sizeof sound, reinterpret_cast<void*>(hook_sound), &g_soundOn);
  static const uint8_t shot[] = {0x83, 0xec, 0x4c, 0x53, 0x8b, 0x5c, 0x24, 0x64};
  if (!detour(0x46a7a0, shot, sizeof shot, reinterpret_cast<void*>(hook_shot), &g_shotOn) || !patch_call(0x46aabc, 0x6b76d0, reinterpret_cast<void*>(hook_shot_sound))) return false;
  static const uint8_t down[] = {0x33, 0xd2, 0x83, 0xf8, 0x01};
  if (!detour(0x4f2950, down, sizeof down, reinterpret_cast<void*>(hook_down), &g_downOn)) return false;
  static const uint8_t noise[] = {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8};
  static const uint8_t ui[] = {0x83, 0xec, 0x14, 0x56, 0xd9, 0xe8};
  if (!detour(0x6b24e0, ui, sizeof ui, reinterpret_cast<void*>(hook_ui_sound), &g_uiSoundOn)) return false;
  if (!detour(0x6b23f0, noise, sizeof noise, reinterpret_cast<void*>(hook_noise), &g_noiseOn)) return false;
  // Holes further than 1500 from that same last camera are left out as well; player 1 may be further away from player 2 than that.
  static const float far_ = 1e9f;
  if (at<uint32_t>(0x4aec0b) == 0x8af7a4) {
    DWORD old;
    VirtualProtect(reinterpret_cast<void*>(0x4aec0b), 4, PAGE_EXECUTE_READWRITE, &old);
    at<uint32_t>(0x4aec0b) = uint32_t(uintptr_t(&far_));
    VirtualProtect(reinterpret_cast<void*>(0x4aec0b), 4, old, &old);
  }
  static const uint8_t zero[] = {0x33, 0xc0, 0xc3, 0xcc, 0xcc}, on[] = {0x83, 0xec, 0x0c, 0x53, 0x8b, 0x5c, 0x24, 0x14};
  static const uint8_t draw[] = {0x83, 0xec, 0x14, 0x53, 0x55, 0x56};
  static const uint8_t sight[] = {0x51, 0x53, 0x8b, 0x5c, 0x24, 0x0c};
  if (!detour(0x4ac700, sight, sizeof sight, reinterpret_cast<void*>(hook_out_of_sight), &g_fxOutOfSight)) return false;
  static void* unused;
  if (!detour(0x4a4740, draw, sizeof draw, reinterpret_cast<void*>(hook_effect_draw), &g_effectDraw) || !patch_call(0x6f6f33, 0x4a48d0, reinterpret_cast<void*>(hook_effect_job)) ||
      !patch_call(0x4a4628, 0x4a4240, reinterpret_cast<void*>(hook_one_effect)))
    return false;
  if (!patch_call(0x689b53, 0x68b040, reinterpret_cast<void*>(hook_script))) return false;
  if (!patch_call(0x638d15, 0x638770, reinterpret_cast<void*>(on_around))) return false;
  return detour(0x4b2500, zero, sizeof zero, reinterpret_cast<void*>(hook_effect_owner), &unused) && detour(0x4b2ae0, on, sizeof on, reinterpret_cast<void*>(hook_effect1), &g_effectOn1) &&
         detour(0x4b2be0, on, sizeof on, reinterpret_cast<void*>(hook_effect2), &g_effectOn2);
}
// Helpers in other threads still work on the half just made, with pointers into the client game: done before it is exchanged.
// 2 to 4 effects, 0x13 and 0x14 physics; 5 to 0xe are over with the picture (0x6dcec0) already.
// Which lights throw shadows is noted once for a picture (+0x13b130, 64 bits), made anew for each view, and asked again when the picture is drawn. With two views the answer
// was player 2's for both: where only they had the sun in sight (the moment of the fall in Leviathan), the shadows of player 1's view were drawn too, from a list left over
// from another picture, and the game crashed; the other way round player 1 lost their shadows. Now a view without the sun has empty lists, and the answer is that of both.
uint32_t g_lights[2];
void lights_keep(uintptr_t building) { memcpy(g_lights, reinterpret_cast<void*>(building + 0x13b130), sizeof g_lights); }
void lights_of_both(uintptr_t building, int first, int second) {
  auto* const now = reinterpret_cast<uint32_t*>(building + 0x13b130);
  const uintptr_t world = at<uintptr_t>(0x3bf392c), views = at<uintptr_t>(building + 0x144dd4);
  if (!world) return;
  const uint32_t sun = at<uint32_t>(world + 0xe8);
  if (sun < 64)
    for (int k = 0; k < 2; k++)
      if (!((k ? now : g_lights)[sun >> 5] >> (sun & 31) & 1))
        for (const int list : {0x5ad8, 0x5cd8}) at<int>(views + uintptr_t(k ? second : first) * 0x6d80 + list) = 0;  // how many are in the near and the far one
#ifdef WAWSS_TEST
  static int differ = 0;
  if (sun < 64 && ((now[sun >> 5] ^ g_lights[sun >> 5]) >> (sun & 31) & 1) && differ++ < 12) logf("only player %d has the sun in sight (light %u)", now[sun >> 5] >> (sun & 31) & 1 ? 2 : 1, sun);
#endif
  now[0] |= g_lights[0], now[1] |= g_lights[1];
}
#ifdef WAWSS_TEST
int g_busy[0x16];
#endif
void wait_helpers() {
#ifdef WAWSS_TEST
  for (const int kind : {5, 7, 8, 0xb, 0xc, 0xf, 0x10, 0x11, 0x12}) g_busy[kind] += at<int>(0x464898c + kind * 0x80) > 0;
#endif
  for (const int kind : {2, 3, 4, 0x13, 0x14, 6, 9, 0xa, 0xd, 0xe})  // 0xd (how much room a thing takes) came to its end only by luck: on large maps not
    reinterpret_cast<void (*)(int)>(0x71eca0)(kind);
}

// Things (guns, bodies, parts of the map) are made anew when they change, and the old one is given up while the picture is being made. With one picture nobody
// works with it any more then; with two the helpers may (they measure and move its bones): they come to their end first.
extern "C" void on_give_up() {
  static const DWORD mine = GetCurrentThreadId();
  if (g_viewsShown < 2 || GetCurrentThreadId() != mine) return;
  for (const int kind : {6, 9, 0xa, 0xd, 0xe, 0x12}) reinterpret_cast<void (*)(int)>(0x71eca0)(kind);
}
__attribute__((naked)) void hook_give_up() { __asm__("pushal; call _on_give_up; popal; pushl $0x6093c0; ret"); }  // 0x42d3d6, 0x59ea31, 0x501981, 0x665083: thing in esi
bool install_give_up() {
  for (const uintptr_t call : {0x42d3d6u, 0x59ea31u, 0x501981u, 0x665083u})
    if (!patch_call(call, 0x6093c0, reinterpret_cast<void*>(hook_give_up))) return false;
  return true;
}

#ifdef WAWSS_TEST
extern int g_oneView;
#endif
#ifdef WAWSS_TEST
double g_spent[4];  // ms: the server's messages, the view of player 1, of player 2, the copy of the picture
int g_sends = 0;
struct Spent {
  int k;
  LARGE_INTEGER a;
  explicit Spent(int k) : k(k) { QueryPerformanceCounter(&a); }
  ~Spent() {
    LARGE_INTEGER b, f;
    QueryPerformanceCounter(&b), QueryPerformanceFrequency(&f);
    g_spent[k] += double(b.QuadPart - a.QuadPart) * 1000 / double(f.QuadPart);
  }
};
void timed_send() {
  const Spent s(0);
  g_sends++;
  reinterpret_cast<void (*)()>(0x639bd0)();
}
#define SPENT(k) const Spent spent_##k(k)
#else
#define SPENT(k)
#endif
extern "C" int __cdecl on_draw(int time, int client, int a, int b, int c, int running) {
  static int pictures = 0;
  static DWORD since = 0;
  pictures++;
  if (GetTickCount() - since > 10000) {
    if (since) logf("%.0f pictures a second, %d view(s)", pictures * 1000.f / (GetTickCount() - since), g_views);
#ifdef WAWSS_TEST
    if (since) logf("time for each picture: messages %.2f ms (%d in all), view 1 %.2f, view 2 %.2f, copy %.2f", g_spent[0] / pictures, g_sends, g_spent[1] / pictures, g_spent[2] / pictures, g_spent[3] / pictures);
    memset(g_spent, 0, sizeof g_spent), g_sends = 0;
    logf("effects at once, most: %d of 1024%s", g_fxMost, g_fxAll ? " (all begun)" : ""), g_fxMost = 0;
    logf("helpers busy before player 2: 5:%d 7:%d 8:%d b:%d c:%d f:%d 10:%d 11:%d 12:%d", g_busy[5], g_busy[7], g_busy[8], g_busy[0xb], g_busy[0xc], g_busy[0xf], g_busy[0x10], g_busy[0x11], g_busy[0x12]);
#endif
    since = GetTickCount(), pictures = 0;
  }
  g_sheet = 0;
  g_pass = 0;
  score_board_when();
  share_frame();
  static bool placed = false;
  const bool split = g_views > 1;
  // In a pause the picture of who paused is enough once it fills the screen; without one, player 1's is always made (the world lives from it).
  const bool only1 = split && g_share >= 1, only2 = split && g_share <= 0 && menu_up() && own_there();
  g_both = split && !only1 && !only2;
#ifdef WAWSS_TEST
  if (g_oneView) g_both = false;
#endif
  g_viewsShown = g_views;
  struct Whole {  // menus are drawn next, over the whole screen
    ~Whole() {
      if (placed && (menu_up() || g_views < 2)) hud_place(-1), placed = g_views > 1;
    }
  } whole;
  // the game draws the menu of a pause here already and once more on top: seen double unless both are at the same place
  if (split) hud_place((only1 || only2) && menu_up() ? -1 : only2 ? 1 : 0), placed = true;
  if (only2) {
    take_snapshot();
    wait_helpers();
    notes_keep();
    own_in();
    own_looks();
    score_board_2();
    int r;
    {
      const OwnFov fov(1);
      r = call_draw_frame(time, client, a, b, c, running);
    }
    wait_helpers();
    notes_back();
    own_out();
    return r;
  }
  const uintptr_t building = at<uintptr_t>(0x3dcb498);
  const int first = building ? at<int>(building + 0x144dd0) : 0;
  int r;
  {
    const OwnFov fov(0);
    SPENT(1);
    r = call_draw_frame(time, client, a, b, c, running);
  }
  if (r && g_both && share_of(0) < (g_set.classic ? 0.49f : 0.1f)) at<int>(uintptr_t(first) * 0x6d80 + 0x58cc + at<uintptr_t>(building + 0x144dd4)) = 0;  // covered by player 2: no HUD of player 1 on top
  if (r && g_both) {
    lights_keep(building);
    camera_keep(0);
    reinterpret_cast<void (*)()>(0x6f56e0)();  // end of the first view's list: without it that half went on with the list of the other
    // each view begins its own list of flat things (HUD, texts), as 0x478d2a does it for the first
    const uintptr_t frame = at<uintptr_t>(0x3dcb498), list = at<uintptr_t>(0x3dcb4c4);
    at<int>(uintptr_t(at<int>(frame + 0x144dd0)) * 0x6d80 + 0x58cc + at<uintptr_t>(frame + 0x144dd4)) = at<int>(list) + at<int>(list + 4);
    g_sheet = 1;
    g_pass = 1;
    hud_place(1);
    if (g_second >= 0) {
      SPENT(3);
      take_snapshot();
    }
    const bool own = own_there();
    if (own) wait_helpers(), notes_keep(), own_in(), own_looks(), score_board_2();
    const int second = at<int>(at<uintptr_t>(0x3dcb498) + 0x144dd0);
    {
      const OwnFov fov(1);
      SPENT(2);
      call_draw_frame(time, client, a, b, c, running);
    }
    camera_keep(1), g_fxBoth = 1;
    if (at<int>(frame + 0x144dd0) > second && second > first) lights_of_both(frame, first, second);
    if (g_set.classic && share_of(1) < 0.49f && at<int>(frame + 0x144dd0) > second) at<int>(uintptr_t(second) * 0x6d80 + 0x58cc + at<uintptr_t>(frame + 0x144dd4)) = 0;  // as on the console, at once
    if (own) wait_helpers(), notes_back(), own_out();
    else if (g_second < 0) own_forget();
    g_sheet = 0;
    g_pass = 0;
  }
  return r;
}
__attribute__((naked)) void hook_draw() {  // 0x478d71, instead of 0x4621e0
  __asm__("pushl 20(%esp); pushl 20(%esp); pushl 20(%esp); pushl 20(%esp); pushl 20(%esp); pushl %eax; call _on_draw; addl $24, %esp; ret");
}

// ---- the second player on the server ----
// The game can take in up to four clients. Its own test clients (no network connection, address type 0) are still possible:
// connect, send the state of the game (nobody receives it), enter the world.
constexpr uintptr_t kClients = 0x2547090, kClientSize = 0x58d30;  // +0 state (2 connected, 3 loading, 4 in the world), +0x11108 last command
struct UserCmd { int time; uint8_t rest[0x34]; };  // 0x38
struct NetAdr { int type; uint8_t ip[4]; uint16_t port; uint8_t rest[14]; };
static_assert(sizeof(UserCmd) == 0x38 && sizeof(NetAdr) == 24);
uintptr_t client(int n) { return kClients + n * kClientSize; }

__attribute__((naked)) void enter_world(uintptr_t, const UserCmd*) {  // 0x62fc30: client in eax, command on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 20(%esp), %eax; pushl 24(%esp); movl $0x62fc30, %ecx; call *%ecx; addl $4, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
__attribute__((naked)) void client_think_(uintptr_t, const UserCmd*) {  // 0x630bf0: client in eax, command on the stack
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 20(%esp), %eax; pushl 24(%esp); movl $0x630bf0, %ecx; call *%ecx; addl $4, %esp; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
__attribute__((naked)) void tokenize(const char*) {  // 0x594d50: text in ecx
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 20(%esp), %ecx; movl $0x594d50, %eax; call *%eax; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
void untokenize() {
  int& n = at<int>(0x1f52938);
  at<int>(0x1f44518) -= at<int>(0x1f5297c + n * 4);
  at<int>(0x1f4451c) -= at<int>(0x1f444f8 + n * 4);
  n--;
}
bool g_p2New = false;  // player 2 begins anew
int g_hadGun = 0;      // the gun they had before that
int g_second = -1;  // the client number of player 2
#include "ask.h"
bool g_joinSoon = false;
uintptr_t player_state(int n) { return at<uintptr_t>(0x23d4ae8) + n * at<int>(0x23d4aec); }  // +4 kind of movement, +0x20 place
// The scripts begin a match when as many players are there as they expect, and count only who is connected already. Player 2 comes a moment later and
// missed what is done for everybody at the start of round 1 (their points for repaired barriers, for example): a few seconds longer, then.
bool second_awaited();
// Steps, groans, blows: sounds and effects of the world come from what the server tells player 1's client game, and that was only what is around
// player 1. It is told of what is around player 2, too.
struct Around { int n, of[0x400]; };
extern "C" void __cdecl on_around(const float* eye, int who, Around* list) {  // 0x638d15, instead of 0x638770
  const auto collect = reinterpret_cast<void (*)(const float*, int, Around*)>(0x638770);
  collect(eye, who, list);
  if (who != 0 || g_second < 0 || !at<uintptr_t>(0x23d4ae8)) return;
  const uintptr_t ps = player_state(g_second);
  const float other[3] = {at<float>(ps + 0x20), at<float>(ps + 0x24), at<float>(ps + 0x28) + at<float>(ps + 0x134)};
  static Around more, both;
  more.n = both.n = 0;
  collect(other, who, &more);
  int a = 0, b = 0;
  while ((a < list->n || b < more.n) && both.n < 0x3f0) {  // in order of their numbers, each once
    const int x = a < list->n ? list->of[a] : 0x7fffffff, y = b < more.n ? more.of[b] : 0x7fffffff;
    both.of[both.n++] = x < y ? x : y;
    a += x <= y, b += y <= x;
  }
  list->n = both.n;
  memcpy(list->of, both.of, size_t(both.n) * 4);
}
extern "C" { void* g_expectedOn = nullptr; }
extern "C" int on_expected() { return second_awaited(); }
__attribute__((naked)) void hook_expected() {  // 0x52e910, getnumexpectedplayers: 0x69a610 gives a number to the script
  __asm__("call _on_expected; testl %eax, %eax; jz 1f; pushl $2; xorl %eax, %eax; movl $0x69a610, %ecx; call *%ecx; addl $4, %esp; ret; 1: jmp *_g_expectedOn");
}
#ifdef WAWSS_TEST
int g_fakeDead = 0;  // "!dead 2": as if player 2 had bled out
#endif
int kind_of(int player) {
#ifdef WAWSS_TEST
  if (g_fakeDead == player + 1) return 4;
#endif
  if (!at<uintptr_t>(0x23d4ae8) || g_second < 0) return 0;
  const int n = player ? g_second : 0, kind = at<int>(player_state(n) + 4);
  // who has bled out watches the other: their state is a copy of that player's, together with the number (+0xf8)
  return kind != 5 && at<int>(player_state(n) + 0xf8) != n ? 4 : kind;
}
// The place of a player keeps the last 128 messages of the mission before. Read again at the start of the next one, they brought its fog and colours along: Their Land, Their Blood lay in
// the brown water of the river at the end of Vendetta.
int g_saidBefore = 0;
bool join() {
  const int most = at<int>(at<uintptr_t>(0x23d5c30) + 0x10);
  logf("join: %d clients possible, server state %d, client 0 state %d", most, at<int>(0x234fc08), at<int>(client(0)));
  char text[600];
  snprintf(text, sizeof text, "connect \"\\protocol\\62\\challenge\\0\\qport\\4242\\rate\\25000\\snaps\\20\\name\\Player 2\"");
  tokenize(text);
  NetAdr a{};
  a.port = 4242;
  int said[4] = {};
  for (int i = 1; i < most && i < 4; i++) said[i] = at<int>(client(i) + 0x443c * 4);
  reinterpret_cast<void (*)(NetAdr)>(0x62e3a0)(a);
  untokenize();
  for (int i = 1; i < most && i < 4; i++)
    if (at<int>(client(i)) == 2) {
      logf("player 2 is client %d, messages so far %d, now %d", i, said[i], at<int>(client(i) + 0x443c * 4));
      g_saidBefore = at<int>(client(i) + 0x443c * 4) >= said[i] ? said[i] : 0;
      at<int>(client(i) + 0x52bfc) = 1;  // a test client: without it the statistics of the profile would have to be there
      reinterpret_cast<void (*)(uintptr_t)>(0x62f500)(client(i));
      at<int>(client(i) + 0x52bfc) = 0;  // from here a normal one, so that the messages for the HUD come
      logf("loading: state %d", at<int>(client(i)));
      UserCmd c{};
      c.time = at<int>(0x2547084);
      enter_world(client(i), &c);
      logf("in the world: state %d", at<int>(client(i)));
      g_second = i;
      g_p2New = true;
      g_told.clear();
      return true;
    }
  return logf("nobody was let in"), false;
}
// ---- what player 2 does: controller 2 becomes commands like those of player 1 ----
enum : int { kFire = 1, kSprint = 2, kMelee = 4, kReload = 0x10, kUse = 0x20, kProne = 0x100, kCrouch = 0x200, kJump = 0x400, kAim = 0x800, kBreath = 0x2000, kFrag = 0x4000, kSpecial = 0x8000, kThrow = 0x400000 };
struct Player2 {
  float pitch, yaw;  // sent angles; the view is these plus those of the server (+0x7c)
  int weapon, stance, received;
  WORD before;
  DWORD last, crouchDown;
  bool crouched;  // before B went down
  bool sprint;
} g_p2{};
#ifdef WAWSS_TEST
float p2_yaw() { return g_p2.yaw; }
#endif
#ifdef WAWSS_TEST
XPad g_fake2{};
DWORD g_fake2Until = 0;
#endif
XPad second_pad() {
  XPad p{};
#ifdef WAWSS_TEST
  if (GetTickCount() < g_fake2Until) return g_fake2;
#endif
  return p = g_pads[1].now;
}
int to_short(float a) { return int(a * (65536.f / 360.f)) & 0xffff; }
void server_messages(uintptr_t cl) {  // to player 2: "a N" takes weapon N in hand; the others are for the HUD
  const int newest = at<int>(cl + 0x443c * 4);
  if (newest - g_p2.received > 127 || newest < g_p2.received) g_p2.received = newest > 127 ? newest - 127 : 0;
  while (g_p2.received < newest) {
    auto text = reinterpret_cast<const char*>(cl + 0x33c * 4 + (++g_p2.received & 0x7f) * 0x208);
#ifdef WAWSS_TEST
    logf("to player 2: %.120s", text);
#endif
    int n = 0;
    if (sscanf(text, "a %d", &n) == 1) g_p2.weapon = n;
    ask_note(text);
    if (text[0] == 'v' && text[1] == ' ') told_message(text + 2);
    if (text[0] == 'd' && text[1] == ' ') look_message(text + 2);
    if (text[0] == '9' && text[1] == ' ') word_look(text + 2);
    // Not "X", the speed of time (slow when a mission fails): it is one for the whole game and player 1's picture sees to it. Player 2's did it again after a checkpoint, and the game stayed slow.
    if (text[0] && strchr("(){}|A0UWO4", text[0]) && (text[1] == ' ' || !text[1])) sight_message(text);
  }
  at<int>(cl + 0x443d * 4) = newest;  // all received
}
void next_weapon(uintptr_t ps);
uintptr_t weapon_def(int w) { return w > 0 && w <= at<int>(0x46de3bc) ? at<uintptr_t>(0x8f6770 + w * 4) : 0; }
bool owns(uintptr_t ps, int w) { return w > 0 && w < 128 && (at<uint32_t>(ps + 0x7fc + (w >> 5) * 4) >> (w & 31) & 1); }
int clip_of(uintptr_t ps, int w) { return at<int>(ps + 0x5fc + at<int>(weapon_def(w) + 0x3fc) * 4); }
int rounds(uintptr_t ps, int w) { return clip_of(ps, w) + at<int>(ps + 0x17c + at<int>(weapon_def(w) + 0x3f4) * 4); }
int g_lastGun = 0, g_slotGun = 0;  // what player 2 had before an item of the D-pad, and that item
bool real_gun(uintptr_t ps, int w) { return owns(ps, w) && weapon_def(w) && at<int>(weapon_def(w) + 0x154) == 0; }  // the numbers mean something else in every map
void action_slot(uintptr_t ps, int n) {  // D-pad, as 0x46a400: +0x8ec what lies there (1 a weapon, 2 the second mode of the gun), +0x8fc which one
  const int kind = at<int>(ps + 0x8ec + n * 4), what = at<int>(ps + 0x8fc + n * 4), now = g_p2.weapon ? g_p2.weapon : at<int>(ps + 0x104);
  if (kind == 1 && what == now) {
    if (real_gun(ps, g_lastGun)) g_p2.weapon = g_lastGun;
    else next_weapon(ps);
  } else if (kind == 1 && owns(ps, what)) {
    if (now != g_slotGun || !owns(ps, g_lastGun)) g_lastGun = now;  // from one item to another: the gun before both
    g_slotGun = g_p2.weapon = what;
  } else if (kind == 2 && weapon_def(now)) {
    if (const int other = at<int>(weapon_def(now) + 0x63c); weapon_def(other)) g_p2.weapon = other;
  }
}
bool reload_beside_downed(int player) {
  if (g_second < 0 || !at<uintptr_t>(0x23d4ae8)) return false;
  const int other = kind_of(1 - player);
  if (other != 6 && other != 7) return false;
  const uintptr_t me = player_state(player ? g_second : 0), they = player_state(player ? 0 : g_second), def = weapon_def(at<int>(me + 0x104));
  float d = 0;
  for (int i = 0; i < 3; i++) d += (at<float>(me + 0x20 + i * 4) - at<float>(they + 0x20 + i * 4)) * (at<float>(me + 0x20 + i * 4) - at<float>(they + 0x20 + i * 4));
  return d < 110 * 110 && def && at<int>(me + 0x5fc + at<int>(def + 0x3fc) * 4) < at<int>(def + 0x408) && at<int>(me + 0x17c + at<int>(def + 0x3f4) * 4) > 0;
}
void weapon_check(uintptr_t ps, bool fire) {  // gone or empty: another one, as the game does for player 1 (0x469f20)
  // Only one that was shot empty, or that is to shoot now, is put away: maps give hands without ammo for a scene (falling in Leviathan). Kept in any case with
  // unlimited ammo (+0x41c) or cancelAutoHolsterWhenEmpty (+0x5fc), and one with a detonator (+0x6ac, as in 0x41efb0): the last satchel charge is still to be set off.
  static int loaded = 0;
  if (weapon_def(g_p2.weapon) && rounds(ps, g_p2.weapon) > 0) loaded = g_p2.weapon;
  const int w = g_p2.weapon;
  static DWORD since = 0;
  const bool second = weapon_def(w) && at<int>(weapon_def(w) + 0x154) == 3;  // a second mode is not in the bag itself
  if (!w || (!owns(ps, w) && !second)) {
    if (!w) return;
    if (!since) since = GetTickCount();
    if (GetTickCount() - since < 250) return;
    if (real_gun(ps, g_lastGun)) g_p2.weapon = g_lastGun;
    else next_weapon(ps);
  } else if (rounds(ps, w) == 0 && (fire || loaded == w) && !at<int>(weapon_def(w) + 0x41c) && !at<int>(weapon_def(w) + 0x5fc) && !at<int>(weapon_def(w) + 0x6ac) && at<int>(ps + 0x104) == w) {
    if (!since) since = GetTickCount();
    if (GetTickCount() - since < 600) return;
    const int before = w;
    // An item of the D-pad that is used up (the radio of Little Resistance): back to the gun from before, not to the next one in the bag, which was the pistol.
    const bool back = w == g_slotGun && g_lastGun != w && real_gun(ps, g_lastGun) && rounds(ps, g_lastGun) > 0;
    if (back) g_p2.weapon = g_lastGun;
    for (int i = 0; i < 8 && !back; i++) {
      next_weapon(ps);
      if (g_p2.weapon == before || rounds(ps, g_p2.weapon) > 0) break;
    }
  }
  since = 0;
}
void next_weapon(uintptr_t ps) {  // Y: the next real gun in the bag (+0x154 of a weapon: 0 gun, 1 grenade, 2 item, 3 second mode)
  const int most = at<int>(0x46de3bc), now = g_p2.weapon ? g_p2.weapon : at<int>(ps + 0x104);
  if (most < 1 || most > 128) return;
  for (int i = 1; i < most; i++) {
    const int w = (now - 1 + i) % most + 1;
    const uintptr_t def = at<uintptr_t>(0x8f6770 + w * 4);
    if ((at<uint32_t>(ps + 0x7fc + (w >> 5) * 4) >> (w & 31) & 1) && def && at<int>(def + 0x154) == 0) return void(g_p2.weapon = w);
  }
}
struct AimIn { float dt, pitch, pitchStick, pitchMost, yaw, yawStick, yawMost, forward, right; int buttons, client; uintptr_t ps; };
struct AimOut { float pitch, yaw, chargeYaw; uint8_t chargeDistance; };
static_assert(sizeof(AimIn) == 0x30);
__attribute__((naked)) void aim_(const AimIn*, AimOut*) {  // 0x4036c0: input in esi, output in edi
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 20(%esp), %esi; movl 24(%esp), %edi; movl $0x4036c0, %eax; call *%eax; popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
// Aim assist as on the PS3. The PC version has the same settings with the same values, but its code for "auto aim" (the sight goes to an enemy near it at the moment one takes aim) only clears
// its notes (0x402e60). The rules, read from the program of the PS3 version and written anew: tried once each time one takes aim, not while reloading; the nearest enemy within the area
// of the auto aim and within the range the weapon has for it; from then on the way to them shrinks at the rate aim_autoaim_lerp (40 per second) beside what the stick does; the place of
// the enemy is followed until the gun is up. Notes of the game from 0x8e8690 on: +0xe00 whom, +0xe04 tried, +0xe05 at work, +0xe08/+0xe10 the way so far, +0xe0c/+0xe14 where to,
// +0xe18 goes on without the enemy, +0xe19 found one. Enemies at +0xfc, 0x34 bytes each: number, box on the screen, place (+0x14), square of the distance (+0x2c); +0xdfc how many.
constexpr uintptr_t kAimNotes = 0x8e8690;
float setting_of(uintptr_t place) { const uintptr_t v = at<uintptr_t>(place); return v ? at<float>(v + 0x10) : 0; }
float nearer(float to, float from, float share) {  // angles; as 0x3d4b68 of the PS3
  const float way = remainderf(to - from, 360);
  return share >= 1 ? from + way : from + way * share;
}
bool pad_pressed(int player) {  // player 1 may take aim with the mouse while a controller lies beside it: then nothing pulls
  if (player) return true;
  XPad p = g_pads[0].now;
#ifdef WAWSS_TEST
  if (GetTickCount() < g_fakeUntil) p = g_fake;
#endif
  return p.buttons || p.lt > 30 || p.rt > 30;
}
// The area of the auto aim is measured on the screen: with a wide angle of view it took in more than on the console (at 80 degrees a third; the places of the enemies are worked out with the height of the whole picture, side by side, too), and somebody close, whose legs were in the
// middle, pulled the sight up to the chest by as much as 22 degrees. So the area covers the console's angle at most, and the pull is short: it helps, the player
// aims.
// The console's speed (40 per second: most of the way in 40 ms) felt like a jerk in play; 14, 11, 9 and 5 were tried as well, and none was wanted:
// 0, no pull at all. What stays of the aim assist is the slower turning near an enemy.
constexpr float kConsoleTan = 0.478f, kPullUp = 6.8f, kPullSide = 9.1f, kPullRate = 0.f;  // 0.478: 65 degrees
extern "C" void auto_aim(const AimIn* in, AimOut* out) {
  uint8_t* const n = &at<uint8_t>(kAimNotes);
  const auto f = [n](int o) -> float& { return *reinterpret_cast<float*>(n + o); };
  const auto i = [n](int o) -> int& { return *reinterpret_cast<int*>(n + o); };
  const auto stop = [&] { i(0xe00) = 0x3ff, n[0xe05] = n[0xe18] = n[0xe19] = 0, f(0xe08) = f(0xe0c) = f(0xe10) = f(0xe14) = 0; };
  const int player = g_inP2;
  const uintptr_t on = at<uintptr_t>(0x8e9a40);
  const int weapon = reinterpret_cast<int (*)(uintptr_t, int)>(0x46bf90)(in->ps, in->client);
  if (kPullRate <= 0 || !on || !at<uint8_t>(on + 0x10) || g_views < 2 || !g_pads[player].on || !(in->buttons & kAim) || weapon <= 0) return stop(), void(n[0xe04] = 0);
  const auto enemy = [n](int k) { return reinterpret_cast<float*>(n + 0xfc + k * 0x34); };
  const int many = i(0xdfc) > 64 ? 64 : i(0xdfc);
  static float short_[2][2];  // what is left out of the way, up and sideways
  float* const left = short_[player & 1];
  const auto look_at = [&](const float* e) {
    const float x = e[5] - f(0x24), y = e[6] - f(0x28), z = e[7] - f(0x2c);
    f(0xe0c) = -atan2f(z, sqrtf(x * x + y * y)) * 57.29578f - left[0], f(0xe14) = atan2f(y, x) * 57.29578f - left[1];
  };
  const int state = at<int>(in->ps + 0x108);
#ifdef WAWSS_TEST
  static DWORD waits[2];
  if (n[0xe04]) waits[player] = 0;
  else if (state >= 7 && state <= 11 && !waits[player]) waits[player] = GetTickCount();
  if (!n[0xe04] && waits[player] && (state < 7 || state > 11)) logf("player %d: waited %d ms for the reload", player + 1, int(GetTickCount() - waits[player]));
#endif
  if (!n[0xe04] && (state < 7 || state > 11)) {  // while reloading it waits
    n[0xe04] = 1;
    const float tan = g_hipTan[player & 1], part = tan > kConsoleTan ? kConsoleTan / tan : 1.f, w = f(0xc) * part, h = f(0x10) * part, range = at<float>(at<uintptr_t>(0x8f6770 + uintptr_t(weapon) * 4) + 0x4e8);
    for (int k = 0; pad_pressed(player) && k < many && !n[0xe05]; k++) {
      const float* const e = enemy(k);
      if (e[11] > range * range || w < e[1] || e[3] < -w || h < e[2] || e[4] < -h) continue;
      stop();
      i(0xe00) = *reinterpret_cast<const int*>(e), f(0xe08) = f(0x30), f(0xe10) = f(0x34), n[0xe05] = n[0xe18] = n[0xe19] = 1;
      left[0] = left[1] = 0;
      look_at(e);
      const float up = remainderf(f(0xe0c) - f(0xe08), 360), side = remainderf(f(0xe14) - f(0xe10), 360);
      left[0] = up - fmaxf(-kPullUp, fminf(kPullUp, up)), left[1] = side - fmaxf(-kPullSide, fminf(kPullSide, side));
      look_at(e);
    }
#ifdef WAWSS_TEST
    logf("player %d takes aim: %d enemies on the screen, area %.3f %.3f, range %.0f, to %d, way %.2f %.2f", player + 1, many, double(w), double(h), double(range), i(0xe00), n[0xe05] ? double(remainderf(f(0xe0c) - f(0xe08), 360)) : 0., n[0xe05] ? double(remainderf(f(0xe14) - f(0xe10), 360)) : 0.);
    if (many > 0 && !n[0xe05]) logf("missed: nearest %.0f away, box %.3f %.3f to %.3f %.3f, pad %d", double(sqrtf(enemy(0)[11])), double(enemy(0)[1]), double(enemy(0)[2]), double(enemy(0)[3]), double(enemy(0)[4]), pad_pressed(player));
#endif
  }
  if (!n[0xe05]) return;
  if (!(at<int>(in->ps + 0xcc) & 0x300) && f(0x68) < 1)
    for (int k = 0; k < many; k++)
      if (*reinterpret_cast<const int*>(enemy(k)) == i(0xe00)) { look_at(enemy(k)); break; }
  const float share = fminf(setting_of(0x8e94d0), kPullRate) * in->dt, pitch = nearer(f(0xe0c), f(0xe08), share), yaw = nearer(f(0xe14), f(0xe10), share);
  const float dp = pitch - f(0xe08), dy = yaw - f(0xe10);
  f(0xe08) = pitch, f(0xe10) = yaw, out->pitch += dp, out->yaw += dy;
#ifdef WAWSS_TEST
  static int told[2];
  static DWORD since[2];
  if (fabsf(dp) + fabsf(dy) > 0.02f && told[player] != 1) told[player] = 1, since[player] = GetTickCount();
  if (fabsf(dp) + fabsf(dy) <= 0.02f && told[player] == 1) told[player] = 0, logf("player %d: sight there after %d ms", player + 1, int(GetTickCount() - since[player]));
#endif
  if (fabsf(dp) < 0.001f && fabsf(dy) <= 0.001f && at<float>(in->ps + 0x110) == 0) stop();
}
__attribute__((naked)) void hook_auto_aim() {  // 0x40372e, instead of 0x402e60: input in eax, output in edi
  __asm__("pushal; pushl %edi; pushl %eax; call _auto_aim; addl $8, %esp; popal; ret");
}
// The areas around the middle in which an enemy counts are measured against the size of the picture, which the game notes once at the start (+0x74, +0x78). On the PS3 it is noted anew
// for each picture: that of the player's own half. Here player 1's areas were half as wide as they should be in the classic view, player 2's of yet another size, and both changed with
// the size of the HUD. Units of 480 for the height, as there.
extern "C" void aim_sizes() {
  if (g_views < 2) return;
  const Box b = box_of(g_inP2, at<int>(0x3bed830), at<int>(0x3bed834));
  if (b.w <= 0 || b.h <= 0) return;
  at<float>(kAimNotes + 0x74) = at<float>(0x957318) * 480 * float(b.w) / float(b.h), at<float>(kAimNotes + 0x78) = at<float>(0x95731c) * 480;
}
__attribute__((naked)) void hook_aim_sizes() { __asm__("pushal; call _aim_sizes; popal; pushl $0x401100; ret"); }  // 0x4036e0: input in eax
// The dead zone of the sticks: the PC version has 0.2 (the Xbox's), the PS3 version 0.15; round, not each direction by itself.
float dead_zone(int player) { return is_ps(g_pads[player]) ? 0.15f : 0.2f; }
void round_stick(int x, int y, float dead, float* ox, float* oy) {  // as 0x5f90a0, for player 2
  const float fx = float(x) / 32767, fy = float(y) / 32767, l = sqrtf(fx * fx + fy * fy);
  if (l <= dead) return void(*ox = *oy = 0);
  const float k = (l > 0.99f ? 1 : (l - dead) / (0.99f - dead)) / l;
  *ox = fx * k, *oy = fy * k;
}
void aim_apply(int player) {  // aim assist as this player wants it. Following a target is off in the PC version, on the console it is on.
  for (const uintptr_t a : {0x8e9a48u, 0x8e9a20u, 0x8e9a40u})  // aim_lockon_enabled, aim_slowdown_enabled, aim_autoaim_enabled
    if (const uintptr_t v = at<uintptr_t>(a)) at<uint8_t>(v + 0x10) = g_set.aim[player];
  if (const uintptr_t v = at<uintptr_t>(0x229918c); v && !player && g_pads[0].on) at<float>(v + 0x10) = dead_zone(0);
}
UserCmd p2_command(uintptr_t ps, int time) {
  UserCmd c{};
  c.time = time;
  XPad p = g_menuOf2 || menu_up() ? XPad{} : second_pad();
  if (!menu_up()) not_from_menu(1, p);
  const DWORD now = GetTickCount();
  const int ms = at<int>(0x48ae4e0);  // of this picture, as for player 1
  const float dt = ms > 0 && ms < 200 ? float(ms) / 1000 : 0.f;
  float lx, ly, rx, ry;
  round_stick(p.lx, p.ly, dead_zone(1), &lx, &ly), round_stick(p.rx, p.ry, dead_zone(1), &rx, &ry);
  const float base = at<float>(ps + 0x7c);
  const WORD pressed = p.buttons & ~g_p2.before;
  g_p2.before = p.buttons;
  g_scores2 = (p.buttons & X_BACK) != 0;
  int b = 0;
  if (p.rt > 60) b |= kFire;
  if (p.lt > 60) b |= kAim | kThrow;  // a satchel charge is thrown with this one (and set off with the other)
  if (const int u = use_button(1, p.buttons & 0x4000)) b |= u == 2 ? kReload : kUse;
  if (p.buttons & 0x0080) b |= kMelee;
  if (p.buttons & 0x0200) b |= kFrag;
  if (p.buttons & 0x0100) b |= kSpecial;
  // B as the game does it for player 1 (0x63d2b0, 0x63d300): down it is a crouch, also from lying; held, lying; let go again after a crouch, standing.
  if (pressed & 0x2000) g_p2.crouchDown = now, g_p2.crouched = g_p2.stance == kCrouch, g_p2.stance = kCrouch;
  if (!(p.buttons & 0x2000) && g_p2.crouchDown) {
    if (g_p2.crouched && g_p2.stance == kCrouch) g_p2.stance = 0;
    g_p2.crouchDown = 0;
  }
  if ((p.buttons & 0x2000) && g_p2.crouchDown && now - g_p2.crouchDown > 350) g_p2.stance = kProne, g_p2.crouchDown = 0;
  if (pressed & 0x1000) {  // A: stand up first, then jump
    if (g_p2.stance) g_p2.stance = 0;
    else b |= kJump;
  }
  if (pressed & 0x8000) next_weapon(ps);
  for (int i = 0; i < 4; i++) {
    static const WORD dirs[4] = {X_UP, X_DOWN, X_LEFT, X_RIGHT};
    if (pressed & dirs[i]) action_slot(ps, i);
  }
  weapon_check(ps, (b & kFire) != 0);
  // A sprint that has ended (tired, a jump, a shot) begins again only after the button was let go (+0x880 waits for that). Here it stays down for as long as the stick is
  // forward, so that a new press did nothing: it is let go when the sprint is over, and for a moment before a new one.
  static DWORD sprintAt = 0;
  // Through a scope the same button holds the breath. The game wants both signals then (as "+breath_sprint" gives them): the sprint alone ends the aiming.
  const int gun = at<int>(ps + 0x104);
  const uintptr_t kind = gun > 0 ? at<uintptr_t>(0x8f6770 + uintptr_t(gun) * 4) : 0;
  const bool scope = p.lt > 60 && at<float>(ps + 0x110) > 0 && kind && at<int>(kind + 0x524);
  if (p.lt > 60) g_p2.sprint = false;  // aiming ends it (aiming_ends_sprint); else it began again and again
  else if (pressed & 0x0040) g_p2.sprint = true, sprintAt = now;
  if (scope && (p.buttons & 0x0040)) b |= kBreath | kSprint;
  const bool over = at<int>(ps + 0x880) != 0;
  if (ly < 0.5f || (over && now - sprintAt > 300)) g_p2.sprint = false;
  if (g_p2.sprint && !over) b |= kSprint;
  if (g_p2.sprint) g_p2.stance = 0;
  const float speed = 0.2f + 0.2f * float(g_set.sens[1]), up = g_set.invert[1] ? 1.f : -1.f;
  AimOut out{};
  const uintptr_t sens = at<uintptr_t>(0x305840c);
  if (own_there() && g_ownReady && sens) {  // the game's own turning and aim assist for a stick (0x4036c0), with what player 2 sees
    AimIn in{dt, g_p2.pitch, up * ry, g_p2Most[0], g_p2.yaw, -rx, g_p2Most[1], ly, lx, b | g_p2.stance, 0, 0x351df50};
    const float was = at<float>(sens + 0x10);
    at<float>(sens + 0x10) = speed;
    own_in();
    aim_apply(1);
    aim_(&in, &out);
    aim_apply(0);
    own_out();
    at<float>(sens + 0x10) = was;
    g_p2.pitch = out.pitch, g_p2.yaw = out.yaw;
  } else {
    g_p2.yaw -= rx * fabsf(rx) * 200 * speed * dt;
    g_p2.pitch += up * ry * fabsf(ry) * 120 * speed * dt;
  }
  // How far up and down one can look is kept by the game itself (it moves its part, +0x7c). A limit here as well worked against a scene that holds the view: after the
  // fall in Leviathan player 2 looked elsewhere.
  auto bytes = reinterpret_cast<uint8_t*>(&c);
  auto words = reinterpret_cast<uint16_t*>(&c);
  auto ints = reinterpret_cast<int*>(&c);
  ints[1] = b | g_p2.stance;
  memcpy(&ints[10], &out.chargeYaw, 4), bytes[0x2c] = out.chargeDistance;  // the jump of a knife thrust
  ints[2] = to_short(g_p2.pitch), ints[3] = to_short(g_p2.yaw);
  // Back at a checkpoint that was saved while a scene had the guns put away: nothing is in the hand, and it stayed empty for player 2.
  if (!g_p2.weapon && !at<int>(ps + 0x104) && g_hadGun) {
    if (real_gun(ps, g_hadGun)) g_p2.weapon = g_hadGun;
    else next_weapon(ps);
    if (g_p2.weapon) logf("player 2 takes gun %d again", g_p2.weapon);
  }
  bytes[0x14] = uint8_t(g_p2.weapon ? g_p2.weapon : at<int>(ps + 0x104));
  bytes[0x15] = uint8_t(at<int>(ps + 0xfc));
  bytes[0x16] = uint8_t(int8_t(ly * 127)), bytes[0x17] = uint8_t(int8_t(lx * 127));
  // where the gun points: it moves a little beside the view
  const float view[2] = {g_p2.pitch + base, g_p2.yaw + at<float>(ps + 0x80)};
  const auto near_view = [&](int i) {
    const float off = remainderf(g_p2Gun[i] - view[i], 360);
    return g_p2GunKnown && fabsf(off) < 20 ? view[i] + off : view[i];
  };
  words[0x0e] = uint16_t(to_short(near_view(0))), words[0x0f] = uint16_t(to_short(near_view(1)));
  return c;
}

#ifdef WAWSS_TEST
bool g_noLineGuard = false;
void many_lines(int n, bool guard) {  // "!lines N 0/1": N messages without a line break, as the script of UGX Cabin sends them
  g_noLineGuard = !guard;
  while (n-- > 0) reinterpret_cast<void (*)(int, const char*, ...)>(0x59a2c0)(0x17, "%s", "RandomInt parm: 0  ");
  logf("lines: in the line now %d", at<int>(0x94cba0));
  g_noLineGuard = false;
}
#endif
#ifdef WAWSS_TEST
extern "C" void on_answer() {  // what the server hears from menus
  const int n = at<int>(0x1f52938);
  char** const v = at<char**>(0x1f5299c + n * 4);
  std::string s;
  for (int k = 0; k < at<int>(0x1f5297c + n * 4) && k < 8; k++) s += std::string(v[k]) + " ";
  logf("menu answer at the server: %s", s.c_str());
}
__attribute__((naked)) void hook_answer() { __asm__("pushal; call _on_answer; popal; pushl $0x4f4a50; ret"); }
bool g_strong = false;  // "!strong": nobody dies, the ammo does not run out
void nuke() {  // "!nuke": everything that is not a player and can be hurt dies, as by player 1
  if (!at<uintptr_t>(0x23d4ae8) || g_second < 0) return;
  const uintptr_t base = at<uintptr_t>(0x23d4ad8);
  const int size = at<int>(0x23d4adc);
  int n = 0;
  static const float up[3] = {0, 0, 1};
  for (int i = 4; i < 1024; i++) {
    const uintptr_t e = base + uintptr_t(i) * size;
    const int health = at<int>(e + 0x1c8);
    if (!at<uint8_t>(e + 0x19b) || health <= 0 || health > 50000) continue;
    if (static int told = 0; told++ < 8) logf("target %d: health %d, client %x, next %x %x %x", i, health, at<int>(e + 0x180), at<int>(e + 0x184), at<int>(e + 0x188), at<int>(e + 0x18c));
    reinterpret_cast<void (*)(uintptr_t, uintptr_t, uintptr_t, const float*, const float*, int, int, int, int, int, int, int)>(0x4f5d70)(e, base, base, up, &at<float>(e + 0x160), 100000, 0, 0, -1, 2, 0, 0), n++;  // as the script function dodamage (0x51c8d0)
  }
  logf("nuke: %d", n);
}
void hurt_second(int points) {  // "!hurt2 500": player 2 is hit by a rifle bullet (2; by 0, unknown, the script lets nobody go down, they die)
  if (!at<uintptr_t>(0x23d4ae8) || g_second < 0) return;
  const uintptr_t base = at<uintptr_t>(0x23d4ad8), e = base + uintptr_t(g_second) * at<int>(0x23d4adc);
  static const float up[3] = {0, 0, 1};
  reinterpret_cast<void (*)(uintptr_t, uintptr_t, uintptr_t, const float*, const float*, int, int, int, int, int, int, int)>(0x4f5d70)(e, base + 0x3fe * at<int>(0x23d4adc), base + 0x3fe * at<int>(0x23d4adc), up, &at<float>(e + 0x160), points, 0, 2, -1, 2, 0, 0);
}
void strong_frame() {
  if (!g_strong || !at<uintptr_t>(0x23d4ae8) || g_second < 0) return;
  static int offset = 0x1c8;
  for (int k = 0; k < 2; k++) {
    const int n = k ? g_second : 0;
    const uintptr_t ps = player_state(n), e = at<uintptr_t>(0x23d4ad8) + uintptr_t(n) * at<int>(0x23d4adc);
    if (!offset) {  // the health of the entity: 100 for both, beside a second 100
      const uintptr_t e1 = at<uintptr_t>(0x23d4ad8) + uintptr_t(g_second) * at<int>(0x23d4adc);
      char t[300] = "";
      for (int o = 0x118; o < at<int>(0x23d4adc); o += 4)
        if (at<int>(e + o) == 100 && at<int>(e1 + o) == 100) snprintf(t + strlen(t), sizeof t - strlen(t), " %x", o), offset = offset ? offset : o;
      logf("health of an entity at%s", t);
      if (!offset) return;
    }
    if (g_strong1 && k) {
      if (g_weakNow) g_weakNow = false, at<int>(e + offset) = at<int>(e + offset + 4) = 100;
      break;
    }
    if (at<int>(ps + 4) <= 1) at<int>(e + offset) = at<int>(e + offset + 4) = 100000;
    if (const int w = at<int>(ps + 0x104); !g_strong1 && weapon_def(w)) at<int>(ps + 0x17c + at<int>(weapon_def(w) + 0x3f4) * 4) = 60;
  }
}
void go_near(int player) {  // "!near 2": player 2 beside player 1, looking down at them
  if (g_second < 0 || at<int>(0x305842c) != 10) return logf("no match");
  const uintptr_t me = player_state(player == 2 ? g_second : 0), other = player_state(player == 2 ? 0 : g_second);
  const float x = at<float>(other + 0x20), y = at<float>(other + 0x24), z = at<float>(other + 0x28);
  go_to(player, x - 34, y, z + 2, 0);
  if (player == 2) g_p2.pitch = 45 - at<float>(me + 0x7c);
  else at<float>(0x307d6d0) = 45 - at<float>(me + 0x7c);
  logf("player %d beside the other, kinds %d %d", player, at<int>(player_state(0) + 4), at<int>(player_state(g_second) + 4));
}
void give(int player, const char* name) {  // "!give 2 kar98k"
  if (!at<uintptr_t>(0x23d4ae8) || (player == 2 && g_second < 0)) return logf("no match");
  const uintptr_t ps = player_state(player == 2 ? g_second : 0);
  char all[1500] = "";
  for (int w = 1; w <= at<int>(0x46de3bc) && w < 128; w++) {
    const uintptr_t d = weapon_def(w);
    if (!d || !at<const char*>(d)) continue;
    snprintf(all + strlen(all), sizeof all - strlen(all), " %s", at<const char*>(d));
    if (strcmp(at<const char*>(d), name)) continue;
    at<uint32_t>(ps + 0x7fc + (w >> 5) * 4) |= 1u << (w & 31);
    at<int>(ps + 0x5fc + at<int>(d + 0x3fc) * 4) = 5;
    at<int>(ps + 0x17c + at<int>(d + 0x3f4) * 4) = 30;
    if (player == 2) g_p2.weapon = w;
    else at<int>(0x352b584) = w;
    return logf("gave %s (%d) to player %d", name, w, player);
  }
  logf("no %s among:%s", name, all);
}
void go_to(int player, float x, float y, float z, float yaw) {  // "!go 2 x y z yaw"
  if (!at<uintptr_t>(0x23d4ae8) || (player == 2 && g_second < 0)) return logf("no match");
  const uintptr_t p = player_state(player == 2 ? g_second : 0);
  at<float>(p + 0x20) = x, at<float>(p + 0x24) = y, at<float>(p + 0x28) = z;
  if (player == 2) g_p2.yaw = yaw - at<float>(p + 0x80), g_p2.pitch = -at<float>(p + 0x7c);
  else at<float>(0x307d6d0) = -at<float>(p + 0x7c), at<float>(0x307d6d4) = yaw - at<float>(p + 0x80);
}
void quest_line(const char* line) {  // for trying the quests of maps
  int b = 0, n = 0;
  if (const bool look = sscanf(line, "!look %d", &b) == 1; (look || sscanf(line, "!foe %d", &b) == 1) && at<uintptr_t>(0x34732e0)) {  // both players before figure b of the map (enemies and own people), a little beside it
    const uintptr_t s = at<uintptr_t>(0x34732e0);
    int who[64], all = 0, kinds[32] = {};
    for (int k = 0; k < at<int>(s + 0x20b8) && k < 1024; k++) {
      const uintptr_t t = s + 0xe4cc + uintptr_t(k) * 0x118;
      if (at<int>(t + 4) >= 0 && at<int>(t + 4) < 32) kinds[at<int>(t + 4)]++;
      if (at<int>(t + 4) == 0x10 && all < 64) who[all++] = at<int>(t);
    }
    if (!all) {
      char h[400] = "";
      for (int k = 0; k < 32; k++) if (kinds[k]) snprintf(h + strlen(h), sizeof h - strlen(h), " %x:%d", k, kinds[k]);
      return logf("no figures; kinds%s", h);
    }
    const int e = who[b % all];
    if (e <= 0 || e >= 0x3ff) return logf("figure %d of %d: number %d", b, all, e);
    const float* const q = &at<float>(0x35d39f0 + uintptr_t(e) * 0x2d4 + 0x24);
    logf("figure %d of %d: thing %d at %.0f %.0f %.0f", b % all, all, e, double(q[0]), double(q[1]), double(q[2]));
    if (look) {  // only turn to it, 4 degrees beside
      for (const int p : {0, g_second}) {
        const uintptr_t s2 = player_state(p);
        const float x = q[0] - at<float>(s2 + 0x20), y = q[1] - at<float>(s2 + 0x24), z = q[2] + 40 - at<float>(s2 + 0x28) - 60;
        const float yaw = atan2f(y, x) * 57.29578f + 4 - at<float>(s2 + 0x80), pitch = -atan2f(z, hypotf(x, y)) * 57.29578f - at<float>(s2 + 0x7c);
        if (p) g_p2.yaw = yaw, g_p2.pitch = pitch;
        else at<float>(0x307d6d0) = pitch, at<float>(0x307d6d4) = yaw;
      }
      return;
    }
    go_to(1, q[0] - 160, q[1], q[2] + 4, 5), go_to(2, q[0], q[1] - 160, q[2] + 4, 95);
  }
  if (float a[6]; sscanf(line, "!aim %d %f %f %f %f %f %f", &b, a, a + 1, a + 2, a + 3, a + 4, a + 5) == 7) {  // feet there, eyes on that
    const float dx = a[3] - a[0], dy = a[4] - a[1], dz = a[5] - a[2] - 60;
    go_to(b, a[0], a[1], a[2], atan2f(dy, dx) * 57.29578f);
    const float down = -atan2f(dz, hypotf(dx, dy)) * 57.29578f;
    if (b == 2) g_p2.pitch = down - at<float>(player_state(g_second) + 0x7c);
    else at<float>(0x307d6d0) = down - at<float>(player_state(0) + 0x7c);
  }
  if (sscanf(line, "!points %d %d", &b, &n) == 2 && g_pointsAt) at<int>(player_state(b == 2 ? g_second : 0) + g_pointsAt) = n;
  if (float a[4]; sscanf(line, "!things %f %f %f %f", a, a + 1, a + 2, a + 3) == 4) {  // what the server has around a place
    int o = 0;
    const float* const me = &at<float>(player_state(0) + 0x20);
    for (int k = 0; k < 0x370; k += 4)
      if (const float* const q = &at<float>(0x176c6f0 + uintptr_t(k)); fabsf(q[0] - me[0]) < 0.5f && fabsf(q[1] - me[1]) < 0.5f && fabsf(q[2] - me[2]) < 0.5f) o = k;
    logf("places of things at +%x", o);
    for (int k = 0; o && k < 0x3ff; k++) {
      const float* const q = &at<float>(0x176c6f0 + uintptr_t(k) * 0x378 + uintptr_t(o));
      if (hypotf(hypotf(q[0] - a[0], q[1] - a[1]), q[2] - a[2]) < a[3]) logf("thing %d at %.0f %.0f %.0f, kind %d, flags %x, hidden from %x", k, double(q[0]), double(q[1]), double(q[2]), at<int>(0x176c6f0 + uintptr_t(k) * 0x378 + 4), at<uint32_t>(0x176c6f0 + uintptr_t(k) * 0x378 + 8), at<uint32_t>(0x176c6f0 + uintptr_t(k) * 0x378 + 0x120));
    }
  }
  if (!strcmp(line, "!hidden"))  // what the scripts hide from one of the two
    for (int k = 4; k < 0x3ff; k++)
      if (const uint32_t m = at<uint32_t>(0x176c6f0 + k * 0x378 + 0x120); m)
        logf("thing %d hidden from %x, at %.0f %.0f %.0f, drawn flags %x", k, m, double(at<float>(0x35d39f0 + k * 0x2d4 + 0x24)), double(at<float>(0x35d39f0 + k * 0x2d4 + 0x28)), double(at<float>(0x35d39f0 + k * 0x2d4 + 0x2c)), at<uint32_t>(0x35d39f0 + k * 0x2d4 + 0xd8));
}
#endif
extern bool g_smooth;
// For every client without a line the server makes up commands itself, with fire and use pressed at random (0x635df0, some 20 a second; the developers tested with such players).
// Player 2 has none, and it spoke for them, too, in between their own commands: a held grenade was let go, the gun changed or was gone, the view jumped in scenes.
extern "C" int on_made_up(uintptr_t cl) {  // 1: no command for this one
  if (g_second < 0 || cl != client(g_second)) return 0;
  at<int>(cl + 0xc) = at<int>(cl + 0x14) - 1;  // what it does besides: all messages count as received
  return 1;
}
__attribute__((naked)) void hook_made_up() {  // 0x6360bb: client in esi
  __asm__("pushal; pushl %esi; call _on_made_up; addl $4, %esp; testl %eax, %eax; popal; jnz 1f; pushl $0x635df0; ret; 1: ret");
}
void second_player() {  // every frame
  if (!at<uintptr_t>(0x23d4ae8)) return void((g_second = -1, g_joinSoon = false));  // the match is over: its data is gone, and this runs while the menu loads, too
  if (g_joinSoon && at<int>(0x234fc08) == 2 && at<int>(client(0)) == 4) g_joinSoon = false, join();
#ifdef WAWSS_TEST
  static DWORD told = 0;
  if (g_second >= 0 && GetTickCount() - told > 1000) {
    told = GetTickCount();
    for (int i = 0; i < 2; i++) {
      const uintptr_t p = player_state(i ? g_second : 0);
      logf("keys %d: points %d, now %x, before %x, latched %x %x, command %x", i + 1, at<int>(p + g_pointsAt), at<int>(p + 0x2248), at<int>(p + 0x224c), at<int>(p + 0x2250), at<int>(p + 0x2254), at<int>(client(i ? g_second : 0) + 0x11108 + 4));
      logf("player %d: kind %d, health %d, bits %x %x, gun %d, at %.0f %.0f %.0f, time %d", i + 1, at<int>(p + 4), at<int>(p + 0x164), at<int>(p + 0xc), at<int>(p + 0xcc), at<int>(p + 0x104), at<float>(p + 0x20), at<float>(p + 0x24), at<float>(p + 0x28), at<int>(p));
    }
  }
#endif
  if (g_second < 0) return;
  const uintptr_t cl = client(g_second);
  if (at<int>(cl) != 4) return logf("player 2 is gone, state %d", at<int>(cl)), void(g_second = -1);
  at<int>(cl + 4) = 10;  // their machine has loaded the map: the scripts wait for it (getnumconnectedplayers, 0x52e9e0)
  at<int>(cl + 0x4585 * 4) = at<int>(0x2547084);        // last heard of: now
  if (g_p2New) g_p2New = false, g_lastGun = g_slotGun = 0, g_hadGun = g_p2.weapon ? g_p2.weapon : g_hadGun, g_p2 = {}, g_p2.received = g_saidBefore, g_ask.asked2 = -1;
  server_messages(cl);
  ask_frame();
  const int time = at<int>(0x305a620);  // the clock of player 1's commands: one for every picture, not only for every step of the server
  static int last = 0;  // our own note: a step of the server sets that of the client back, and one moment was sent twice
  if (at<int>(cl + 0x11108) > time + 1000) at<int>(cl + 0x11108) = 0;  // the clock went back (a checkpoint): their last command would be ahead of all new ones
  if (time == last || time <= at<int>(cl + 0x11108)) return;
  last = time;
  const UserCmd c = p2_command(player_state(g_second), time);
  g_p2Weapon = reinterpret_cast<const uint8_t*>(&c)[0x14];
  g_p2Look[0] = g_p2.pitch, g_p2Look[1] = g_p2.yaw;
  memcpy(g_cmds2 + (++g_cmd2 & 127) * 0x38, &c, 0x38);
#ifdef WAWSS_TEST
  if (g_smooth) {
    static int n = 0;
    if (n++ > 220 && n < 262) logf("CMD time %d, yaw %.3f, ms %d, delta %.3f, server %d, view %.3f", time, double(g_p2.yaw), at<int>(0x48ae4e0), double(at<float>(player_state(g_second) + 0x80)), at<int>(0x2547084), double(at<float>(player_state(g_second) + 0x128)));
  }
#endif
  client_think_(cl, &c);
}

// Outside of games Steam makes a mouse and a keyboard of its controller, and that would move player 1, too. Such input is marked as made by a
// program: while a Steam Controller is played with directly and the game is in front, it is taken away. Real mice and keyboards are not.
bool steam_pad_played() {
  for (const Pad& p : g_pads)
    if (p.on && p.slot >= 6) return true;
  return false;
}
volatile bool g_noInjected = false;
LRESULT CALLBACK mouse_filter(int code, WPARAM w, LPARAM l) {
  if (code == HC_ACTION && g_noInjected && (reinterpret_cast<MSLLHOOKSTRUCT*>(l)->flags & LLMHF_INJECTED)) return 1;
  return CallNextHookEx(nullptr, code, w, l);
}
LRESULT CALLBACK key_filter(int code, WPARAM w, LPARAM l) {
  if (code == HC_ACTION && g_noInjected && (reinterpret_cast<KBDLLHOOKSTRUCT*>(l)->flags & LLKHF_INJECTED)) return 1;
  return CallNextHookEx(nullptr, code, w, l);
}
DWORD WINAPI filter_thread(void*) {
  HHOOK mouse = nullptr, keys = nullptr;
  SetTimer(nullptr, 0, 200, nullptr);
  for (MSG m; GetMessageA(&m, nullptr, 0, 0) > 0;) {
    if (m.message != WM_TIMER) continue;
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    g_noInjected = pid == GetCurrentProcessId() && steam_pad_played();
    if (g_noInjected && !mouse) {  // only then: these filters cost every mouse movement a little
      mouse = SetWindowsHookExA(WH_MOUSE_LL, mouse_filter, GetModuleHandleA(nullptr), 0), keys = SetWindowsHookExA(WH_KEYBOARD_LL, key_filter, GetModuleHandleA(nullptr), 0);
      logf("mouse and keys made by Steam are left out: %s", mouse && keys ? "ok" : "FAILED");
    } else if (!g_noInjected && mouse) {
      UnhookWindowsHookEx(mouse), UnhookWindowsHookEx(keys), mouse = keys = nullptr;
    }
  }
  return 0;
}
// ---- menus with a controller ----
// The PC menus know arrows, Enter and Escape only. Buttons become those; the stick counts as D-pad.
void key_event(int key, bool down) {  // 0x475890
  reinterpret_cast<void (*)(int, int, int, int, int, int)>(0x475890)(0, 0, key, down, int(timeGetTime() - at<DWORD>(0x22bec34)), 0);
}
XPad first_pad() {
#ifdef WAWSS_TEST
  if (g_fakeOn) return GetTickCount() < g_fakeUntil ? g_fake : XPad{};
#endif
  return g_pads[0].now;
}
// The menus follow the pointer only: the D-pad puts it on the next entry, A clicks.
// 0x208e920: +0x834 open menus, +0x874 how many. Menu: +0x50 state (4 visible, 2 in front), +0xa4 number of entries, +0x11c the entries.
// Entry: +4 place (x, y, w, h, how x and y are meant), +0x4c kind of window, +0x50 state, +0xb4 type, +0xfc what a click does.
struct Spot { float x, y; };
Spot on_screen(const float* rect) {  // the middle, in pixels (0x47a450)
  const float* p = &at<float>(0x957318);
  const int ax = reinterpret_cast<const int*>(rect)[4], ay = reinterpret_cast<const int*>(rect)[5];
  const float x = rect[0] + rect[2] / 2, y = rect[1] + rect[3] / 2;
  const auto place = [](float v, int how, const float* q, float unit, float full, float back) {  // q: first edge, size, last edge, corner
    switch (how) {
      case 1: return v * unit + q[0];
      case 2: return v * unit + q[1] / 2;
      case 3: return v * unit + q[2];
      case 4: return v * full;
      case 5: return v;
      case 6: return v * back;
      case 7: return v * unit + (q[0] + q[2]) / 2;
      default: return v * unit + q[3];
    }
  };
  const float qx[4] = {p[12], p[10], p[14], p[16]}, qy[4] = {p[13], p[11], p[15], p[17]};
  return {place(x, ax, qx, p[0], p[2], p[4]), place(y, ay, qy, p[1], p[3], p[5])};
}
// The console shows the ammo as "8 | 32", the PC version draws bullets beside the reserve: those are left out, and what belongs in front of the reserve
// is written with its number.
extern "C" { int g_viewsShown = 1; int g_reserveNext = 0; void *g_clipOn = nullptr, *g_reserveOn = nullptr; }
__attribute__((naked)) void hook_clip() { __asm__("cmpl $2, _g_viewsShown; jge 1f; jmp *_g_clipOn; 1: ret"); }  // 0x42cb60
__attribute__((naked)) void hook_reserve() { __asm__("movl $1, _g_reserveNext; jmp *_g_reserveOn"); }           // 0x42bf20
// Lines of the scripts far below the upper edge, of 480 (the seconds of Insta-Kill and Double Points on Nacht der Untoten): a half shows fewer or more than
// 480 of them, and the lines stood below its end or in the middle.
extern "C" void on_line_place(const float* p, uint32_t align, float* y) {
  if (g_viewsShown < 2 || (align & 7) != 1 || *y <= 240 || *y > 480 || p[1] <= 0) return;
  const float shown = p[11] / p[1];
  *y = shown < 480 ? *y * shown / 480 : *y + shown - 480;
}
__attribute__((naked)) void hook_line_place() {  // the calls of 0x44c070: place in eax, kind in edx; on the stack corner, x, y, ..
  __asm__("pushal; leal 44(%esp), %ecx; pushl %ecx; pushl %edx; pushl %eax; call _on_line_place; addl $12, %esp; popal; pushl $0x44c070; ret");
}
// The number of the points is larger on the console, in the middle of its red field.
int g_scoreNext = 0;
bool score_text(const char* s, void* font, float* y, float* sx, float* sy) {
  if (!g_scoreNext || g_views < 2 || !*s || s[strspn(s, "0123456789")]) return false;
  g_scoreNext = 0;
  float middle, tall;
  capital_place(font, &middle, &tall);
  constexpr float k = 1.55f;
  *y -= middle * *sy * (k - 1), *sx *= k, *sy *= k;
  return true;
}
void ammo_text(const float* rgba, const char* s, void* font, float x, float y, float sx, float sy) {
  if (!g_reserveNext || g_views < 2) return;
  while (*s == ' ') x += float(raw_width(" ", 1, font)) * sx, s++;
  if (*s < '0' || *s > '9') return;
  const int w = at<int>(0x351e054);
  const uintptr_t def = weapon_def(w);
  if (!def || s[strspn(s, "0123456789")] || atoi(s) != at<int>(0x351e0cc + at<int>(def + 0x3f4) * 4)) return;
  g_reserveNext = 0;
  const float digit = float(raw_width("0", 0, font)) * sx;
  const int clip = at<int>(0x351e54c + at<int>(def + 0x3fc) * 4), size = at<int>(def + 0x408);
  const float red[4] = {0.85f, 0.1f, 0.05f, rgba ? rgba[3] : 1.f};
  char t[16];
  snprintf(t, sizeof t, "%d", clip);
  const float bar = x - digit * 3.1f;
  raw_text(rgba, "|", 0x7fffffff, font, bar - float(raw_width("|", 0, font)) * sx / 2, y, sx, sy, 0, 3);
  raw_text(size > 0 && clip * 3 <= size ? red : rgba, t, 0x7fffffff, font, bar - digit * 2.1f - float(raw_width(t, 0, font)) * sx, y, sx, sy, 0, 3);
}
// Points: on the console each half shows those of its own player only, always at the same height.
float g_scoreRow[2] = {-1e9f, -1e9f};
extern "C" int on_score(float* y, int own) {  // 1: not drawn
  float& row = g_scoreRow[g_inP2];
  static DWORD at[2];
  if (GetTickCount() - at[g_inP2] > 2000) row = -1e9f;
  at[g_inP2] = GetTickCount();
  if (*y > row) row = *y;
  if (own) *y = row;
  g_scoreNext = own ? 2 : 0;
  return !own;
}
extern "C" { void* g_scoreOn = nullptr; }
__attribute__((naked)) void hook_score() {  // 0x668a40: the height is the 5th on the stack, "own" the 9th
  __asm__("cmpl $2, _g_viewsShown; jl 1f; pushal; leal 52(%esp), %eax; pushl 68(%esp); pushl %eax; call _on_score; addl $8, %esp; testl %eax, %eax; popal; jz 1f; ret; 1: jmp *_g_scoreOn");
}
// In a mission the points stand in a box. On the console it is 30 of 1080 high (measured in a video), here only 16: the number stuck out.
extern "C" void on_score_box(float* y, float* h) {
  if (!g_splitMission || g_viewsShown < 2 || *h <= 0) return;
  const float now = *h * 1.875f;
  *y -= (now - *h) / 2, *h = now;
}
__attribute__((naked)) void hook_score_box() {  // 0x668c64, instead of 0x5b0660: place, x, y, w, h on the stack, colour in ecx, material in eax
  __asm__("pushal; leal 52(%esp), %eax; leal 44(%esp), %edx; pushl %eax; pushl %edx; call _on_score_box; addl $8, %esp; popal; pushl $0x5b0660; ret");
}
constexpr struct { int part; float x, y, w; } kParts[] = {{81, 17.8f, 24.1f, 290}, {103, 60.8f, 28.3f, 24}, {104, 60.8f, 28.3f, 24}, {105, 60.8f, 28.3f, 25}, {106, 60.8f, 28.3f, 25}, {119, 37.2f, 38.8f, 25},
    {168, 70, 59, 28}, {169, 2, 59, 28}};  // the last row: what lies on the D-pad (left with the mines, right). The console has it closer together, the mines in the middle, at the lower edge ("dpad_ss")
     // w: a map with a HUD of its own (Leviathan) has other sizes, and its places fit together
// The console has the parts of the HUD further apart than the PC version. Classic layout: each where the console has it. y, w, h, two kinds of alignment and
// x, y of the text are the 2nd to 8th on the stack, the number of the part is the 9th; x is in xmm0. In units of 480 for the height of a view.
extern "C" { float g_partX = 0; }
extern "C" void on_part(uint32_t* a) {  // a[1]: the first one
  const int part = int(a[9]);
  float& y = reinterpret_cast<float&>(a[2]);
#ifdef WAWSS_TEST
  static bool told[400];
  if (part > 0 && part < 400 && !told[part] && g_viewsShown > 1) told[part] = true, logf("HUD part %d at %.1f %.1f, %.1f x %.1f, kinds %d %d, text %.1f %.1f", part, double(g_partX), double(y), double(reinterpret_cast<float&>(a[3])), double(reinterpret_cast<float&>(a[4])), a[5], a[6], double(reinterpret_cast<float&>(a[7])), double(reinterpret_cast<float&>(a[8])));
#endif
  if (g_splitMission && g_viewsShown > 1 && (part == 165 || part == 168 || part == 169 || (part >= 290 && part <= 297))) {
    // The D-pad of the missions, the round pictures beside it and the arrows. The game has the D-pad of the Xbox only: a[13] is its picture. And in the classic layout the number of the
    // charges went over the edge of the half.
    if (g_set.classic) y -= 11 * (1 - fmaxf(0.f, share_of(g_pass) * 2 - 1));
    if (part == 165 && glyph_pad_ps())
      if (Glyph* const g = glyph_ready('H')) a[13] = uint32_t(reinterpret_cast<uintptr_t>(g->material));
  }
  if (!g_set.classic || g_viewsShown < 2 || g_splitMission) return;  // in a mission the HUD is the console's own
  const float k = 1 - fmaxf(0.f, share_of(g_pass) * 2 - 1);  // 0 on the full screen
  if (part == 72 || part == 113) {  // "Press & hold .. to ..": larger there, and higher (measured in pictures of the PS3 version)
    reinterpret_cast<float&>(a[11]) *= 1 + 0.25f * k;
    if (part == 72) y -= 23 * k;
  }
  for (const auto& p : kParts)
    if (!g_framed && p.part == part && p.w == reinterpret_cast<float&>(a[3])) {
      g_partX += p.x * k, y += p.y * k;
      if (part >= 168) reinterpret_cast<float&>(a[3]) += 8 * k, reinterpret_cast<float&>(a[4]) += 8 * k;  // 36 there
      break;
    }
}
bool dpad_text(const char* s, float x, float alpha) {  // the cross that belongs to such a thing is a text, "[+]": a real D-pad of the player's own pad instead, with that direction lit
  if (g_viewsShown < 2 || g_splitMission || menu_up()) return false;
  char id = 0;
  for (const char* p = s; *p; p++)
    if (*p == '\x01' && p[1]) id = *++p;
    else if (isalnum(uint8_t(*p))) return false;  // a sentence
  if (id != 'w' && id != 'x') return false;
  const float* const p = &at<float>(0x957318);
  const float from = (x - p[10] / 2) / p[0], place = id == 'w' ? -74 : 74;
  if (fabsf(from + 8 - place) > 30) return false;
  const bool beside = g_set.classic && share_of(g_pass) < 0.51f;  // the console has it beside, between left and right; else under the picture, as the PC game
  const float size = beside ? 36 : 28, cx = p[10] / 2 + (beside ? 40 : place) * p[0], cy = p[15] + (beside ? 34 : -1) * p[1];
  return glyph_draw(id, cx - size / 2 * p[0], cy - size / 2 * p[1], size * p[0], size * p[1], alpha);
}
__attribute__((naked)) void hook_part() {  // 0x5d42a0, instead of 0x4529e0
  __asm__("movss %xmm0, _g_partX; pushal; leal 32(%esp), %eax; pushl %eax; call _on_part; addl $4, %esp; popal; movss _g_partX, %xmm0; pushl $0x4529e0; ret");
}
__attribute__((naked)) void hook_window();
void hook_print_line();
__attribute__((naked)) void hook_said();
__attribute__((naked)) void hook_score_frame() {  // 0x66904e, instead of 0x5b5bd0: the frame around it, the same order
  __asm__("pushal; leal 52(%esp), %eax; leal 44(%esp), %edx; pushl %eax; pushl %edx; call _on_score_box; addl $8, %esp; popal; pushl $0x5b5bd0; ret");
}
#ifdef WAWSS_TEST
extern "C" void on_quad(const uint32_t* a) {  // a[0] the caller; what covers a whole half at the start of a match
  const float* f = reinterpret_cast<const float*>(a);
  static int n = 0;
  if (f[3] < 500 || f[4] < 300 || !at<uintptr_t>(0x23d4ae8) || g_second < 0 || n > 400 || !a[9]) return;
  const float* c = reinterpret_cast<const float*>(a[9]);
  n++, logf("quad half %d from %x: %.0f %.0f %.0f x %.0f colour %.2f %.2f %.2f %.2f, %s, now %d", g_inP2c, a[0], double(f[1]), double(f[2]), double(f[3]), double(f[4]), double(c[0]), double(c[1]), double(c[2]), double(c[3]), a[10] ? *reinterpret_cast<const char* const*>(a[10]) : "-", at<int>(0x351df34));
}
__attribute__((naked)) void hook_quad() { __asm__("pushal; leal 32(%esp), %eax; pushl %eax; call _on_quad; addl $4, %esp; popal; pushl $0x6f58e0; ret"); }
#endif
#ifdef WAWSS_TEST
__attribute__((naked)) void hook_tie();
__attribute__((naked)) void hook_damage();
#endif
__attribute__((naked)) void hook_got_snapshot();
__attribute__((naked)) void hook_orders();
void once_own_body();
void once_own_notes();
bool install_hud() {
  if (!install_place()) logf("places near the middle: FAILED");
#ifdef WAWSS_TEST
  patch_call(0x4f4fbc, 0x4f4a50, reinterpret_cast<void*>(hook_answer));
#endif
  if (!patch_call(0x44cd1c, 0x6f58e0, reinterpret_cast<void*>(hook_frame))) logf("the frame of a map's own HUD: FAILED");
  if (!patch_call(0x46262b, 0x60f990, reinterpret_cast<void*>(once_own_body)) || !patch_call(0x46263d, 0x442320, reinterpret_cast<void*>(once_own_notes))) logf("body of player 2: FAILED");
  if (!patch_call(0x46248b, 0x672560, reinterpret_cast<void*>(hook_orders))) logf("scenes going on: FAILED");
  if (!patch_call(0x674436, 0x63a490, reinterpret_cast<void*>(hook_got_snapshot))) logf("scenes for player 2: FAILED");
#ifdef WAWSS_TEST
  patch_call(0x460be3, 0x460420, reinterpret_cast<void*>(hook_tie));
  int hits = 0;  // every call of the damage function
  for (uintptr_t p = 0x401000; p < 0x7e0000; p++)
    if (at<uint8_t>(p) == 0xe8 && p + 5 + uintptr_t(at<int>(p + 1)) == 0x4f5d70 && patch_call(p, 0x4f5d70, reinterpret_cast<void*>(hook_damage))) hits++;
  logf("damage is written down: %d places", hits);
  for (const uintptr_t q : std::initializer_list<uintptr_t>{0x42b814,0x42b954,0x42baca,0x42bc10,0x42be13,0x42cd1c,0x43d10d,0x43d162,0x43d1bd,0x43d21a,0x44cbf1,0x44d20a,0x44d273,0x457337,0x471dde,0x471e67,0x471ec2,0x471f0c,0x471f68,0x5b08d3,0x63b5f4,0x63b69d,0x64513d,0x645183,0x65e82e,0x6ec028,0x6ec077,0x6ec0f5}) patch_call(q, 0x6f58e0, reinterpret_cast<void*>(hook_quad));
#endif
  if (!patch_call(0x40372e, 0x402e60, reinterpret_cast<void*>(hook_auto_aim)) || !patch_call(0x4036e0, 0x401100, reinterpret_cast<void*>(hook_aim_sizes))) logf("aim assist as on the console: FAILED");
  if (!patch_call(0x471656, 0x471260, reinterpret_cast<void*>(hook_print_line))) logf("length of printed lines: FAILED");
  if (!patch_call(0x63b4d0, 0x471260, reinterpret_cast<void*>(hook_said))) logf("wide subtitles: FAILED");
  if (!patch_call(0x5c9265, 0x473c70, reinterpret_cast<void*>(hook_window))) logf("subtitles once: FAILED");
  if (!patch_call(0x66904e, 0x5b5bd0, reinterpret_cast<void*>(hook_score_frame))) logf("the frame of the points: FAILED");
  if (!patch_call(0x668c64, 0x5b0660, reinterpret_cast<void*>(hook_score_box))) logf("the box of the points: FAILED");
  if (!patch_call(0x5d42a0, 0x4529e0, reinterpret_cast<void*>(hook_part))) return false;
  for (const uintptr_t call : {0x44c183u, 0x44c1beu, 0x44c252u})
    if (!patch_call(call, 0x44c070, reinterpret_cast<void*>(hook_line_place))) return false;
  static const uint8_t clip[] = {0x83, 0xec, 0x1c, 0xf3, 0x0f, 0x10, 0x00}, reserve[] = {0xa1, 0x1c, 0xe0, 0x51, 0x03, 0x83, 0xec, 0x50}, score[] = {0x83, 0xec, 0x48, 0xa1, 0xe4, 0x20, 0x05, 0x03};
  return detour(0x42cb60, clip, sizeof clip, reinterpret_cast<void*>(hook_clip), &g_clipOn) && detour(0x42bf20, reserve, sizeof reserve, reinterpret_cast<void*>(hook_reserve), &g_reserveOn) && detour(0x668a40, score, sizeof score, reinterpret_cast<void*>(hook_score), &g_scoreOn);
}
bool entry_seen(uintptr_t e) {  // 0x5ce930: does the entry show now? Entry in eax, client in edi. Menus of maps have some that come with a choice only ("visible when")
  int yes;
  __asm__ volatile("pushl %%edi; xorl %%edi, %%edi; movl $0x5ce930, %%ecx; call *%%ecx; popl %%edi" : "=a"(yes) : "a"(e) : "ecx", "edx", "memory", "cc", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7");
  return yes;
}
int menu_spots(Spot* out, int most) {
  uintptr_t menu = 0;
  for (int i = at<int>(0x208e920 + 0x874) - 1; i >= 0 && !menu; i--)
    if (const uintptr_t m = at<uintptr_t>(0x208e920 + 0x834 + i * 4); m && (at<int>(m + 0x50) & 6) == 6) menu = m;
  if (!menu) return 0;
  int n = 0;
  for (int i = 0; i < at<int>(menu + 0xa4) && n < most; i++) {
    const uintptr_t e = at<uintptr_t>(at<uintptr_t>(menu + 0x11c) + i * 4);
    if (!e || !(at<int>(e + 0x50) & 4) || (at<int>(e + 0x4c) & 0x100000)) continue;
    const int type = at<int>(e + 0xb4);
    if (!(at<int>(e + 0xfc) || type == 4 || (type >= 6 && type <= 18)) || at<float>(e + 12) <= 0 || !entry_seen(e)) continue;
    out[n++] = on_screen(&at<float>(e + 4));
#ifdef WAWSS_TEST
    static int said = 0;
    if (said++ < 30) logf("entry %d of %s: type %d, %.0f %.0f %.0f x %.0f (%d %d) -> %.0f %.0f", i, at<const char*>(menu) ? at<const char*>(menu) : "-", type, at<float>(e + 4), at<float>(e + 8), at<float>(e + 12), at<float>(e + 16), at<int>(e + 20), at<int>(e + 24), out[n - 1].x, out[n - 1].y);
#endif
  }
  return n;
}
// ---- the page of our settings ----
void settings_path(char (&path)[MAX_PATH + 20]) { snprintf(path, sizeof path, "%swawss.cfg", g_dir); }
uintptr_t front_menu() {
  for (int i = at<int>(0x208e920 + 0x874) - 1; i >= 0; i--)
    if (const uintptr_t m = at<uintptr_t>(0x208e920 + 0x834 + i * 4); m && (at<int>(m + 0x50) & 6) == 6) return m;
  return 0;
}
void make_room(uintptr_t menu) {  // COOPERATIVE: the lines from HOST LAN on go down by one, SPLIT-SCREEN stands there as on the console
  const uintptr_t* const items = at<uintptr_t*>(menu + 0x11c);
  const int n = at<int>(menu + 0xa4);
  float from = 0;
  for (int i = 0; i < n; i++)
    if (const char* s = items[i] ? at<const char*>(items[i]) : nullptr; s && !strcmp(s, "hostlan")) from = at<float>(items[i] + 8);
  if (fabsf(from - 148) > 1) return;  // done already, or another menu than the one we know
  for (int i = 0; i < n; i++) {
    const uintptr_t e = items[i];
    if (!e || at<float>(e + 4) != 30 || at<float>(e + 16) != 22 || at<float>(e + 8) < from) continue;
    at<float>(e + 8) += 24, at<float>(e + 32) += 24;
  }
}
bool entry_menu() {  // the two menus with our entry (the pause menu and COOPERATIVE), and no question in front of them
  const uintptr_t m = front_menu();
  const char* name = m ? at<const char*>(m) : nullptr;
#ifdef WAWSS_TEST
  static char told[64] = "";
  if (name && strncmp(told, name, 63)) snprintf(told, sizeof told, "%s", name), logf("menu in front: %s", name);
#endif
  g_look.kind = !name ? 0 : !strcmp(name, "main_online") ? 1 : !strcmp(name, "options_new_pc") ? 2 : 0;
  if (g_look.kind == 1) make_room(m);
  return g_look.kind != 0;
}
bool pointer(float* x, float* y) {  // in the picture
  const HWND w = GetForegroundWindow();
  DWORD pid = 0;
  GetWindowThreadProcessId(w, &pid);
  POINT c;
  if (pid != GetCurrentProcessId() || !GetCursorPos(&c) || !ScreenToClient(w, &c)) return false;
  return *x = float(c.x), *y = float(c.y), true;
}
bool g_ownSens = false;  // player 1's speed and direction are ours to set
void settings_apply() {
  if (!g_ownSens) return;
  if (const uintptr_t v = at<uintptr_t>(0x305840c)) at<float>(v + 0x10) = 0.2f + 0.2f * float(g_set.sens[0]);
  if (const uintptr_t v = at<uintptr_t>(0x300ffe4)) at<uint8_t>(v + 0x10) = g_set.invert[0];
}
bool g_letGo = false;  // after a swap the button still down belongs to the other player and would count as pressed anew: first everything has to be let go
void swap_controllers() {
  if (g_pads[0].slot < 0 || g_pads[1].slot < 0) return;  // with one controller there is nothing to swap
  pads_swap();
  g_letGo = true;
  if (g_lobby.open) settings_save();
  if (g_second >= 0) g_menuOf2 = !g_menuOf2;  // the menu stays with the one who holds it
  logf("controllers swapped: player 1 slot %d, player 2 slot %d", g_pads[0].slot, g_pads[1].slot);
}
void page_open() { g_page = true, g_lines[0] = g_lines[1] = 0; }
void page_close() { g_page = false, settings_save(); }
void page_change(int player, int by, bool around) {
  line_change(g_lines[player], player, by, around);
  if (!player && g_lines[0] <= L_INVERT) g_ownSens = true;
  settings_apply();
  menu_sound("mouse_click", 0);
}
void page_key(int player, int key) {
  const int n = page_lines(player);
  int& line = g_lines[player];
  switch (key) {
    case 0x9a: line = (line + n - 1) % n; break;
    case 0x9b: line = (line + 1) % n; break;
    case 0x9c: page_change(player, -1, false); break;
    case 0x9d: page_change(player, 1, false); break;
    case 0x0d: page_change(player, 1, true); break;
    case 0x1b: page_close();
  }
}
using UiKey_t = void (*)(int, int, int);
void* g_uiKey = nullptr;
bool main_menu() { return menu_up() && at<int>(0x305842c) <= 2; }
bool covered();
void hook_ui_key(int client, int key, int down) {  // 0x5d6a90: keys and clicks for the menus
  if (covered()) return;
  float x = 0, y = 0;
  const bool there = pointer(&x, &y);
  if (g_page) {  // the menu below gets nothing
    if (!down) return;
    int p = 0;
    if ((key == 200 || key == 201) && there) {
      if (const int i = page_line_at(x, y, at<int>(0x3bed834), &p); i >= 0) g_lines[p] = i, page_change(p, key == 200 ? 1 : -1, key == 200);
      return;
    }
    return page_key(0, key);
    return;
  }
  if (g_lobby.open) {
    if (!down) return;
    if (g_lobby.picking) {
      if (key == 0x1b) g_lobby.picking = false;
      if (key == 0x9a || key == 0x9b) pick_step(key == 0x9a ? -1 : 1);
      if (key == 205 || key == 206) pick_step(key == 206 ? -1 : 1);  // the wheel
      if (key == 0x0d) pick_take(g_lobby.pick);
      if (key == 200 && there)
        if (const int i = lobby_line_at(x, y, at<int>(0x3bed834)); i >= 0) pick_take(g_lobby.pick = i);
      return;
    }
    if (key == 0x1b) return lobby_close();
    if (key == 0x9a || key == 0x9b) g_lobby.line = (g_lobby.line + (key == 0x9a ? lobby_lines() - 1 : 1)) % lobby_lines();
    if (key == 0x9c || key == 0x9d) rule_step(lobby_kind(g_lobby.line), key == 0x9d ? 1 : -1);
    if (key == 0x0d) lobby_press(g_lobby.line);
    if (key == 200 && there)
      if (const int i = lobby_line_at(x, y, at<int>(0x3bed834)); i >= 0) lobby_press(g_lobby.line = i);
    return;
  }
  if (down && key == 200 && there && over_entry(x, y)) return g_look.kind == 1 ? lobby_open() : page_open();
  reinterpret_cast<UiKey_t>(g_uiKey)(client, key, down);
}
void rest_of_menu(bool hide) {  // below our pages the lines, bars and the logo of the menu itself would shine through: only its background stays
  static uintptr_t hidden[300];
  static int n = 0;
  if (!hide) {
    for (int i = 0; i < n; i++) at<int>(hidden[i] + 0x50) |= 4;
    n = 0;
    return;
  }
  for (int k = at<int>(0x208e920 + 0x874) - 1; k >= 0; k--) {
    const uintptr_t m = at<uintptr_t>(0x208e920 + 0x834 + k * 4);
    for (int i = 0; m && i < at<int>(m + 0xa4) && n < 300; i++) {
      const uintptr_t e = at<uintptr_t>(at<uintptr_t>(m + 0x11c) + i * 4);
      if (e && (at<int>(e + 0x50) & 4) && at<float>(e + 12) < 600) at<int>(e + 0x50) &= ~4, hidden[n++] = e;
    }
  }
}
void art_frame() {  // the pictures behind the lines, from the menu in front
  const uintptr_t m = front_menu();
  if (!m) return;
  LineArt a;
  for (int i = 0; i < at<int>(m + 0xa4) && !(a.back && a.light); i++) {
    const uintptr_t e = at<uintptr_t>(at<uintptr_t>(m + 0x11c) + i * 4), pic = e ? at<uintptr_t>(e + 0x98) : 0;
    const char* name = pic ? at<const char*>(pic) : nullptr;
    if (!name || strncmp(name, "menu_button_backing", 19)) continue;
    (strstr(name, "highlight") ? a.light : a.back) = reinterpret_cast<void*>(pic);
    a.right = strstr(name, "_right") != nullptr;
  }
  if (a.back && a.light) g_art = a;
}
// Opening a menu or going back clicks; in the menu that then stands there the pointer often lies on a line, which has its own sound: it was heard twice, now and then. So a click has a
// quarter of a second to itself. All sounds of menus go through 0x5cac10 (name in eax): two calls, and ours.
extern "C" int on_menu_sound(const char* name) {  // 0: not heard
  static DWORD click = 0, line = 0;
  if (!name) return 1;
  const DWORD now = GetTickCount();
  const bool clicks = !_strnicmp(name, "mouse_click", 11), lines = !_strnicmp(name, "mouse_over", 10) || !_strnicmp(name, "mouse_submenu_over", 18);
  if (!clicks && !lines) return 1;
  const bool heard = clicks ? now - click > 120 : now - click > 250 && now - line > 90;
#ifdef WAWSS_TEST
  logf("menu sound %s: %s", name, heard ? "heard" : "left out");
#endif
  if (heard) (clicks ? click : line) = now;
  return heard;
}
__attribute__((naked)) void hook_menu_sound() {
  __asm__("pushl %ecx; pushl %edx; pushl %eax; call _on_menu_sound; movl %eax, %ecx; popl %eax; popl %edx; testl %ecx, %ecx; popl %ecx; jz 1f; pushl $0x5cac10; ret; 1: movl $-1, %eax; ret");
}
bool install_menu_sound() {
  g_soundCall = reinterpret_cast<void*>(hook_menu_sound);
  return patch_call(0x5c1abf, 0x5cac10, reinterpret_cast<void*>(hook_menu_sound)) && patch_call(0x5c9ef6, 0x5cac10, reinterpret_cast<void*>(hook_menu_sound));
}
void sounds_frame(float x, float y) {  // our lines sound like the game's own: a new one selected, one chosen
  static bool over = false;
  static int state = 0;
  const bool now = !g_lobby.open && !g_page && over_entry(x, y);
  const int s = g_page ? 100 + g_lines[0] + 10 * g_lines[1] : g_lobby.open ? (g_lobby.picking ? 300 + g_lobby.pick : 200 + g_lobby.line) : 0;
  if (now && !over) menu_sound("mouse_over", 0);
  if (s != state) {
    if (s / 100 != state / 100) menu_sound("mouse_click", 0);
    else if (s) menu_sound("mouse_over", 0);
  }
  over = now, state = s;
}
extern "C" volatile bool g_noPointer;
// As on the console the button stands beside the selected line, also in the game's own menus: left of it, in the pause menu, whose lines end at the right, on
// that side.
void chosen_button(float px, float py) {
  const uintptr_t m = front_menu();
  if (!m || !g_noPointer || g_page || g_lobby.open) return;
#ifndef WAWSS_TEST
  if (!g_pads[g_menuOf2 ? 1 : 0].on) return;
#endif
  const MenuText* text = nullptr;
  MenuText own;
  bool right = false;
  const float u = float(at<int>(0x3bed834)) / 480;
  if (over_entry(px, py)) own = {g_look.first.x, 0, entry_base(), g_look.sx, g_look.sy, g_look.font}, text = &own;
  for (int i = 0; !text && i < at<int>(m + 0xa4); i++) {
    const uintptr_t e = at<uintptr_t>(at<uintptr_t>(m + 0x11c) + i * 4);
    if (!e || !(at<int>(e + 0x50) & 4) || (at<int>(e + 0x4c) & 0x100000) || at<float>(e + 12) <= 0) continue;
    const Spot c = on_screen(&at<float>(e + 4));
    if (fabsf(c.x - px) > 3 || fabsf(c.y - py) > 3) continue;
    float edge[6];
    memcpy(edge, &at<float>(e + 4), sizeof edge);
    edge[2] = 0;
    const float l = on_screen(edge).x, r = 2 * c.x - l;
    float least = 1e9f;
    for (int k = 0; k < g_menuTextCount; k++) {
      const MenuText& t = g_menuTexts[k];
      if (t.y < c.y - 4 * u || t.y > c.y + 16 * u || t.end < l || t.x > r) continue;
      const float a = fabsf(t.x - l), b = fabsf(r - t.end), d = a < b ? a : b;
      if (d <= least) least = d, text = &t, right = b < a;
    }
  }
  if (!text) return;
  const bool ps = is_ps(g_pads[g_menuOf2 ? 1 : 0]);
  constexpr float size = 0.96f;  // as on our own pages (settings.h)
  shadowed(kWhite, ps ? "\x01""a" : "\x01""A", text->font, right ? text->end + 5 * u : text->x - 22.0f * u, text->y - 0.7f * u, text->sx * size, text->sy * size);
}
// From START MATCH to the map, and from the end of a match on a community map back to our lobby, the main menu of the map's mod would be seen. It is covered: black, with the name of the map.
bool covered() {
  static DWORD since = 0;
  const uintptr_t m = front_menu();
  const char* const name = m ? at<const char*>(m) : nullptr;
  const bool on = main_menu() && (g_modWait.on || g_lobby.playing) && !(name && strstr(name, "error"));
  if (!on || g_modWait.on) since = (GetTickCount() - 1) | 1;
  return on && GetTickCount() - since < 20000;  // should the map never come, the menu can be used
}
void draw_cover(int w, int h) {
  const float black[4] = {0, 0, 0, 1};
  ui_rect(0, 0, float(w), float(h), black);
  if (g_curtain.up && !IsWindow(g_curtain.old)) InterlockedIncrement(&g_curtain.drawn);
  if (!g_look.font || GetTickCount() - g_look.at > 300) return;  // the letters of a menu that is gone are gone, too
  const std::string map = g_modWait.on || !mod_now().empty() ? g_modWait.map : !maps().empty() && g_lobby.map < map_count() ? maps()[size_t(g_lobby.map)].file : "";
  std::string name;
  for (const MapEntry& e : maps())
    if (e.file == map) name = e.name;
  const float k = float(h) / 720, wide = float(w) / k;
  const auto middle = [&](const float* c, const char* s, float base, float size) { put(c, s, (wide - float(raw_width(s, 0, g_look.font)) * g_look.sx * size / k) / 2, base, k, size); };
  if (!name.empty()) middle(kWhite, name.c_str(), 350, 1.3f);
  middle(kGrey, "Loading", name.empty() ? 360 : 388, kSmall);
}
extern "C" void on_overlay() {  // after the menus are drawn
  struct Forget { ~Forget() { g_menuTextCount = 0; } } forget;
  if (!menu_up()) return void((g_page = g_hideTexts = false, rest_of_menu(false)));
  if (!main_menu()) g_lobby.open = false;
  if (covered()) {
    g_hideTexts = false, rest_of_menu(false);
    return draw_cover(at<int>(0x3bed830), at<int>(0x3bed834));
  }
  g_hideTexts = main_menu() && (g_lobby.open || g_page);
  float x = -1, y = -1;
  pointer(&x, &y);
  g_entryMenu = entry_menu();
  art_frame();
  rest_of_menu((g_lobby.open || g_page) && g_look.font && g_look.titleFont);
  sounds_frame(x, y);
  if (!g_lobby.open) draw_entry(x, y);
  chosen_button(x, y);
  draw_lobby(at<int>(0x3bed830), at<int>(0x3bed834));
  bool ps = false;
  const bool pad = is_ps(g_pads[g_menuOf2 ? 1 : 0]);
  ps = pad;
  draw_page(at<int>(0x3bed830), at<int>(0x3bed834), ps);
  draw_ask(at<int>(0x3bed830), at<int>(0x3bed834), is_ps(g_pads[0]), is_ps(g_pads[1]));
}
// Around the two pictures of the classic layout lies the console's own background. The PC version still has it among its files, unused.
void draw_sides() {
  if (!g_set.classic || g_viewsShown < 2 || (g_share <= 0 || g_share >= 1)) return;
  const int w = at<int>(0x3bed830), h = at<int>(0x3bed834);
  if (w <= 0 || h <= 0) return;
  MapPicture& pic = g_sidePicture;
  static const char* const name = float(w) / float(h) > 1.5f ? "splitscreen_sidebars_wide" : "splitscreen_sidebars";
  void* const m = picture(pic, name, reinterpret_cast<void* (*)(const char*, int)>(0x6e9c00)("white", 3));
  static const float black[4] = {0, 0, 0, 1};
  const Box a = box_of(0, w, h), b = box_of(1, w, h);
  int xs[6] = {0, w, a.x, a.x + a.w, b.x, b.x + b.w}, ys[6] = {0, h, a.y, a.y + a.h, b.y, b.y + b.h};
  std::sort(xs, xs + 6), std::sort(ys, ys + 6);
  const auto in_box = [](const Box& k, int x, int y) { return x >= k.x && x < k.x + k.w && y >= k.y && y < k.y + k.h; };
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 5; j++) {
      const float x = float(xs[i]), y = float(ys[j]), pw = float(xs[i + 1]) - x, ph = float(ys[j + 1]) - y, fw = float(w), fh = float(h);
      if (pw < 1 || ph < 1 || in_box(a, xs[i], ys[j]) || in_box(b, xs[i], ys[j])) continue;
      if (m) reinterpret_cast<void (*)(float, float, float, float, float, float, float, float, const float*, void*)>(0x6f58e0)(x, y, pw, ph, x / fw, y / fh, (x + pw) / fw, (y + ph) / fh, kWhite, m);
      else ui_rect(x, y, pw, ph, black);
    }
}
// What people say is the same for both, and stood in the way in each half. It is held back there and drawn once, larger, over the whole screen at its lower edge. The menus draw their
// message windows at 0x5c9265 (0x473c70: window in eax, client in ecx; on the stack x, y, two alignments, font, size, colour, style, kind of text, mode).
bool match_for_two();
struct Said { int window, client; uint32_t a[10]; float rgba[4]; DWORD at; } g_said = {};
constexpr int kSubtitles = 2;
extern "C" int on_window(uint32_t* a, int client, int window) {  // a[0]: x; 1: not drawn
#ifdef WAWSS_TEST
  static bool told[8];
  if (window >= 0 && window < 8 && !told[window] && g_viewsShown > 1) told[window] = true, logf("message window %d at %d %d, kinds %d %d, size %.2f, %d %d %d", window, int(a[0]), int(a[1]), int(a[2]), int(a[3]), double(reinterpret_cast<float&>(a[5])), int(a[7]), int(a[8]), int(a[9]));
#endif
  // "Objective completed" and what comes with it: older lines go up, and in the lower pictures the uppermost was cut off by the edge
  if (window == 0 && g_viewsShown > 1 && g_splitMission && int(a[1]) > 0 && int(a[1]) < 60) a[1] += 18;
  if (window != kSubtitles || g_viewsShown < 2) return 0;
  g_said.window = window, g_said.client = client, g_said.at = GetTickCount();
  memcpy(g_said.a, a, sizeof g_said.a), memcpy(g_said.rgba, reinterpret_cast<const void*>(a[6]), sizeof g_said.rgba);
  return 1;
}
// The line the game is putting together for its (hidden) developer window has room for 512 characters (0x94c9a0, how many at 0x94cba0). Messages without a line break are put into one line
// for ever: UGX Cabin reports "RandomInt parm: 0" every two seconds, and after eight minutes the line ran over the window itself and the game crashed. A line that would get too long begins anew.
extern "C" void on_print_line(const char* text) {
#ifdef WAWSS_TEST
  if (g_noLineGuard) return;
#endif
  int& count = at<int>(0x94cba0);
  if (text && count > 0 && size_t(count) + strlen(text) > 0x1e0) count = 0;
}
__attribute__((naked)) void hook_print_line() {  // 0x471656
  __asm__("pushal; pushl %eax; call _on_print_line; addl $4, %esp; popal; pushl $0x471260; ret");
}
// With the whole screen for them they can be wide: the breaks inside the texts, made for a narrow column, go: two lines at most, as wide as the game allows (520 of 640 units; more ran over the edges at 1920 x 1080). Where the translated
// text comes in: 0x63b4d0 (0x471260: text in eax; on the stack client, kind, time, width, 0).
extern "C" const char* on_said(const char* text, [[maybe_unused]] int* width) {
  static char one[1024];
  if (!text || !match_for_two() || g_second < 0 || strlen(text) >= sizeof one) return text;
  char* to = one;
  for (const char* c = text; *c; c++)
    if (const char k = *c == '\n' || *c == '\r' ? ' ' : *c; k != ' ' || to == one || to[-1] != ' ') *to++ = k;
  *to = 0;
#ifdef WAWSS_TEST
  logf("said, width %d: %s", *width, one);
#endif
  return one;
}
__attribute__((naked)) void hook_said() {
  __asm__("pushl %ecx; pushl %edx; leal 24(%esp), %ecx; pushl %ecx; pushl %eax; call _on_said; addl $8, %esp; popl %edx; popl %ecx; pushl $0x471260; ret");
}
__attribute__((naked)) void hook_window() {
  __asm__("pushal; leal 36(%esp), %edx; pushl %eax; pushl %ecx; pushl %edx; call _on_window; addl $12, %esp; testl %eax, %eax; popal; jnz 1f; pushl $0x473c70; ret; 1: ret");
}
__attribute__((naked)) void window_(const uint32_t*, int, int) {  // the ten words, client, window
  __asm__("pushl %ebp; movl %esp, %ebp; pushl %ebx; pushl %esi; pushl %edi; movl 8(%ebp), %esi; subl $40, %esp; movl %esp, %edi; movl $10, %ecx; cld; rep movsl; movl 12(%ebp), %ecx; movl 16(%ebp), %eax;"
          "movl $0x473c70, %edx; call *%edx; addl $40, %esp; popl %edi; popl %esi; popl %ebx; popl %ebp; ret");
}
#ifdef WAWSS_TEST
int g_saidY = 0, g_saidMode = -1;
#endif
void draw_said() {
  if (!g_said.at || g_viewsShown < 2 || GetTickCount() - g_said.at > 200) return;
  g_said.at = 0;
  uint32_t a[10];
  memcpy(a, g_said.a, sizeof a);
  a[0] = 0, a[1] = -4, a[2] = 2, a[3] = 3, a[8] = 1, a[9] = 1;  // at the lower edge, in the middle; more lines grow upwards. In the classic layout that is the dark strip below both pictures
  a[6] = uint32_t(reinterpret_cast<uintptr_t>(g_said.rgba));
#ifdef WAWSS_TEST
  if (g_saidMode >= 0) a[1] = uint32_t(g_saidY), a[9] = uint32_t(g_saidMode);
#endif
  hud_place(-1);
  window_(a, g_said.client, g_said.window);
}
extern bool g_brief;
extern "C" void on_sides() {
  draw_sides(), draw_said();
  if (g_brief) reinterpret_cast<void (*)()>(0x6ebf40)();  // the film before the mission, over the black with which the mission begins
}

__attribute__((naked)) void hook_sides() {  // 0x478ddb, instead of 0x6f6c90, which begins what covers the whole screen: the menus come next
  __asm__("movl $0x6f6c90, %eax; call *%eax; pushal; call _on_sides; popal; ret");
}
__attribute__((naked)) void hook_overlay() {  // 0x4792a5, instead of 0x6d7250
  __asm__("pushal; call _on_overlay; popal; pushl $0x6d7250; ret");
}
void hook_no_pointer();
bool install_page() {
  static const uint8_t key[] = {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8};
  return patch_call(0x5b68ff, 0x5b5960, reinterpret_cast<void*>(hook_no_pointer)) && patch_call(0x4792a5, 0x6d7250, reinterpret_cast<void*>(hook_overlay)) && patch_call(0x478ddb, 0x6f6c90, reinterpret_cast<void*>(hook_sides)) && detour(0x5d6a90, key, sizeof key, reinterpret_cast<void*>(hook_ui_key), &g_uiKey);
}
void rumble_frame() {  // once per picture
  g_rumbleAt = GetTickCount();
  if (g_second < 0 || !at<uintptr_t>(0x23d4ae8) || menu_up() || at<int>(0x305842c) != 10 || at<int>(client(g_second)) != 4) return rumble_quiet();
  for (int p = 0; p < 2; p++) {
    static int shots[2] = {}, weapon[2] = {}, clip[2] = {};
    const uintptr_t ps = player_state(p ? g_second : 0);
    const int w = at<int>(ps + 0x104);
    const uintptr_t def = w > 0 && w <= at<int>(0x46de3bc) ? at<uintptr_t>(0x8f6770 + w * 4) : 0;
    const int slot = def ? at<int>(def + 0x3fc) : -1, now = slot >= 0 && slot < 128 ? at<int>(ps + 0x5fc + slot * 4) : 0;
    if (w == weapon[p] && now < clip[p]) shots[p]++;
    weapon[p] = w, clip[p] = now;
    const int health = at<int>(ps + 0x164);
    rumble_player(p, g_pads[p].on ? g_pads[p].slot : -1, shots[p], health, at<int>(ps + 4) == 6);
  }
}
// The menus follow the pointer, so a controller moves it. It is not drawn then, until the mouse is moved.
extern "C" volatile bool g_noPointer;
volatile bool g_noPointer = true;
POINT g_pointerAt = {-1, -1};
__attribute__((naked)) void hook_no_pointer() {  // 0x5b68ff, instead of 0x5b5960: "is the pointer switched off?"
  __asm__("cmpb $0, _g_noPointer; jne 1f; pushl $0x5b5960; ret; 1: movl $1, %eax; ret");
}
void pointer_frame(bool pad) {
  POINT c;
  if (!GetCursorPos(&c)) return;
  if (pad) g_noPointer = true;
  const int d = abs(c.x - g_pointerAt.x) + abs(c.y - g_pointerAt.y);
  if (d > 120 || pad) g_pointerAt = c;  // the game puts it somewhere when a menu opens
  else if (d > 3) {
    g_pointerAt = c;
    g_noPointer = false;
  }
}
void menu_step(int dx, int dy) {
  Spot s[200];
  int n = menu_spots(s, 190);
  const uintptr_t m = front_menu();
  if (m && at<const char*>(m) && (!strncmp(at<const char*>(m), "main", 4) || !strcmp(at<const char*>(m), "options_new_pc"))) {  // only the column of lines: not the online button in the corner, nor BACK
    int most = 0, k = 0;
    float column = 0;
    for (int i = 0; i < n; i++) {
      int same = 0;
      for (int j = 0; j < n; j++) same += fabsf(s[j].x - s[i].x) < 4;
      if (same > most) most = same, column = s[i].x;
    }
    for (int i = 0; i < n; i++)
      if (fabsf(s[i].x - column) < 4) s[k++] = s[i];
    n = k;
  }
  if (m && at<const char*>(m) && !strcmp(at<const char*>(m), "pausedmenu") && GetTickCount() - g_look.at < 200 && g_look.quit.y > g_look.above.y) {  // below QUIT it has entries nobody sees
    int k = 0;
    for (int i = 0; i < n; i++)
      if (s[i].y < g_look.quit.y + (g_look.quit.y - g_look.above.y) * 0.3f) s[k++] = s[i];
    n = k;
  }
  if (entry_there()) {
    const EntryBox b = entry_box();
    const float x = n ? s[0].x : (b.l + b.r) / 2;
    s[n++] = {x > b.l && x < b.r ? x : (b.l + b.r) / 2, (b.t + b.b) / 2};
  }
  const HWND w = GetForegroundWindow();
  DWORD pid = 0;
  GetWindowThreadProcessId(w, &pid);
  POINT c;
  if (!n || pid != GetCurrentProcessId() || !GetCursorPos(&c) || !ScreenToClient(w, &c)) return;
  int best = -1;
  float least = 1e9f;
  bool onOne = false;
  for (int i = 0; i < n; i++) onOne |= fabsf(s[i].x - c.x) < 3 && fabsf(s[i].y - c.y) < 3;
  for (int i = 0; i < n; i++) {
    const float x = s[i].x - c.x, y = s[i].y - c.y, along = x * dx + y * dy, beside = fabsf(dx ? y : x);
    if (onOne && along < 4) continue;
    const float d = onOne ? along + beside * 2 : s[i].y * 4 + s[i].x;  // not on any yet: the first one
    if (d < least) least = d, best = i;
  }
  if (best < 0 && dy)  // past the last line: around to the first, and back
    for (int i = 0; i < n; i++)
      if (const float d = (s[i].y - c.y) * dy + fabsf(s[i].x - c.x) * 2; d < least) least = d, best = i;
  if (best < 0) return;
  c = {LONG(s[best].x + 0.5f), LONG(s[best].y + 0.5f)};
  ClientToScreen(w, &c);
  SetCursorPos(c.x, c.y);
  g_pointerAt = c;
}
void menu_first() {  // with a controller a new menu begins with a line selected: its first, or where one was in the main menus
  static struct { uintptr_t menu; POINT at; } seen[8];
  static uintptr_t last = 0;
  static int wait = 0;
  static unsigned next = 0;
  const uintptr_t m = g_page || g_lobby.open ? 0 : front_menu();
  if (m != last) last = m, wait = 4;  // its lines need a moment
  if (!m || !g_noPointer) return;
  auto* s = seen;
  while (s < seen + 8 && s->menu != m) s++;
  const char* name = at<const char*>(m);
  const bool keep = name && !strncmp(name, "main", 4);
  if (wait > 0) {
    if (--wait) return;
    if (keep && s < seen + 8) return void((SetCursorPos(s->at.x, s->at.y), g_pointerAt = s->at));
    POINT corner = {0, 0};
    DWORD pid = 0;
    const HWND w = GetForegroundWindow();
    GetWindowThreadProcessId(w, &pid);
    if (pid != GetCurrentProcessId() || !ClientToScreen(w, &corner)) return;
    SetCursorPos(corner.x, corner.y), g_pointerAt = corner;
    return menu_step(0, 1);
  }
  if (!keep) return;
  if (s == seen + 8) s = &seen[next++ % 8];
  s->menu = m, s->at = g_pointerAt;
}
constexpr struct { WORD button; int key; bool again; } kMenuKeys[] = {
    {X_UP, 0x9a, true}, {X_DOWN, 0x9b, true}, {X_LEFT, 0x9c, true}, {X_RIGHT, 0x9d, true}, {X_A, 0x0d, false}, {X_B, 0x1b, false}, {X_START, 0x1b, false}};
WORD menu_buttons(const XPad& p) {  // the stick counts as D-pad
  if (g_letGo) return 0;
  return WORD(p.buttons | (p.ly > 18000 ? X_UP : 0) | (p.ly < -18000 ? X_DOWN : 0) | (p.lx < -18000 ? X_LEFT : 0) | (p.lx > 18000 ? X_RIGHT : 0));
}
void page_pads() {  // our settings: each player in their own column
  static struct { WORD was; DWORD next; } s[2];
  const DWORD now = GetTickCount();
  for (int p = 0; p < 2; p++) {
    const WORD b = menu_buttons(p ? second_pad() : first_pad()), before = s[p].was;
    s[p].was = b;
    for (const auto& k : kMenuKeys) {
      const bool fresh = (b & k.button) && !(before & k.button), again = k.again && (b & before & k.button) && s[p].next && int(now - s[p].next) >= 0;
      if (!g_page || (!fresh && !again)) continue;
      s[p].next = now + (fresh ? 400 : 120);
      page_key(p, k.key);
    }
  }
}
void menu_pad() {
  if (g_letGo && !first_pad().buttons && !second_pad().buttons) g_letGo = false;
  const bool page = g_page;
  page_pads();
  static WORD was = 0;
  static DWORD next = 0;
  const XPad p = g_menuOf2 ? second_pad() : first_pad();
  const WORD b = menu_buttons(p);
  const WORD before = was;
  was = b;
  static bool open = false;
  const bool up = menu_up();
  if (up) pointer_frame((b & ~before) || second_pad().buttons), menu_first();
  if (!up) ask_look();
  if (!up || !open) return void((open = up, next = 0));  // what opened the menu does not count in it
  static WORD was2 = 0;
  const WORD b2 = g_letGo ? 0 : second_pad().buttons, new2 = b2 & ~was2;
  was2 = b2;
  if (page || g_page) return;
  if (ask_pads(b & ~before, new2)) return;
  if (g_lobby.open) {
    const DWORD t = GetTickCount();
    WORD fresh = b & ~before;
    if (fresh) next = t + 400;
    else if (next && int(t - next) >= 0) fresh = b & (X_UP | X_DOWN | X_LEFT | X_RIGHT), next = t + (g_lobby.picking ? 80 : 120);
    return lobby_pads(fresh, new2);
  }
  const DWORD now = GetTickCount();
  for (const auto& k : kMenuKeys) {
    const bool fresh = (b & k.button) && !(before & k.button), again = k.again && (b & before & k.button) && next && int(now - next) >= 0;
    if (!fresh && !again) continue;
    next = now + (fresh ? 400 : 120);
#ifdef WAWSS_TEST
    logf("menu key %x, player %d, catcher %x, menus open %d", k.key, g_menuOf2 + 1, at<int>(0x3058424), at<int>(0x208f150));
#endif
    switch (k.key) {
      case 0x9a: menu_step(0, -1); break;
      case 0x9b: menu_step(0, 1); break;
      case 0x9c: menu_step(-1, 0); break;
      case 0x9d: menu_step(1, 0); break;
      case 0x0d: key_event(200, true), key_event(200, false); break;  // a click
      default: key_event(k.key, true), key_event(k.key, false);
    }
    if (!menu_up()) break;
  }
}
extern "C" int on_pad_key(int down) { return down && menu_up(); }  // the game's own way for buttons: not while a menu is open
__attribute__((naked)) void hook_pad_key() {  // 0x5fa48e: the call of 0x475890, "down" is the 4th on the stack
  __asm__("pushl %ebp; movl %esp, %ebp; pushal; pushl 20(%ebp); call _on_pad_key; addl $4, %esp; testl %eax, %eax; popal; popl %ebp; jnz 1f; pushl $0x475890; ret; 1: ret");
}
char g_playMap[64] = "";
bool g_play = false;  // "-split" behind wawss.exe: player 2 joins every match by themselves, the picture splits
// The film before a mission. For one player the game holds the mission until the film is over or skipped; with player 2 the mission began under it and the film ran on over
// both halves. So it is held here: one picture over the whole screen, and either player goes on with a button.
// The screen it belongs to brings the words spoken and "Press .. to start the mission"; the game closes it when the mission is there, so it is opened again.
// 0x3db3c40 name of the film that runs, 0x3db3d40 of the one asked for, 0x3db3f49: it is over, 0x6ebe20: end it
bool g_brief = false;
void screen_open(int which) { int a = which, d = 0; __asm__ volatile("call *%2" : "+a"(a), "+D"(d) : "r"(0x5d6bd0) : "ecx", "edx", "memory", "cc"); }  // 0: none, 5: the one with the film
void film_frame() {
  static bool ended = false, let = false;
  static DWORD since = 0;
  if (at<int>(0x305842c) != 10 || g_second < 0) return void(ended = g_brief = let = false);
  const char* const name = at<char>(0x3db3c40) ? &at<char>(0x3db3c40) : &at<char>(0x3db3d40);
  const bool runs = !ended && !at<uint8_t>(0x3db3f49) && strstr(name, "_load");
  if (runs != g_brief) logf("film %.40s: %s", name, runs ? "the mission waits" : "over"), since = GetTickCount(), runs && !menu_up() ? screen_open(5) : void();
  g_brief = runs;
  if (!runs) return void(ended = true);  // a film a map shows later is none of this
  bool down = (first_pad().buttons | second_pad().buttons) & 0xf010;  // A, B, X, Y, START
  DWORD owner = 0;
  if (GetWindowThreadProcessId(GetForegroundWindow(), &owner); owner == GetCurrentProcessId())
    for (const int k : {VK_RETURN, VK_SPACE, VK_ESCAPE, VK_LBUTTON}) down |= GetAsyncKeyState(k) < 0;
  if (!down) let = true;
  if ((down && let) || GetTickCount() - since > 180000) reinterpret_cast<void (*)()>(0x6ebe20)(), ended = true, g_brief = false, screen_open(0), logf("film: skipped");
  else if (!menu_up()) ended = true, g_brief = false, logf("film: its screen was closed");
}
void second_pause() {  // START of player 2: the pause menu, for them
  static WORD was = 0;
  static DWORD since = 0;
  const WORD now = second_pad().buttons;
  const bool start = (now & 0x10) && !(was & 0x10);
  was = now;
  if (g_second < 0) return void(g_menuOf2 = false);
  if (g_menuOf2 && !menu_up() && GetTickCount() - since > 500 && !now) g_menuOf2 = false;
  if (start && !g_brief && !menu_up() && !g_menuOf2 && at<int>(0x305842c) == 10) g_menuOf2 = true, since = GetTickCount(), console("togglemenu\n");
}
// Nobody fetches what the server sends to player 2: their pictures are taken where it keeps them. A very large one (Nuketown Remastered: 512 things) is cut into
// parts, and before those are sent, at the pace of a slow line, no new one is made: player 2 stood still, without a gun. So nothing is waited for.
#ifdef WAWSS_TEST
int g_slowLine = 0, g_oneView = 0;
#endif
void no_line() {
#ifdef WAWSS_TEST
  if (g_slowLine) return;
#endif
  if (g_second < 0 || at<int>(client(g_second)) != 4) return;
  const uintptr_t cl = client(g_second);
  if (at<int>(cl + 0x50)) at<int>(cl + 0x50) = at<int>(cl + 0x64) = 0, at<int>(cl + 0x14)++;  // parts not sent yet: done, as 0x678330 ends it
  at<int>(cl + 0x1161c) = 0;                                                                   // when the next picture is due
#ifdef WAWSS_TEST
  if (g_slowLine == 2) return;
#endif
  // The last one has arrived. Without this every picture was packed from nothing instead of what is new in it: 58 pictures a second instead of 136 with 512 things.
  if (at<int>(cl + 0x14) > 1) at<int>(cl + 0xc) = at<int>(cl + 0x14) - 1;
}
// The game pauses only if every client is on this machine (address type 2, 0x635bb0); player 2 has type 0.
int hook_check_paused() {  // 0x636773
  const auto check = reinterpret_cast<int (*)()>(0x635bb0);
  if (g_second < 0 || at<int>(client(g_second)) < 2) return check();
  int& type = at<int>(client(g_second) + 0x24);
  const int was = type;
  type = 2;
  const int paused = check();
  type = was;
  return paused;
}
void pause_frame() {
  static bool ours = false;
  const uintptr_t v = at<uintptr_t>(0x1f552c4), s = at<uintptr_t>(0x1f9645c);  // cl_paused, sv_paused
  if (!v || !s) return;
  if (g_second >= 0 && at<int>(0x305842c) == 10) {
    ours = true;
    at<int>(v + 0x10) = (menu_up() && !ask_open() && !script_menu()) || g_brief;  // while a map asks something its script has to go on
  } else if (ours) {  // after the match it stayed on: the main menu had no music, as sounds rest in a pause
    ours = false;
    at<int>(v + 0x10) = at<int>(s + 0x10) = 0;
  }
  if (g_second < 0 && (g_ownReady || at<uint8_t>(0x4dc2ec4))) own_forget();
}
// The scripts of the campaign still hold all of the console's split screen: straight on to the next mission, leaving out those for one player; nothing of it counts for the player's own
// campaign. They ask IsSplitScreen(), which says no in the PC game whatever is played (0x52d8f0). In a mission for two it says yes, but only about the rules: the same question
// also brings the console's thicker fog, shorter sight, still water and fewer soldiers. coopGame() asks last and gives the answer back: a return stands behind the call
// (0x3bdddd0 is the script's place). At the end of a mission (ui_nextMission) every answer is yes.
extern "C" { int g_splitMission = 0; }
__attribute__((naked)) int bone_place(uintptr_t, uintptr_t, int, float*, float*) {  // 0x442f90: thing, its bones (eax), name (ecx), turned to, place
  __asm__("pushl %ebx; pushl %esi; pushl %edi; pushl %ebp; movl 24(%esp), %eax; movl 28(%esp), %ecx; pushl 36(%esp); pushl 36(%esp); pushl 28(%esp); movl $0x442f90, %edx; call *%edx; addl $12, %esp;"
          "popl %ebp; popl %edi; popl %esi; popl %ebx; ret");
}
// A banzai soldier who has a player on the ground rises some 20 units while he takes aim with the bayonet: made for the eyes of the one lying there. The other player saw him fly. In their
// half he is let down by as much as the lowest part of him is above the ground. Who it is: nothing can hurt him just then, and the one he holds is beside him.
extern "C" void on_soldier(uintptr_t thing) {
  if (!g_splitMission || g_second < 0 || !at<uintptr_t>(0x23d4ae8)) return;
  const int n = at<int>(thing + 0xd0);
  const uintptr_t held = player_state(g_inP2c ? 0 : g_second), soldier = at<uintptr_t>(0x23d4ad8) + uintptr_t(n) * at<int>(0x23d4adc);
  if (n < 4 || n > 1021 || (at<uint32_t>(held + 0xc) & 0x0f880000) != 0x0f880000 || at<uint8_t>(soldier + 0x19b) || at<int>(soldier + 4) != 0x10) return;
  const float x = at<float>(thing + 0x24) - at<float>(held + 0x20), y = at<float>(thing + 0x28) - at<float>(held + 0x24);
  const int slot = at<int16_t>(0x1fe58c8 + uintptr_t(n) * 2);
  if (x * x + y * y > 110 * 110 || slot <= 0) return;
  const uintptr_t body = 0x1f978c8 + uintptr_t(slot) * 0x68;
  float lift = 1000;
  for (int m = 0; m < at<uint8_t>(body + 9); m++) {
    const uintptr_t model = at<uintptr_t>(at<uintptr_t>(body + 0x64) + m * 4);
    for (int i = 0; i < at<uint8_t>(model + 4); i++) {
      const int word = at<uint16_t>(at<uintptr_t>(model + 8) + i * 2);
      const char* name = bones_string(word);
      const float above = !_stricmp(name, "j_ball_le") || !_stricmp(name, "j_ball_ri") ? 2.f : !_stricmp(name, "j_mainroot") ? 8.f : !_stricmp(name, "j_head") ? 6.f : 0;
      float axis[9], place[3];
      if (above > 0 && bone_place(thing, body, word, axis, place)) lift = fminf(lift, place[2] - above - at<float>(thing + 0x2c));
    }
  }
  if (lift < 1 || lift > 60) return;
  at<float>(thing + 0x2c) -= lift;
  at<int>(body + 0x44) = 0;  // the bones were made for the old place
#ifdef WAWSS_TEST
  static DWORD last = 0;
  if (GetTickCount() - last > 150) last = GetTickCount(), logf("banzai soldier %d let down by %.1f in half %d", n, double(lift), g_inP2c + 1);
#endif
}
__attribute__((naked)) void hook_soldier() {  // 0x42b054, instead of 0x42af00: the soldier in esi
  __asm__("pushl $1f; pushl $0x42af00; ret; 1: pushal; pushl %esi; call _on_soldier; addl $4, %esp; popal; ret");
}
// The one on the ground is put 45 units lower, for their own view. In the other half their body lay half in the floor: there it is lifted until hips, back and head lie on it. The floor is
// where they stood last.
extern "C" void on_held(uintptr_t thing) {
  if (!g_splitMission || g_second < 0 || !at<uintptr_t>(0x23d4ae8)) return;
  static float floor_[2];
  const int n = at<int>(thing + 0xd0), who = g_inP2c ? 0 : g_second;
  if (n != who) return;
  const uintptr_t held = player_state(who);
  float& ground = floor_[g_inP2c];
  if ((at<uint32_t>(held + 0xc) & 0x0f880000) != 0x0f880000) return void(ground = at<float>(held + 0x28));
  const int slot = at<int16_t>(0x1fe58c8 + uintptr_t(n) * 2);
  if (slot <= 0 || fabsf(at<float>(held + 0x28) - ground) > 80) return;
  const uintptr_t body = 0x1f978c8 + uintptr_t(slot) * 0x68;
  float lift = 0;
  for (int m = 0; m < at<uint8_t>(body + 9); m++) {
    const uintptr_t model = at<uintptr_t>(at<uintptr_t>(body + 0x64) + m * 4);
    for (int i = 0; i < at<uint8_t>(model + 4); i++) {
      const int word = at<uint16_t>(at<uintptr_t>(model + 8) + i * 2);
      const char* name = bones_string(word);
      const float above = !_stricmp(name, "j_mainroot") || !_stricmp(name, "j_spine4") ? 7.f : !_stricmp(name, "j_head") ? 5.f : 0;
      float axis[9], place[3];
      if (above > 0 && bone_place(thing, body, word, axis, place)) lift = fmaxf(lift, ground + above - place[2]);
    }
  }
#ifdef WAWSS_TEST
  static DWORD last = 0;
  if (GetTickCount() - last > 300) last = GetTickCount(), logf("held player %d lifted by %.1f in half %d", n + 1, double(lift), g_inP2c + 1);
#endif
  if (lift < 0.5f || lift > 60) return;
  at<float>(thing + 0x2c) += lift;
  at<int>(body + 0x44) = 0;
}
__attribute__((naked)) void hook_held() {  // 0x454af9, instead of 0x52d8e0, which does nothing: a player's body in ebx, in its place, not drawn yet
  __asm__("pushal; pushl %ebx; call _on_held; addl $4, %esp; popal; ret");
}
extern "C" int split_answer() {
  const uint8_t* const next = at<const uint8_t*>(0x3bdddd0);  // 5b 01: make it yes or no, return
  static const uintptr_t over = reinterpret_cast<uintptr_t (*)(const char*)>(0x5ede30)("ui_nextMission");
  return g_splitMission && ((next[0] == 0x5b && next[1] == 0x01) || (over && at<int>(over + 0x10)));
}
__attribute__((naked)) void answer_split() { __asm__("call _split_answer; pushl %eax; xorl %eax, %eax; movl $0x69a610, %ecx; call *%ecx; popl %ecx; ret"); }
// SplitViewAllowed(number of the player, 0, time) of the scripts does nothing in the PC game (0x52d8e0). Only our own call counts (900, see scripts.h): the others are for player 1 in scenes that
// both have their own view of.
int script_number(uint32_t which) {  // 0x699c50: instance in eax, which one in ecx
  int r = 0;
  __asm__ volatile("movl $0x699c50, %%edx; call *%%edx" : "=a"(r), "+c"(which) : "a"(0) : "edx", "memory", "cc");
  return r;
}
void give_screen() {
  if (g_second < 0 || script_number(2) != 900) return;
  g_screenOf = script_number(0) == g_second ? 1 : 0, g_screenSince = at<int>(0x351df34);
  logf("the whole screen for player %d", g_screenOf + 1);
}
bool install_give_screen() {
  uintptr_t* const p = reinterpret_cast<uintptr_t*>(0x8dbb14);
  DWORD old;
  if (*p != 0x52d8e0 || !VirtualProtect(p, 4, PAGE_READWRITE, &old)) return false;
  return *p = reinterpret_cast<uintptr_t>(give_screen), VirtualProtect(p, 4, old, &old), true;
}
bool install_split_answer() {
  static const uint8_t was[] = {0x6a, 0x00, 0x31, 0xc0, 0xe8};
  static const uint8_t was2[] = {0x6a, 0x00, 0x33, 0xc0, 0xe8};
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x52d8f0);
  if (memcmp(p, was, 5) && memcmp(p, was2, 5)) return false;
  uint8_t now[5] = {0xe9};
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(answer_split) - (0x52d8f0 + 5));
  memcpy(now + 1, &way, 4);
  DWORD old;
  if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(p, now, 5);
  VirtualProtect(p, 5, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), p, 5), true;
}
// Leviathan ties the players to a camera when both are dead. One who lay on the ground may neither stand nor crouch then, and for that the game ends the match with an error (0x416611);
// it can go on just as well.
bool install_no_stance() {
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x416611);
  if (p[0] != 0x75 || p[1] != 0x0f) return false;
  DWORD old;
  if (!VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &old)) return false;
  *p = 0xeb;
  VirtualProtect(p, 1, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), p, 1), true;
}
// With points counted the game keeps its saves in memory only, as in a match over the net, and "Mission Failed" ended with "savegame 'dummy' not found". Only the saving asks for it
// (0x636a30): in a mission for two it saves as usual.
__attribute__((naked)) void hook_no_files() { __asm__("cmpl $0, _g_splitMission; je 1f; xorl %eax, %eax; ret; 1: pushl $0x874550; pushl $0x636a35; ret"); }
bool install_saves() {
  static const uint8_t was[] = {0x68, 0x50, 0x45, 0x87, 0x00};
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x636a30);
  if (memcmp(p, was, 5)) return false;
  uint8_t now[5] = {0xe9};
  const int32_t way = int32_t(reinterpret_cast<uintptr_t>(hook_no_files) - (0x636a30 + 5));
  memcpy(now + 1, &way, 4);
  DWORD old;
  if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
  memcpy(p, now, 5);
  VirtualProtect(p, 5, old, &old);
  return FlushInstructionCache(GetCurrentProcess(), p, 5), true;
}
// The console's own HUD for two pictures is still among the files of the PC game, unused: ui/hud_splitscreen.txt, with "compass_ss", "stance_ss" and so on. A mission for two gets it
// instead of ui/hud.txt; the name stands in the code at 0x66344b.
void hud_of_missions(bool on) {
  static const char* const plain = reinterpret_cast<const char*>(0x8954c8);
  uint8_t* const p = reinterpret_cast<uint8_t*>(0x66344a);
  if (p[0] != 0x68 || strcmp(plain, "ui/hud.txt")) return logf("the HUD of the missions: FAILED");
  const char* const name = on ? "ui/hud_splitscreen.txt" : plain;
  DWORD old;
  if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return;
  memcpy(p + 1, &name, 4);
  VirtualProtect(p, 5, old, &old);
  FlushInstructionCache(GetCurrentProcess(), p, 5);
}
bool match_for_two();
extern "C" int on_down() {
  const uintptr_t v = match_for_two() ? setting("mapname") : 0;
  return v && at<const char*>(v + 0x10) && !strcmp(at<const char*>(v + 0x10), "pby_fly");
}
bool in_the_boat() { return on_down(); }
// Black Cats: boats for player 2 where the mission has no way for one. A vehicle keeps its place to itself (+0xc0 now, +0xcc before, +0xd8 and +0xe4 the angles) and undoes what a script sets,
// so they are moved here, straight on. The script tells the time, then for each: number, where it began (x, y), where it heads, when.
void sail() {
  if (g_second < 0 || !at<uintptr_t>(0x23d4ad8) || !in_the_boat()) return;
  // The guns at the windows go 24 degrees down. Half a screen shows less of what is below, and boats close by were out of reach: 45 for two. The game reads its weapons anew with every map.
  static int calls = 0;
  if (calls++ % 128 == 0)
    for (int w = 1; w <= at<int>(0x46de3bc) && w < 128; w++)
      if (const uintptr_t d = at<uintptr_t>(0x8f6770 + w * 4); d && at<const char*>(d) && !strncmp(at<const char*>(d), "pby_50cal_", 10) && at<float>(d + 0x8b8) == 24) at<float>(d + 0x8b8) = 45;
  const uintptr_t v = setting("two_sail");
  const char* t = v ? at<const char*>(v + 0x10) : nullptr;
  int now = 0, used = 0;
  if (!t || sscanf(t, "%d%n", &now, &used) < 1 || now <= 0) return;
  int thing, x, y, heads, began;
  for (t += used; sscanf(t, "%d %d %d %d %d%n", &thing, &x, &y, &heads, &began, &used) == 5; t += used) {
    if (thing < 1 || thing > 1022) return;
    const uintptr_t a = at<uintptr_t>(at<uintptr_t>(0x23d4ad8) + uintptr_t(thing) * at<int>(0x23d4adc) + 0x18c);
    if (!a) continue;
    const float r = float(heads) * 3.14159265f / 180, f[3] = {cosf(r), sinf(r), 0}, o[3] = {float(x), float(y), 64};
    for (int i = 0; i < 3; i++) {
      at<float>(a + 0xcc + i * 4) = o[i] + f[i] * 0.16f * float(now - began), at<float>(a + 0xc0 + i * 4) = o[i] + f[i] * 0.16f * float(now + 50 - began);
      at<float>(a + 0xd8 + i * 4) = at<float>(a + 0xe4 + i * 4) = i == 1 ? float(heads) : 0;
    }
  }
}
uintptr_t setting(const char* name);
void start_match(const char* map) {
  char t[500];
  const bool mission = is_mission(map) && mod_now().empty();
  g_splitMission = mission && match_for_two();
  hud_of_missions(g_splitMission);
  snprintf(t, sizeof t, "exec default_controller.cfg\nset onlinegame 0\nset systemlink 0\nset zombiemode %d\nset arcademode %d\nset sv_maxclients 4\nset party_joinInProgressAllowed 1\nmap %s\n", strstr(map, "zombie") || !mod_now().empty(), g_splitMission && g_set.scoring, map);
  if (g_splitMission) {  // read-only for the console, which refused it without a word: every mission was on Regular. The value and the one waiting for the next map
    if (const uintptr_t skill = setting("g_gameskill"); skill && at<uint8_t>(skill + 10) == 5) at<int>(skill + 0x10) = at<int>(skill + 0x20) = g_set.skill;
    else logf("the difficulty: FAILED");
  }
  g_play = true;
  settings_apply();
  logf("starting %s", map);
  console(t);
}
uintptr_t setting(const char* name) { return reinterpret_cast<uintptr_t (*)(const char*)>(0x5ede30)(name); }  // a setting of the game, value at +0x10
bool second_awaited() {
  static DWORD since = 0, last = 0;
  if (!g_play || g_second >= 0 || !(g_playMap[0] || g_lobby.playing)) return false;
  const DWORD now = GetTickCount();
  if (now - last > 5000) since = now;
  last = now;
  return now - since < 15000;  // should they not come, it goes on without them
}
// At its first start the game measures the PC and chooses what to show. It cannot make sense of today's processors (0.03 GHz, it says) and switches off shadows,
// glow, shine and distortion, all of which the console has. Seen to once; whoever switches them off afterwards has it their way.
void looks_frame() {
  if (g_set.looks || !main_menu()) return;
  g_set.looks = true;
  const uintptr_t speed = setting("sys_configureGHz");
  static const char* const names[] = {"sm_enable", "r_glow_allowed", "r_specular", "r_distortion"};
  int off = 0;
  for (const char* n : names)
    if (const uintptr_t v = setting(n)) off += !at<uint8_t>(v + 0x10);
  const bool wrong = speed && at<float>(speed + 0x10) < 1.5f && off >= 3;
  logf("graphics: the game took this for a PC of %.2f GHz, %d of 4 effects off%s", speed ? double(at<float>(speed + 0x10)) : 0., off, wrong ? ": on now" : "");
  if (wrong)
    for (const char* n : names) {
      char t[60];
      snprintf(t, sizeof t, "seta %s 1\n", n);
      console(t);
    }
  settings_save();
}
// Nacht der Untoten Reimagined: outdoors the shine on hands and guns is glaring gold and red, for both players; without it they look as they should. Only the drawing is told so (its
// two places read the setting through this pointer), the setting itself, which the game saves for all maps, stays as it is.
void no_shine() {
  static uint32_t none[0x5c / 4];
  static uintptr_t real = 0;
  uintptr_t& use = at<uintptr_t>(0x42b6f6c);
  const uintptr_t v = at<int>(0x305842c) > 2 ? setting("mapname") : 0;
  const bool want = v && at<const char*>(v + 0x10) && !_stricmp(at<const char*>(v + 0x10), "nacht_reimagined");
  const uintptr_t off = reinterpret_cast<uintptr_t>(none);
  if (want && use && use != off) {
    real = use;
    memcpy(none, reinterpret_cast<void*>(real), sizeof none);
    reinterpret_cast<uint8_t*>(none)[0x10] = 0;
    use = off;
    logf("shine off in this map");
  } else if (!want && use == off) {
    use = real;
    logf("shine as set again");
  }
}
// The name over the partner's head, in a mission for two: on the console much smaller (measured in a video), and the same near and far.
void names_small() {
  static const struct { const char* name; float now; bool times; } sizes[] = {{"cg_overheadNamesSize", 0.4f, true}, {"cg_overheadRankSize", 0.4f, true}, {"cg_overheadNamesFarScale", 1, false}};
  static uintptr_t at_[3] = {};
  static float was[3] = {};
  static bool small = false;
  const bool want = g_splitMission && g_views > 1;
  if (want == small) return;
  small = want;
  for (int i = 0; i < 3; i++) {
    if (!at_[i]) at_[i] = setting(sizes[i].name);
    if (!at_[i]) continue;
    float& v = at<float>(at_[i] + 0x10);
    if (want) was[i] = v, v = sizes[i].times ? v * sizes[i].now : sizes[i].now;
    else v = was[i];
    logf("%s: %.2f", sizes[i].name, double(v));
  }
}
// The song of the main menu goes on in a match if a map begins while the menu is still opening: the game ends all sounds before the song has begun.
void menu_song() {
  const bool below = covered() && !mod_now().empty();  // the song of a mod's menu that is not to be seen
  if (at<int>(0x305842c) != 10 && !below) return;
  for (int i = 0x3c; i < 0x3c + at<int>(0x4dca39c) && i < 0x50; i++) {  // the voices for music and other long sounds
    const uintptr_t sound = at<uintptr_t>(0x4dc3348 + i * 0x18c);
    if (!sound || !at<const char*>(sound) || strcmp(at<const char*>(sound), "music_mainmenu")) continue;
    if (static DWORD said = 0; !said || GetTickCount() - said > 10000) said = (GetTickCount() - 1) | 1, logf("the song of the menu %s (voice %d)", below ? "of a mod" : "was still on", i);
    reinterpret_cast<void (*)(int)>(0x6bb920)(i);
  }
}
// To save work the game leaves out effects that begin out of sight, and judges that by the last camera, which is that of player 2: hits of player 1 left no
// hole and no dust unless player 2 looked there, too. In split screen every effect begins.
void effects_begin() {
  if (g_views < 2) g_fxBoth = 0;
#ifdef WAWSS_TEST
  if (const int used = at<int>(0x16d7100 + 0x1b8) - at<int>(0x16d7100 + 0x1b0); used > g_fxMost) g_fxMost = used;
#endif
  static int was[2] = {-1, -1};
  constexpr uintptr_t kCull[2] = {0x16a3b98, 0x16a2068};  // parts of an effect, whole effects
  for (int i = 0; i < 2; i++) {
    const uintptr_t v = at<uintptr_t>(kCull[i]);
    if (!v) continue;
    uint8_t& now = at<uint8_t>(v + 0x10);
    if (g_views > 1 && was[i] < 0) logf("effects out of sight left out (%s): %d", at<const char*>(v), now), was[i] = now;
#ifdef WAWSS_TEST
    const bool all = g_fxAll;
#else
    constexpr bool all = false;
#endif
    if (g_views > 1) now = uint8_t(g_fxOutOfSight && !all ? was[i] : 0);
    else if (was[i] >= 0) now = uint8_t(was[i]), was[i] = -1;
  }
}
#ifdef WAWSS_TEST
// who takes the large pieces of memory
extern "C" { void* g_ntAlloc = nullptr; }
void heaps_tell() {
  HANDLE h[64];
  const DWORD n = GetProcessHeaps(64, h);
  for (DWORD i = 0; i < n && i < 64; i++) {
    PROCESS_HEAP_ENTRY e{};
    size_t busy = 0, empty = 0, count = 0, segments = 0, large = 0;
    HeapLock(h[i]);
    while (HeapWalk(h[i], &e)) {
      if (e.wFlags & PROCESS_HEAP_REGION) segments += e.Region.dwCommittedSize + e.Region.dwUnCommittedSize;
      else if (e.wFlags & PROCESS_HEAP_UNCOMMITTED_RANGE) continue;
      else if (e.wFlags & PROCESS_HEAP_ENTRY_BUSY) busy += e.cbData, count++, large += e.cbData > 60000 ? e.cbData : 0;
      else empty += e.cbData;
    }
    HeapUnlock(h[i]);
    if (segments > 3000000) logf("heap %u%s: takes %u MB, in use %u MB (%u pieces, large ones %u MB), empty %u MB", unsigned(i), h[i] == GetProcessHeap() ? " (of the program)" : "", unsigned(segments >> 20), unsigned(busy >> 20), unsigned(count), unsigned(large >> 20), unsigned(empty >> 20));
  }
}
using NtAlloc_t = LONG(NTAPI*)(HANDLE, void**, ULONG_PTR, SIZE_T*, ULONG, ULONG);
LONG NTAPI nt_alloc(HANDLE p, void** base, ULONG_PTR bits, SIZE_T* size, ULONG type, ULONG protect) {
  const SIZE_T want = size ? *size : 0;
  const bool fresh_ = base && !*base;
  const LONG r = reinterpret_cast<NtAlloc_t>(g_ntAlloc)(p, base, bits, size, type, protect);
  static thread_local bool inside = false;
  if (want >= 8000000 && fresh_ && !inside && r >= 0) {
    inside = true;
    char t[900] = "";
    const auto tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const auto end = static_cast<const uintptr_t*>(tib->StackBase);
    char before[MAX_PATH] = "";
    int n = 0, seen = 0;
    for (const uintptr_t* a = reinterpret_cast<const uintptr_t*>(&base); a < end && n < 16 && seen < 6000; a++, seen++) {
      const uintptr_t v = *a;
      HMODULE m = nullptr;
      if (v < 0x401000 || v > 0x7fff0000 || !GetModuleHandleExA(6, reinterpret_cast<const char*>(v), &m) || !m) continue;
      MEMORY_BASIC_INFORMATION mi;
      if (!VirtualQuery(reinterpret_cast<void*>(v - 7), &mi, sizeof mi) || !(mi.Protect & 0xf0)) continue;
      const auto c = reinterpret_cast<const uint8_t*>(v);
      if (c[-5] != 0xe8 && c[-2] != 0xff && c[-3] != 0xff && c[-6] != 0xff) continue;
      char name[MAX_PATH] = "";
      GetModuleFileNameA(m, name, sizeof name);
      const char* s = strrchr(name, '\\');
      s = s ? s + 1 : name;
      if (!strcmp(s, before) && _stricmp(s, "CoDWaW_game.exe")) continue;
      strcpy(before, s);
      snprintf(t + strlen(t), sizeof t - strlen(t), " %s+%x", s, unsigned(v - uintptr_t(m))), n++;
    }
    logf("MEM %u KB, type %lx, by%s", unsigned(want >> 10), type, t);
    inside = false;
  }
  return r;
}
#endif
void hud_stays() {  // the game takes ammo and grenades off the screen after a while; not in split screen
  static uintptr_t v[2] = {};
  static float was[2] = {-1, -1};
  if (!v[0]) v[0] = setting("hud_fade_ammodisplay"), v[1] = setting("hud_fade_offhand");
  for (int i = 0; i < 2; i++) {
    if (!v[i]) continue;
    float& now = at<float>(v[i] + 0x10);
    if (g_views > 1 && now != 0) was[i] = now, now = 0;
    if (g_views < 2 && was[i] >= 0) now = was[i], was[i] = -1;
  }
}
#ifdef WAWSS_TEST
// "!compare 1": what each player has in hand (server, client game), hands hidden, kind, view, height; a line for each change. Player 1 is right, player 2 should be the same.
bool g_compare = false;
int g_handsTest = 0, g_handsWho = 0, g_hideNow = -1;
void hands_test() {
  if (g_hideNow >= 0 && g_ownReady) at<int>(0x352b6d8) = in<int>(g_own, kOwn[0].size + (0x352b6d8 - 0x351df24)) = g_hideNow, g_hideNow = -1;
  static int n = 0;
  if (!g_handsTest || g_second < 0 || !g_ownReady || ++n % g_handsTest) return;
  const int hidden = (n / g_handsTest) & 1;
  if (g_handsWho & 1) at<int>(0x352b6d8) = hidden;
  if (g_handsWho & 2) in<int>(g_own, kOwn[0].size + (0x352b6d8 - 0x351df24)) = hidden;
}
void compare_frame() {
  if (!g_compare || g_second < 0 || !at<uintptr_t>(0x23d4ae8) || !g_ownReady) return;
  static std::string last[2];
  static int heard = -1;  // player 1's own messages, without the settings
  const uintptr_t one = client(0);
  const int newest = at<int>(one + 0x443c * 4);
  if (heard < 0 || newest - heard > 127) heard = newest;
  while (heard < newest) {
    const auto text = reinterpret_cast<const char*>(one + 0x33c * 4 + (++heard & 0x7f) * 0x208);
    if (*text != 'v') logf("to player 1: %.120s", text);
  }
  static const DWORD start = GetTickCount();
  for (int k = 0; k < 2; k++) {
    const uintptr_t ps = player_state(k ? g_second : 0);
    const uintptr_t mine = k ? reinterpret_cast<uintptr_t>(g_own) + kOwn[0].size : 0x351df24;
    const auto cg = [&](uintptr_t a) { return at<int>(mine + (a - 0x351df24)); };
    char t[200];
    snprintf(t, sizeof t, "kind %d gun %d shown %d (wanted %d) hidden %d view %d %d shock %d type %d on %d", at<int>(ps + 4), at<int>(ps + 0x104), cg(0x351e054), cg(0x352b584), cg(0x352b6d8),
             int(remainderf(at<float>(ps + 0x124), 360) / 10) * 10, int(remainderf(at<float>(ps + 0x128), 360) / 10) * 10,
             at<int>(ps + 0x918), cg(0x35303b0) ? at<int>(uintptr_t(cg(0x35303b0)) + 0x10) : -1, cg(0x35303cc));
    static DWORD told[2];
    if (GetTickCount() - told[k] > 400) {
      told[k] = GetTickCount();
      const auto cf = [&](uintptr_t a) { return double(at<float>(mine + (a - 0x351df24))); };
      logf("colour p%d: film %d %.2f %.2f %.2f, %.2f %.2f %.2f, %.2f %.2f %.2f; shock from %d for %d at %d, left %d, seconds %d, blur %.2f %.2f, bits %x kinds %d %d %d", k + 1, cg(0x35203e5) & 255, cf(0x35203d8), cf(0x35203dc), cf(0x35203e0),
           cf(0x35203c0), cf(0x35203c4), cf(0x35203c8), cf(0x35203cc), cf(0x35203d0), cf(0x35203d4), cg(0x35303b4), cg(0x35303b8), cg(0x351df34), cg(0x35303b4) + cg(0x35303b8) - cg(0x351df34), at<int>(ps + 0x920), cf(0x35303c0), cf(0x35203b8), cg(0x351df60),
           k ? -1 : at<uint8_t>(0x35d0d60), k ? -1 : at<uint8_t>(0x35d0d61), k ? -1 : at<uint8_t>(0x35d0d62));
    }
    if (last[k] != t) last[k] = t, logf("compare p%d %.2f: %s, height %.0f", k + 1, (GetTickCount() - start) / 1000., t, double(at<float>(ps + 0x28)));
  }
}
#endif
bool in_second_half() { return g_inP2c; }
bool match_for_two() { return g_playMap[0] || g_lobby.playing; }
void every_frame() {
#ifdef WAWSS_TEST
  compare_frame();
  extern volatile LONG g_beat;
  InterlockedIncrement(&g_beat);
  hands_test();
#endif
  textures_frame();
  hud_stays();
  effects_begin();
  menu_song();
  no_line();
  looks_frame();
  aim_apply(0);
  pads_poll();
  film_frame();
  if (menu_up() || g_brief)  // what is down when a menu closes counts in the game only after it was let go: A resumed and jumped
    for (int i = 0; i < 2; i++) g_heldFromMenu[i] = (i ? second_pad() : first_pad()).buttons;
  pause_frame();
  second_pause();
  menu_pad();
  rumble_frame();
  if (g_play) {
    // "-map NAME": straight into it, once the menu has been there for a while (what is asked for earlier gets lost)
    static DWORD menu = 0;
    static bool started = false;
    static int told = -1;
    // without 9Ex nobody tells of a new device: the menus are gone for a moment then
    if (static bool gone = false; gone != !(at<int>(0x3058424) & 0x10)) gone = !gone, gone && at<int>(0x305842c) <= 2 && !g_d3d[T_CREATE] ? pictures_forget() : void();
    if (const int s = at<int>(0x305842c) * 0x10000 + at<int>(0x3058424); s != told) told = s, logf("state %d, keys %x, map \"%s\"", s >> 16, s & 0xffff, g_playMap);
    started |= g_modWait.on;
    if (!started) {
      if (at<int>(0x305842c) > 2 || !(at<int>(0x3058424) & 0x10)) menu = 0;
      else if (!menu) menu = (GetTickCount() - 1) | 1;
      else if (static bool fitted = false; !fitted && GetTickCount() - menu > 1500) {  // the saved size may be that of another screen
        fitted = true, menu = 0;
        DEVMODEA d{};
        d.dmSize = sizeof d;
        const int w = at<int>(0x3bed830), h = at<int>(0x3bed834);
        if (EnumDisplaySettingsA(nullptr, ENUM_REGISTRY_SETTINGS, &d) && !strstr(GetCommandLineA(), "r_mode") && (int(d.dmPelsWidth) != w || int(d.dmPelsHeight) != h)) {
          logf("the picture is %d x %d, the screen %lu x %lu, %lu Hz", w, h, d.dmPelsWidth, d.dmPelsHeight, d.dmDisplayFrequency);
          char t[200];
          snprintf(t, sizeof t, "set r_fullscreen 1\nset r_mode %lux%lu\nset r_displayRefresh \"%lu Hz\"\nvid_restart\n", d.dmPelsWidth, d.dmPelsHeight, d.dmDisplayFrequency);
          console(t);
        }
      } else if (GetTickCount() - menu > 4000) {
        started = true;
        if (g_playMap[0]) start_match(g_playMap);
        else lobby_open();
      }
    }
    const bool match = at<int>(0x234fc08) == 2 && at<int>(client(0)) == 4;
    if (const int s = at<int>(0x305842c); g_splitMission && s >= 5 && s < 9) {  // the next mission loads: it is not at its end
      if (static const uintptr_t v = setting("ui_nextMission"); v) at<int>(v + 0x10) = 0;
      if (static const uintptr_t v = setting("arcademode"); v && at<uint8_t>(v + 10) == 0) at<uint8_t>(v + 0x10) = g_set.scoring;  // the game takes it back at every start that is not online
    }
    static bool was = false;
    if (match && !was && g_second < 0 && (g_playMap[0] || g_lobby.playing)) g_joinSoon = true;
    if (match && !was)
      if (const uintptr_t v = setting("mapname"); v && at<const char*>(v + 0x10)) tunes_prepare(at<const char*>(v + 0x10));
    if (!match) tunes_end();
    g_tunePause = menu_up();
    dogs_frame();
    names_small();
    no_shine();
    if (static const uintptr_t v = setting("snd_volume"); v) g_tuneVolume = at<float>(v + 0x10);
    static bool played = false;
    played |= match || (g_lobby.playing && at<int>(0x305842c) > 2);  // or it was loading and broke off with an error
    if (g_modWait.on && at<int>(0x305842c) <= 2 && GetTickCount() - g_modWait.asked > 1500) {  // the menu has to be back, and to have settled
      if (!(at<int>(0x3058424) & 0x10) || _stricmp(mod_now().c_str(), g_modWait.mod.c_str()) || (!mod_there(!g_modWait.mod.empty()) && GetTickCount() - g_modWait.asked < 90000)) g_modWait.ready = 0;
      else if (!g_modWait.ready) g_modWait.ready = (GetTickCount() - 1) | 1;
      else if (GetTickCount() - g_modWait.ready > 2500) {
        g_modWait.on = false;
#ifdef WAWSS_TEST
        std::string zones;
        for (int i = 1; i <= 32; i++)
          if (const auto z = reinterpret_cast<const char*>(0xd04cb0 + i * 0x4c); *z) zones += std::string(" ") + z;
        logf("files in memory:%.400s; reading %d", zones.c_str(), at<uint8_t>(0x9bd454));
#endif
        if (g_modWait.map.empty()) lobby_open();
        else start_match(g_modWait.map.c_str());
      }
    }
    static bool again = false;
    if (match) again = g_scriptError = false;
    if (g_scriptError && !again && !match && g_lobby.playing && main_menu() && !g_modWait.on) {  // once more, before anybody is told
      again = true, g_scriptError = played = false;
      logf("the start failed: once more");
      mod_load(std::string(g_modWait.mod), std::string(g_modWait.map));
    }
    const uintptr_t inFront = front_menu();
    const char* const frontName = inFront ? at<const char*>(inFront) : nullptr;
    if (played && main_menu() && !g_playMap[0] && !(frontName && strstr(frontName, "error"))) {  // an error is read first
      played = g_lobby.playing = false;
      if (mod_now().empty()) lobby_open();
      else mod_load("", "");  // the lobby is made of the game's own menus
    }  // back where the match began
    was = match;
    g_views = g_second >= 0 && !g_brief ? 2 : 1;
  }
  second_player();
  sail();
#ifdef WAWSS_TEST
  mailbox();
  if (static int was = 0; g_healthLog && at<uintptr_t>(0x23d4ad8)) {
    const int h = at<int>(at<uintptr_t>(0x23d4ad8) + 0x1c8), m = at<int>(at<uintptr_t>(0x23d4ad8) + 0x1cc);
    if (h * 1000 + m != was) was = h * 1000 + m, logf("health of player 1: %d of %d", h, m);
  }
  if (static DWORD film = 0; at<int>(0x305842c) == 1 && GetTickCount() - film > 700) film = GetTickCount(), key_event(0x1b, true), key_event(0x1b, false);  // tests skip the film at the start
  strong_frame();
#endif
}
// The main loop asks Windows for messages once per picture: a place to work from until the game's own loop is hooked.
using PeekMessage_t = BOOL(WINAPI*)(MSG*, HWND, UINT, UINT, UINT);
PeekMessage_t g_peek = nullptr;
DWORD g_mainThread = 0;
DWORD first_thread() {  // the one the program began with runs the main loop; others ask for messages too, while files load
  DWORD id = 0;
  ULONGLONG oldest = ~0ull;
  const HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  THREADENTRY32 e{sizeof e};
  for (BOOL ok = Thread32First(all, &e); ok; ok = Thread32Next(all, &e)) {
    if (e.th32OwnerProcessID != GetCurrentProcessId()) continue;
    const HANDLE t = OpenThread(THREAD_QUERY_INFORMATION, FALSE, e.th32ThreadID);
    FILETIME made, x, y, z;
    if (t && GetThreadTimes(t, &made, &x, &y, &z)) {
      const ULONGLONG at = ULONGLONG(made.dwHighDateTime) << 32 | made.dwLowDateTime;
      if (at < oldest) oldest = at, id = e.th32ThreadID;
    }
    if (t) CloseHandle(t);
  }
  CloseHandle(all);
  return id;
}
BOOL WINAPI hook_peek(MSG* m, HWND w, UINT a, UINT b, UINT remove) {
  const BOOL r = g_peek(m, w, a, b, remove);
  if (!r) {
    static bool said = false;
    if (!said) said = true, logf("first asked for messages by thread %lu, the program's own is %lu", GetCurrentThreadId(), g_mainThread);
    if (GetCurrentThreadId() == g_mainThread) every_frame();
  }
  return r;
}
bool hook_import(const char* dll, const char* name, void* hook, void** original) {
  auto base = reinterpret_cast<uint8_t*>(0x400000);
  auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
  const auto real = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleA(dll), name));
  // Steam's wrapper keeps the program's own list of imports out of the header: look for the pointer itself in .rdata.
  for (auto p = reinterpret_cast<void**>(0x7eb000); p < reinterpret_cast<void**>(0x7ec000); p++)
    if (real && *p == real) {
      DWORD old;
      VirtualProtect(p, 4, PAGE_READWRITE, &old);
      *original = real;
      *p = hook;
      VirtualProtect(p, 4, old, &old);
      return true;
    }
  (void)nt;
  return false;
}

#ifdef WAWSS_TEST
// Stands the game still for half a second in a match, where? The main thread and the one that draws are looked at.
volatile LONG g_beat = 0;
void where_is(DWORD id, const char* who) {
  const HANDLE t = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, id);
  if (!t) return;
  CONTEXT c{};
  c.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
  uint32_t s[700] = {};
  SuspendThread(t);
  const bool ok = GetThreadContext(t, &c) && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(c.Esp), s, sizeof s, nullptr);
  ResumeThread(t);
  CloseHandle(t);
  if (!ok) return;
  char line[900] = "";
  int k = 0;
  const auto say = [&](uint32_t a, int at) {
    HMODULE m = nullptr;
    char f[MAX_PATH] = "";
    if (a < 0x10000 || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(uintptr_t(a)), &m)) return;
    MEMORY_BASIC_INFORMATION i;
    if (!VirtualQuery(reinterpret_cast<void*>(uintptr_t(a)), &i, sizeof i) || !(i.Protect & 0xf0)) return;
    GetModuleFileNameA(m, f, sizeof f);
    const char* n = strrchr(f, '\\');
    if (k++ < 26 && strlen(line) < 850) snprintf(line + strlen(line), sizeof line - strlen(line), " %.12s+%x", n ? n + 1 : f, unsigned(a - uintptr_t(m)));
    (void)at;
  };
  say(uint32_t(c.Eip), -1);
  for (int i = 0; i < 700; i++) say(s[i], i);
  logf("STILL %s:%s", who, line);
}
DWORD WINAPI watch_thread(void*) {
  for (LONG last = 0, same = 0;; Sleep(100)) {
    const LONG now = g_beat;
    same = now == last ? same + 1 : 0, last = now;
    if ((same == 5 || same == 15) && now && at<int>(0x305842c) == 10) where_is(g_mainThread, "main"), where_is(at<DWORD>(0x1ff51cc), "second");
  }
}
#endif
DWORD WINAPI init(void*) {
  logf("wawss, pid %lu, %s", GetCurrentProcessId(), at<uint32_t>(0x594200) == 0x68575655 ? "known version" : "UNKNOWN VERSION");
  AddVectoredExceptionHandler(1, on_crash);
  logf("controller: %s", hook_import("XINPUT1_3.dll", reinterpret_cast<const char*>(2), reinterpret_cast<void*>(hook_xget), reinterpret_cast<void**>(&g_xget)) ? "ok" : "FAILED");
  static const uint8_t expected[] = {0xa1, 0x48, 0x83, 0x05, 0x03};
  logf("waiting for player 2: %s", detour(0x52e910, expected, sizeof expected, reinterpret_cast<void*>(hook_expected), &g_expectedOn) ? "ok" : "FAILED");
  logf("ammo and points: %s", install_hud() ? "ok" : "FAILED");
  logf("effects at the guns: %s", install_effects() ? "ok" : "FAILED");
  logf("description of the controller: %s", hook_import("XINPUT1_3.dll", reinterpret_cast<const char*>(4), reinterpret_cast<void*>(hook_xcaps), reinterpret_cast<void**>(&g_xcaps)) ? "ok" : "FAILED");
  pads_init();
  settings_load();
  g_ownSens = g_set.sens[0] != 4 || g_set.invert[0];
  CloseHandle(CreateThread(nullptr, 0, rumble_thread, nullptr, 0, nullptr));
#ifdef WAWSS_TEST
  CloseHandle(CreateThread(nullptr, 0, watch_thread, nullptr, 0, nullptr));
#endif
  CloseHandle(CreateThread(nullptr, 0, filter_thread, nullptr, 0, nullptr));
  logf("settings page: %s", install_page() ? "ok" : "FAILED");
  logf("button pictures: %s", install_buttons() ? "ok" : "FAILED");
  g_play = strstr(GetCommandLineA(), "-split") != nullptr;
#ifdef WAWSS_TEST
  if (const char* ms = getenv("WAWSS_LIMIT")) {  // how long a script may run without a wait
    DWORD old;
    if (at<uint32_t>(0x6962e9) == 2500 && VirtualProtect(reinterpret_cast<void*>(0x6962e9), 4, PAGE_EXECUTE_READWRITE, &old)) at<int>(0x6962e9) = atoi(ms), logf("scripts may run %s ms", ms);
  }
  if (getenv("WAWSS_MEM")) {
    auto* const at_ = reinterpret_cast<uint8_t*>(GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtAllocateVirtualMemory"));
    uint8_t first[5];
    memcpy(first, at_, 5);
    logf("watching memory: %d", detour(uintptr_t(at_), first, 5, reinterpret_cast<void*>(nt_alloc), &g_ntAlloc));
  }
#endif
  limits_raise();
  logf("one copy of each picture: %s", install_textures() ? "ok" : "no");
  if (const char* m = strstr(GetCommandLineA(), "-map\" \"")) sscanf(m + 7, "%63[A-Za-z0-9_]", g_playMap);
#ifdef WAWSS_TEST
  patch_call(0x6366a9, 0x639bd0, reinterpret_cast<void*>(timed_send)), patch_call(0x636681, 0x639bd0, reinterpret_cast<void*>(timed_send));
#endif
  logf("picture: %s", patch_call(0x478d71, 0x4621e0, reinterpret_cast<void*>(hook_draw)) && patch_call(0x462918, 0x438b10, reinterpret_cast<void*>(hook_scene)) &&
                                patch_call(0x44ca17, 0x6f6160, reinterpret_cast<void*>(hook_plain_text)) && patch_call(0x5b61dd, 0x6f6020, reinterpret_cast<void*>(hook_glow_text)) && patch_call(0x5b6223, 0x6f6160, reinterpret_cast<void*>(hook_plain_text)) && patch_call(0x42d1a5, 0x5acf20, reinterpret_cast<void*>(hook_reload)) && patch_call(0x43d7b5, 0x43d3e0, reinterpret_cast<void*>(hook_scope)) && patch_call(0x43e154, 0x43d3e0, reinterpret_cast<void*>(hook_scope)) &&
                                patch_call(0x5fa48e, 0x475890, reinterpret_cast<void*>(hook_pad_key)) && patch_call(0x4622e1, 0x674480, reinterpret_cast<void*>(hook_snapshots)) && patch_call(0x462498, 0x461170, reinterpret_cast<void*>(hook_anims)) &&
                                patch_call(0x6dd33f, 0x6dc4e0, reinterpret_cast<void*>(hook_sheet)) && patch_call(0x6e8a09, 0x6e81b0, reinterpret_cast<void*>(hook_view_flat)) && patch_call(0x6fc112, 0x6e8b90, reinterpret_cast<void*>(on_prepare)) && patch_call(0x6fc4f8, 0x6e8b90, reinterpret_cast<void*>(on_prepare)) &&
                                patch_call(0x6e858d, 0x72bb30, reinterpret_cast<void*>(hook_clear)) && patch_call(0x6e8439, 0x72bb30, reinterpret_cast<void*>(hook_clear_depths)) && put_lock_batches() ? "ok" : "FAILED");
  g_mainThread = first_thread();
  logf("things in use: %s", install_give_up() ? "ok" : "FAILED");
  logf("sounds know one client: %s", one_client_of_sounds() ? "ok" : "FAILED");
  logf("aiming ends a sprint: %s", aiming_ends_sprint() ? "ok" : "FAILED");
  logf("score board: %s", score_board_patch() ? "ok" : "FAILED");
  logf("more lit scenery: %s", more_lit_scenery() ? "ok" : "FAILED");
  logf("bones for players: %s", install_bones() ? "ok" : "FAILED");
  logf("special things share a place: %s", share_specials() ? "ok" : "FAILED");
  logf("hands without a model: %s", install_no_hands() ? "ok" : "FAILED");
  logf("effects given up: %s", install_effect_gone() ? "ok" : "FAILED");
  logf("the split screen of the missions: %s", install_split_answer() ? "ok" : "FAILED");
  logf("the whole screen at the end: %s", install_give_screen() ? "ok" : "FAILED");
  logf("menus of a map: %s", install_menu_close() ? "ok" : "FAILED");
  logf("tied while lying: %s", install_no_stance() ? "ok" : "FAILED");
  logf("saves with points: %s", install_saves() ? "ok" : "FAILED");
  logf("sounds in the format of Windows: %s", install_sounds() ? "ok" : "FAILED");
  logf("sounds of the menus: %s", install_menu_sound() ? "ok" : "FAILED");
  logf("nobody drowns at the start: %s", patch_call(0x4e8aab, 0x4e7210, reinterpret_cast<void*>(hook_breath)) ? "ok" : "FAILED");
  logf("shots of a machine gun on its stand start at the eye: %s", patch_call(0x568822, 0x5684f0, reinterpret_cast<void*>(hook_gun_turned)) ? "ok" : "FAILED");
  logf("a mounted gun is turned by its own player: %s", patch_call(0x44106d, 0x440e50, reinterpret_cast<void*>(hook_gun_look)) && patch_call(0x672cc0, 0x440e50, reinterpret_cast<void*>(hook_gun_look)) ? "ok" : "FAILED");
  logf("a banzai soldier stays on the ground: %s", patch_call(0x42b054, 0x42af00, reinterpret_cast<void*>(hook_soldier)) ? "ok" : "FAILED");
  logf("the one a banzai soldier holds lies on the floor: %s", patch_call(0x454af9, 0x52d8e0, reinterpret_cast<void*>(hook_held)) ? "ok" : "FAILED");
  logf("far things stay: %s", patch_call(0x6ded6b, 0x6de9d0, reinterpret_cast<void*>(hook_far)) ? "ok" : "FAILED");
  bool reloads = patch_call(0x448ea7, 0x448640, reinterpret_cast<void*>(hook_reload_sound));
  for (const uintptr_t site : {0x448dd6, 0x448e11, 0x448e4c, 0x448e87}) reloads = patch_call(site, 0x662ff0, reinterpret_cast<void*>(hook_reload_other)) && reloads;
  logf("one sound for a reload: %s", reloads ? "ok" : "FAILED");
  logf("no made up commands for player 2: %s", patch_call(0x6360bb, 0x635df0, reinterpret_cast<void*>(hook_made_up)) ? "ok" : "FAILED");
  logf("the saved picture: %s", install_save() ? "ok" : "FAILED");
  logf("once per picture: %s", install_once() ? "ok" : "FAILED");
  logf("main loop: %s", hook_import("user32.dll", "PeekMessageA", reinterpret_cast<void*>(hook_peek), reinterpret_cast<void**>(&g_peek)) ? "ok" : "FAILED");
  return 0;
}
BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void*) {
  if (reason != DLL_PROCESS_ATTACH) return TRUE;
  DisableThreadLibraryCalls(self);
  InitializeCriticalSection(&g_logLock);
  GetModuleFileNameA(self, g_dir, sizeof g_dir);
  if (char* s = strrchr(g_dir, '\\')) s[1] = 0;
  char path[MAX_PATH + 20];
  snprintf(path, sizeof path, "%swawss.log", g_dir);
  g_log = fopen(path, "w");
  init(nullptr);
  return TRUE;
}
