// The maps to choose from: the game's four, then every custom map in the player's mods folder (that of the game: ..\Activision\CoDWaW\mods\NAME, with mod.ff,
// MAP.ff and mod.arena, which has the map's title). A custom map runs only while its mod is loaded: the game sets everything up anew for that (vid_restart).
#pragma once
#include <string>
#include <vector>
struct MapEntry { std::string file, name, mod; const char* picture; };  // mod: folder, empty for the game's own
constexpr int kOwnMaps = 4;
std::vector<MapEntry> g_maps = {{"nazi_zombie_prototype", "Nacht der Untoten", "", "loadscreen_zombie1"}, {"nazi_zombie_asylum", "Zombie Verr\xfc""ckt", "", "loadscreen_zombie_asylum"},
                                {"nazi_zombie_sumpf", "Shi No Numa", "", "loadscreen_zombie_sumpf"}, {"nazi_zombie_factory", "Der Riese", "", "loadscreen_zombie_factory"}};
// The missions of the campaign the game itself offers for more than one player (coopmaps.arena), in the order of the campaign. Black Cats and Vendetta are not among them: src/scripts.h and src/vendetta.h make them missions for two.
const std::vector<MapEntry> g_missions = {{"mak", "Semper Fi", "", "loadscreen_sp_makin"}, {"pel1", "Little Resistance", "", "loadscreen_sp_pel1"}, {"pel2", "Hard Landing", "", "loadscreen_sp_pel2"}, {"sniper", "Vendetta", "", "loadscreen_sp_sniper"},
                                          {"see1", "Their Land, Their Blood", "", "loadscreen_sp_see1"}, {"pel1a", "Burn 'em Out", "", "loadscreen_sp_pel1a"}, {"pel1b", "Relentless", "", "loadscreen_sp_pel1b"},
                                          {"see2", "Blood and Iron", "", "loadscreen_sp_see2"}, {"ber1", "Ring of Steel", "", "loadscreen_sp_ber1"}, {"ber2", "Eviction", "", "loadscreen_sp_ber2"}, {"pby_fly", "Black Cats", "", "loadscreen_sp_pby"},
                                          {"oki2", "Blowtorch & Corkscrew", "", "loadscreen_sp_oki2"}, {"oki3", "Breaking Point", "", "loadscreen_sp_oki3"}, {"ber3", "Heart of the Reich", "", "loadscreen_sp_ber3"},
                                          {"ber3b", "Downfall", "", "loadscreen_sp_ber3b"}};
