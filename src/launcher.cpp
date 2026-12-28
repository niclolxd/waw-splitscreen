// Starts World at War and loads wawss.dll into it. Usage: wawss.exe [-game FOLDER] [arguments for the game]
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <cstring>
#include <string>
static int fail(const wchar_t* text) { return MessageBoxW(nullptr, text, L"World at War split-screen", MB_ICONERROR), 1; }
static std::wstring folder_of(std::wstring p) { return p.substr(0, p.find_last_of(L"\\/") + 1); }
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  wchar_t self[MAX_PATH];
  GetModuleFileNameW(nullptr, self, MAX_PATH);
  const std::wstring here = folder_of(self), dll = here + L"wawss.dll";
  int n = 0;
  wchar_t** a = CommandLineToArgvW(GetCommandLineW(), &n);
  // Started without arguments (from Steam, or by a double-click): those in start.txt beside us.
  if (n < 2) {
    if (FILE* f = _wfopen((here + L"start.txt").c_str(), L"r")) {
      char line[1000] = "";
      if (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        wchar_t wide[1000];
        if (MultiByteToWideChar(CP_UTF8, 0, line, -1, wide, 1000)) a = CommandLineToArgvW((std::wstring(L"start ") + wide).c_str(), &n);
      }
      fclose(f);
    }
  }
  std::wstring game = here, args;
  bool icon = false;  // started by the icon the installer for Linux makes: it goes through Steam, too, and says so with -splitscreen
  for (int i = 1; i < n; i++) {
    if (!wcscmp(a[i], L"-game") && i + 1 < n) game = std::wstring(a[++i]) + L"\\";
    else if (!wcscmp(a[i], L"-splitscreen")) icon = true;
    else args += std::wstring(L" \"") + a[i] + L"\"";
  }
  // Installed, this program has the name CoDWaW.exe, so that Play in Steam starts it, and the game is called CoDWaW_game.exe.
  std::wstring exe = game + L"CoDWaW_game.exe";
  if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) exe = game + L"CoDWaW.exe";
  if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES || !_wcsicmp(exe.c_str(), self)) return fail(L"The game (CoDWaW_game.exe) is not in this folder. In Steam: right-click the game, Properties, Installed Files, Verify; then install the mod again.");
  const bool with = icon || GetFileAttributesW((here + L"wawss-icon-only.txt").c_str()) == INVALID_FILE_ATTRIBUTES;  // else Play in Steam is the game without the mod
  if (with && GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) return fail(L"wawss.dll is missing beside wawss.exe.");
  SetEnvironmentVariableW(L"SteamAppId", L"10090");  // else the game sends us to Steam and ends
  SetEnvironmentVariableW(L"SteamGameId", L"10090");
  std::wstring line = L"\"" + exe + L"\"" + args;
  STARTUPINFOW si{sizeof si};
  PROCESS_INFORMATION pi;
  if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, game.c_str(), &si, &pi)) return fail(L"The game cannot be started.");
  if (!with) return WaitForSingleObject(pi.hProcess, INFINITE), 0;
  AllowSetForegroundWindow(pi.dwProcessId);  // in fullscreen the game sleeps until it is in front
  // Steam's wrapper unlocks the program first, from the front to the end: wait until places all over it read as they should.
  static const struct { DWORD at; BYTE want[8]; } places[] = {
      {0x401010, {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf8, 0xf3, 0x0f}}, {0x594200, {0x55, 0x56, 0x57, 0x68, 0xf8, 0x90, 0x29, 0x02}},
      {0x6f5f10, {0x8b, 0x44, 0x24, 0x04, 0x80, 0x38, 0x00, 0x0f}}, {0x72bb30, {0x55, 0x8b, 0xec, 0x83, 0xe4, 0xc0, 0x83, 0xec}},
      {0x7a1000, {0x89, 0x1f, 0x75, 0xcc, 0x5e, 0x5b, 0x89, 0x6f}}, {0x7e9000, {0x66, 0x0f, 0x6f, 0x05, 0x40, 0x1e, 0x8e, 0x00}}};
  // Looked at without a pause: the mod has to be there before the game takes its memory (src/limits.h), a few thousandths of a second later.
  bool ready = false;
  SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
  for (const DWORD from = GetTickCount(); GetTickCount() - from < 20000 && !ready && WaitForSingleObject(pi.hProcess, 0) == WAIT_TIMEOUT;) {
    ready = true;
    for (const auto& p : places) {
      BYTE b[8];
      SIZE_T got = 0;
      ready = ready && ReadProcessMemory(pi.hProcess, reinterpret_cast<void*>(p.at), b, 8, &got) && got == 8 && !memcmp(b, p.want, 8);
    }
  }
  if (!ready) return fail(L"This version of the game is not known, or Steam is not running. The mod needs version 1.7 from Steam.");
  // On Linux (Wine, Proton) the game is played from the couch, where nobody can press a button of a window. Three questions of the game are answered with no there: set the
  // graphics for new hardware (two places), and the safe mode after a crash. Here, as it asks before the mod is loaded.
  if (GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version"))
    for (const DWORD call : {0x5fe275u, 0x5fe5d9u, 0x5ff3cau}) {  // call MessageBoxA
      static const BYTE was[6] = {0xff, 0x15, 0x3c, 0xb3, 0x7e, 0x00}, no[6] = {0x83, 0xc4, 0x10, 0x6a, 0x07, 0x58};  // its four arguments off the stack, 7: no
      BYTE b[6];
      SIZE_T got = 0;
      DWORD old;
      void* const at = reinterpret_cast<void*>(call);
      if (!ReadProcessMemory(pi.hProcess, at, b, 6, &got) || got != 6 || memcmp(b, was, 6) || !VirtualProtectEx(pi.hProcess, at, 6, PAGE_EXECUTE_READWRITE, &old)) continue;
      WriteProcessMemory(pi.hProcess, at, no, 6, nullptr);
      VirtualProtectEx(pi.hProcess, at, 6, old, &old);
      FlushInstructionCache(pi.hProcess, at, 6);
    }
  const SIZE_T size = (dll.size() + 1) * 2;
  void* there = VirtualAllocEx(pi.hProcess, nullptr, size, MEM_COMMIT, PAGE_READWRITE);
  HANDLE t = nullptr;
  if (there && WriteProcessMemory(pi.hProcess, there, dll.c_str(), size, nullptr))
    t = CreateRemoteThread(pi.hProcess, nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW")), there, 0, nullptr);
  DWORD module = 0;
  if (t) WaitForSingleObject(t, 20000), GetExitCodeThread(t, &module);
  if (!module) return fail(L"The mod could not be loaded into the game.");
  return 0;
}
