// Starts World at War and loads wawss.dll into it. Usage: wawss.exe [-game FOLDER] [arguments for the game]
#include <windows.h>
#include <shellapi.h>
#include <string>
static int fail(const wchar_t* text) { return MessageBoxW(nullptr, text, L"World at War split-screen", MB_ICONERROR), 1; }
static std::wstring folder_of(std::wstring p) { return p.substr(0, p.find_last_of(L"\\/") + 1); }
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  wchar_t self[MAX_PATH];
  GetModuleFileNameW(nullptr, self, MAX_PATH);
  const std::wstring here = folder_of(self), dll = here + L"wawss.dll";
  int n = 0;
  wchar_t** a = CommandLineToArgvW(GetCommandLineW(), &n);
  std::wstring game = here, args;
  for (int i = 1; i < n; i++) {
    if (!wcscmp(a[i], L"-game") && i + 1 < n) game = std::wstring(a[++i]) + L"\\";
    else args += std::wstring(L" \"") + a[i] + L"\"";
  }
  const std::wstring exe = game + L"CoDWaW.exe";
  if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) return fail(L"CoDWaW.exe is not in this folder.");
  if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) return fail(L"wawss.dll is missing beside wawss.exe.");
  SetEnvironmentVariableW(L"SteamAppId", L"10090");  // else the game sends us to Steam and ends
  SetEnvironmentVariableW(L"SteamGameId", L"10090");
  std::wstring line = L"\"" + exe + L"\"" + args;
  STARTUPINFOW si{sizeof si};
  PROCESS_INFORMATION pi;
  if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, game.c_str(), &si, &pi)) return fail(L"The game cannot be started.");
  // Steam's wrapper unlocks the program first: wait until a known place reads as it should.
  static const BYTE want[8] = {0x55,0x56,0x57,0x68,0xf8,0x90,0x29,0x02};
  bool ready = false;
  for (int i = 0; i < 3000 && !ready && WaitForSingleObject(pi.hProcess, 5) == WAIT_TIMEOUT; i++) {
    BYTE b[8];
    SIZE_T got = 0;
    ready = ReadProcessMemory(pi.hProcess, reinterpret_cast<void*>(0x594200), b, 8, &got) && got == 8 && !memcmp(b, want, 8);
  }
  if (!ready) return fail(L"This version of the game is not known, or Steam is not running. The mod needs version 1.7 from Steam.");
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
