// Split screen for the PC version of Call of Duty: World at War (2008), solo / co-op / zombies: CoDWaW.exe 1.7.1263, 32 bit.
// Loaded into the running game by wawss.exe. Addresses are those of the program at its fixed place 0x400000.
#include <windows.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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

LONG WINAPI on_crash(EXCEPTION_POINTERS* e) {
  static int n = 0;
  const DWORD code = e->ExceptionRecord->ExceptionCode;
  if ((code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != EXCEPTION_STACK_OVERFLOW) || n++ > 4) return EXCEPTION_CONTINUE_SEARCH;
  const CONTEXT& c = *e->ContextRecord;
  logf("CRASH %08lx at %08lx, data %08lx, thread %lu; eax %lx ebx %lx ecx %lx edx %lx esi %lx edi %lx", code, c.Eip, e->ExceptionRecord->NumberParameters > 1 ? DWORD(e->ExceptionRecord->ExceptionInformation[1]) : 0,
       GetCurrentThreadId(), c.Eax, c.Ebx, c.Ecx, c.Edx, c.Esi, c.Edi);
  auto s = reinterpret_cast<const DWORD*>(c.Esp);
  char line[400] = "";
  for (int i = 0, k = 0; i < 400 && k < 14 && !IsBadReadPtr(s + i, 4); i++)
    if (s[i] > 0x401000 && s[i] < 0x7ea000) k++, snprintf(line + strlen(line), sizeof line - strlen(line), " %lx", s[i]);
  logf("  stack:%s", line);
  return EXCEPTION_CONTINUE_SEARCH;
}

// ---- commands for the game's console ----
void console(const char* text, int client = 0) {  // 0x594200: text in eax, client in ecx
  const uintptr_t fn = 0x594200;
  __asm__ volatile("call *%2" : "+a"(text), "+c"(client) : "r"(fn) : "edx", "cc", "memory");
}

struct XPad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
using XInputGetState_t = DWORD(WINAPI*)(DWORD, XPad*);
XInputGetState_t g_xget = nullptr;
#ifdef WAWSS_TEST
XPad g_fake{};
DWORD g_fakeUntil = 0;
bool g_fakeOn = false;
#endif
DWORD WINAPI hook_xget(DWORD i, XPad* out) {  // the game asks for controller 0 only
#ifdef WAWSS_TEST
  static int asked = 0;
  if (asked++ < 2) logf("the game asks for controller %lu: %lu", i, g_xget(i, out));
  if (g_fakeOn) {
    static DWORD n = 0;
    *out = GetTickCount() < g_fakeUntil ? g_fake : XPad{};
    out->packet = ++n;
    return ERROR_SUCCESS;
  }
#endif
  return g_xget(i, out);
}

using XInputGetCapabilities_t = DWORD(WINAPI*)(DWORD, DWORD, void*);
XInputGetCapabilities_t g_xcaps = nullptr;
DWORD WINAPI hook_xcaps(DWORD i, DWORD flags, void* out) {  // by this the game decides whether there is a controller (0x5f8e60)
#ifdef WAWSS_TEST
  if (g_fakeOn) {
    memset(out, 0xff, 20);
    *static_cast<BYTE*>(out) = 1, static_cast<BYTE*>(out)[1] = 1;
    return ERROR_SUCCESS;
  }
#endif
  return g_xcaps(i, flags, out);
}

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
    if (sscanf(lines[i], "!pad %x %d %d %d %d %d %d %d", &b, &lx, &ly, &rx, &ry, &lt, &rt, &ms) == 8) {
      g_fake = {0, WORD(b), BYTE(lt), BYTE(rt), SHORT(lx), SHORT(ly), SHORT(rx), SHORT(ry)};
      g_fakeUntil = GetTickCount() + DWORD(ms), g_fakeOn = true;
    }
    if (lines[i][0] != '!') strcat(lines[i], "\n"), console(lines[i]);
  }
}
#endif

void every_frame() {
#ifdef WAWSS_TEST
  mailbox();
#endif
}
// The main loop asks Windows for messages once per picture: a place to work from until the game's own loop is hooked.
using PeekMessage_t = BOOL(WINAPI*)(MSG*, HWND, UINT, UINT, UINT);
PeekMessage_t g_peek = nullptr;
DWORD g_mainThread = 0;
BOOL WINAPI hook_peek(MSG* m, HWND w, UINT a, UINT b, UINT remove) {
  const BOOL r = g_peek(m, w, a, b, remove);
  if (!r) {
    if (!g_mainThread) g_mainThread = GetCurrentThreadId(), logf("main loop reached, thread %lu", g_mainThread);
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

DWORD WINAPI init(void*) {
  logf("wawss, pid %lu, %s", GetCurrentProcessId(), at<uint32_t>(0x594200) == 0x68575655 ? "known version" : "UNKNOWN VERSION");
  AddVectoredExceptionHandler(1, on_crash);
  logf("controller: %s", hook_import("XINPUT1_3.dll", reinterpret_cast<const char*>(2), reinterpret_cast<void*>(hook_xget), reinterpret_cast<void**>(&g_xget)) ? "ok" : "FAILED");
  logf("description of the controller: %s", hook_import("XINPUT1_3.dll", reinterpret_cast<const char*>(4), reinterpret_cast<void*>(hook_xcaps), reinterpret_cast<void**>(&g_xcaps)) ? "ok" : "FAILED");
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