constexpr int kMissions = 15;
bool is_mission(const char* map) {
  for (const MapEntry& m : g_missions)
    if (!_stricmp(m.file.c_str(), map)) return true;
  return false;
}
std::string text_setting(uintptr_t v) { return v && at<const char*>(v + 0x10) ? at<const char*>(v + 0x10) : ""; }
std::string mods_folder() { return text_setting(at<uintptr_t>(0x2122af0)) + "\\mods"; }
bool is_file(const std::string& p) {
  const DWORD a = GetFileAttributesA(p.c_str());
  return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
std::string map_title(std::string title, const std::string& file, const std::string& mod) {  // many titles were never filled in: "Example", or the name of the file again
  const bool plain = title.empty() || !_stricmp(title.c_str(), "example") || !_strnicmp(title.c_str(), "MENU_", 5) || title.find('_') != std::string::npos;
  if (!plain) return title.substr(0, 34);
  title = mod.find('_') == std::string::npos ? mod : file;
  for (const char* front : {"nazi_zombie_", "zombie_", "zm_"})
    if (!_strnicmp(title.c_str(), front, strlen(front))) title.erase(0, strlen(front));
  if (title.size() > 3 && !_stricmp(title.c_str() + title.size() - 3, "_zm")) title.resize(title.size() - 3);
  bool first = true;
  for (char& c : title) {
    if (c == '_') c = ' ';
    if (first && c >= 'a' && c <= 'z') c = char(c - 32);
    first = c == ' ';
  }
  return title.substr(0, 34);
}
std::string quoted_behind(const std::string& s, const char* key, size_t from, size_t to) {  // key  "VALUE"
  const size_t k = s.find(key, from), a = k < to ? s.find('"', k) : std::string::npos, b = a < to ? s.find('"', a + 1) : std::string::npos;
  return b < to ? s.substr(a + 1, b - a - 1) : "";
}
void maps_find() {
  g_maps.resize(kOwnMaps);
  const std::string root = mods_folder();
  WIN32_FIND_DATAA f;
  const HANDLE h = FindFirstFileA((root + "\\*").c_str(), &f);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    const std::string mod = f.cFileName, dir = root + "\\" + mod;
    if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || mod[0] == '.' || !is_file(dir + "\\mod.ff")) continue;
    std::string arena;
    if (FILE* a = fopen((dir + "\\mod.arena").c_str(), "rb")) {
      char b[8192];
      arena.assign(b, fread(b, 1, sizeof b, a));
      fclose(a);
    }
    bool any = false;
    for (size_t at_ = 0; (at_ = arena.find('{', at_)) != std::string::npos; at_++) {
      const size_t end = arena.find('}', at_);
      const std::string map = quoted_behind(arena, "map", at_, end);
      if (map.empty() || !is_file(dir + "\\" + map + ".ff")) continue;
      g_maps.push_back({map, map_title(quoted_behind(arena, "longname", at_, end), map, mod), mod, nullptr}), any = true;
    }
    if (any) continue;  // without a usable list: the largest file that is none of the usual others (Comosea has small ones beside it: a room to dress in, the credits)
    std::string best;
    uint64_t most = 0;
    WIN32_FIND_DATAA g;
    const HANDLE i = FindFirstFileA((dir + "\\*.ff").c_str(), &g);
    if (i == INVALID_HANDLE_VALUE) continue;
    do {
      std::string n = g.cFileName;
      n.resize(n.size() - 3);
      const auto ends = [&](const char* e) { return n.size() > strlen(e) && !_stricmp(n.c_str() + n.size() - strlen(e), e); };
      if (!_stricmp(n.c_str(), "mod") || !_strnicmp(n.c_str(), "localized_", 10) || ends("_patch") || ends("_load")) continue;
      if (const uint64_t size = uint64_t(g.nFileSizeHigh) << 32 | g.nFileSizeLow; size > most) most = size, best = n;
    } while (FindNextFileA(i, &g));
    FindClose(i);
    if (most) g_maps.push_back({best, map_title("", best, mod), mod, nullptr});
  } while (FindNextFileA(h, &f));
  FindClose(h);
  std::sort(g_maps.begin() + kOwnMaps, g_maps.end(), [](const MapEntry& a, const MapEntry& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
  for (size_t i = kOwnMaps; i + 1 < g_maps.size(); i++)  // the same title twice: the folder says which
    if (!_stricmp(g_maps[i].name.c_str(), g_maps[i + 1].name.c_str())) g_maps[i].name = g_maps[i].mod, g_maps[i + 1].name = g_maps[i + 1].mod;
  static size_t told = 0;
  if (told != g_maps.size()) {
    told = g_maps.size();
    for (size_t i = kOwnMaps; i < g_maps.size(); i++) logf("custom map: %s (%s in %s)", g_maps[i].name.c_str(), g_maps[i].file.c_str(), g_maps[i].mod.c_str());
  }
}
// ---- loading a mod ----
__attribute__((naked)) void set_text_(const char*, const char*) {  // 0x5efa10: name in edi, value on the stack
  __asm__("pushl %edi; movl 8(%esp), %edi; pushl 12(%esp); movl $0x5efa10, %eax; call *%eax; addl $4, %esp; popl %edi; ret");
}
struct ModWait { bool on = false; std::string mod, map; DWORD asked = 0, ready = 0; } g_modWait;
std::string mod_now() {
  const std::string s = text_setting(reinterpret_cast<uintptr_t (*)(const char*)>(0x5ede30)("fs_game"));
  return !_strnicmp(s.c_str(), "mods", 4) && s.size() > 5 ? s.substr(5) : "";
}
void console(const char* text, int client);
extern bool g_play;
// The files (zones) in memory: names at 0xd04cb0 + n * 0x4c, 32 of them; 0x9bd454 is 1 while one is being read. A match begun before mod.ff is there has the game's
// own scripts and ends with "Server script compile error".
bool mod_there(bool mod) {
  if (at<uint8_t>(0x9bd454)) return false;
  if (!mod) return true;
  for (int i = 1; i <= 32; i++)
    if (!_stricmp(reinterpret_cast<const char*>(0xd04cb0 + i * 0x4c), "mod")) return true;
  return false;
}
// Loading a mod the game closes its window and opens a new one, and for three seconds the desktop is seen. A black window stands there until the new one shows our loading screen.
struct Curtain { HWND old = nullptr; RECT r{}; bool wait = false; volatile LONG up = 0, drawn = 0; } g_curtain;  // wait: full screen: only once the old window is gone
DWORD WINAPI curtain_thread(void*) {
  static const ATOM made = [] {
    WNDCLASSA c{};
    c.lpfnWndProc = DefWindowProcA, c.hInstance = GetModuleHandleA(nullptr), c.lpszClassName = "wawss_curtain", c.hbrBackground = HBRUSH(GetStockObject(BLACK_BRUSH));
    return RegisterClassA(&c);
  }();
  const DWORD t0 = GetTickCount();
  while (g_curtain.wait && IsWindow(g_curtain.old) && GetTickCount() - t0 < 15000) Sleep(3);
  HWND w = nullptr;
  if (const RECT& r = g_curtain.r; made && (!g_curtain.wait || !IsWindow(g_curtain.old)))
    w = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "wawss_curtain", "", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top, nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
  if (w) SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW), UpdateWindow(w);
  DWORD seen = 0;  // since when the new window shows our loading screen: Windows lets it grow for a moment
  while (w && !(seen && GetTickCount() - seen > 450) && GetTickCount() - t0 < 25000) {
    if (!seen && g_curtain.drawn >= 3) seen = (GetTickCount() - 1) | 1;
    for (MSG m; PeekMessageA(&m, nullptr, 0, 0, PM_REMOVE);) DispatchMessageA(&m);
    Sleep(5);
  }
  if (w) DestroyWindow(w);
  logf("the curtain was %s for %lu ms", w ? "there" : "not needed", GetTickCount() - t0);
  return InterlockedExchange(&g_curtain.up, 0), 0;
}
void curtain_close() {
  const HWND w = GetForegroundWindow();
  DWORD pid = 0;
  GetWindowThreadProcessId(w, &pid);
  static const bool wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != nullptr;
  if (wine || !w || pid != GetCurrentProcessId() || InterlockedCompareExchange(&g_curtain.up, 1, 0)) return;
  const uintptr_t full = reinterpret_cast<uintptr_t (*)(const char*)>(0x5ede30)("r_fullscreen");
  InterlockedExchange(&g_curtain.drawn, 0);
  g_curtain.old = w, g_curtain.wait = full && at<uint8_t>(full + 0x10);
  GetWindowRect(w, &g_curtain.r);
  if (const HANDLE t = CreateThread(nullptr, 0, curtain_thread, nullptr, 0, nullptr)) CloseHandle(t);
  else InterlockedExchange(&g_curtain.up, 0);
}
void mod_load(const std::string& mod, const std::string& map) {  // map: started when the menu is back; empty: the lobby opens then
  curtain_close();
  g_modWait = {true, mod, map, GetTickCount(), 0};
  g_play = true;
  logf("loading %s", mod.empty() ? "the game without a mod" : mod.c_str());
  static char value[MAX_PATH];
  snprintf(value, sizeof value, "%s%s", mod.empty() ? "" : "mods/", mod.c_str());
  set_text_("fs_game", value);
  console("vid_restart\n", 0);
}
