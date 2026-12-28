// waw-splitscreen-setup.exe: installs the mod into the game's folder. Everything it needs is inside (resources, see
// tools/package.sh); it downloads nothing. Finds the game through Steam's own list of library folders.
// Without windows: setup.exe /install "FOLDER"   or   /uninstall "FOLDER"   (exit code 0: done)
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <tlhelp32.h>
#include <string>
#include <vector>

#ifndef SETUP_VERSION
#define SETUP_VERSION L"dev"
#endif
static const wchar_t* const kTitle = L"WaW Split-Screen " SETUP_VERSION;
static const wchar_t* const kGame = L"\\steamapps\\common\\Call of Duty World at War";
static const wchar_t* const kList = L"wawss-installed.txt";  // what was installed, for uninstalling

struct File { int id; const wchar_t* name; };
static const File kFiles[] = {{102, L"wawss.dll"},
                              {103, L"wawss-readme.txt"}};
constexpr int kLauncher = 101;

static bool exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static const wchar_t* const kReal = L"CoDWaW_game.exe";  // the game's own program while ours has its name, so that Play in Steam starts the mod
static bool is_game(const std::wstring& dir) { return !dir.empty() && (exists(dir + L"\\CoDWaW.exe") || exists(dir + L"\\" + kReal)); }

// Is this file the game (version 1.7 from Steam), or our launcher under its name? By size: the launcher is small.
static bool is_the_game(const std::wstring& file) {
  WIN32_FILE_ATTRIBUTE_DATA a;
  return GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &a) && !a.nFileSizeHigh && a.nFileSizeLow > 5000000 && a.nFileSizeLow < 7000000;
}
static std::wstring game_exe(const std::wstring& dir) {  // the newest: after an update by Steam its file lies under the old name again
  for (const wchar_t* n : {L"\\CoDWaW.exe", L"\\CoDWaW_game.exe"})
    if (is_the_game(dir + n)) return dir + n;
  return L"";
}

static std::wstring find_game() {
  wchar_t steam[MAX_PATH] = L"";
  DWORD n = sizeof steam;
  if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", RRF_RT_REG_SZ, nullptr, steam, &n)) {
    n = sizeof steam;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath", RRF_RT_REG_SZ, nullptr, steam, &n)) return L"";
  }
  std::wstring root = steam;
  for (auto& c : root)
    if (c == L'/') c = L'\\';
  if (is_game(root + kGame)) return root + kGame;
  HANDLE f = CreateFileW((root + L"\\steamapps\\libraryfolders.vdf").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE) return L"";
  std::string text(GetFileSize(f, nullptr), 0);
  DWORD got = 0;
  ReadFile(f, text.data(), DWORD(text.size()), &got, nullptr);
  CloseHandle(f);
  text.resize(got);
  for (size_t at = 0; (at = text.find("\"path\"", at)) != std::string::npos;) {  // "path"  "D:\\Steam"
    const size_t a = text.find('"', at + 6), b = a == std::string::npos ? a : text.find('"', a + 1);
    if (b == std::string::npos) break;
    std::string p;
    for (size_t i = a + 1; i < b; i++) {
      if (text[i] == '\\' && text[i + 1] == '\\') i++;
      p += text[i];
    }
    at = b + 1;
    std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, p.c_str(), int(p.size()), nullptr, 0)), 0);
    MultiByteToWideChar(CP_UTF8, 0, p.c_str(), int(p.size()), w.data(), int(w.size()));
    if (is_game(w + kGame)) return w + kGame;
  }
  return L"";
}

static bool game_running() {  // or the launcher: its file cannot be replaced while it runs
  HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  PROCESSENTRY32W e{};
  e.dwSize = sizeof e;
  bool on = false;
  for (BOOL ok = Process32FirstW(s, &e); ok && !on; ok = Process32NextW(s, &e)) on = !_wcsicmp(e.szExeFile, L"CoDWaW.exe") || !_wcsicmp(e.szExeFile, kReal);
  CloseHandle(s);
  return on;
}

// 0 or the Windows error. The old file stays until the new one is complete.
static DWORD write_file(const std::wstring& path, const void* data, DWORD size) {
  const std::wstring fresh = path + L".new";
  HANDLE f = CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (f == INVALID_HANDLE_VALUE) return GetLastError();
  DWORD wrote = 0, e = 0;
  if (!WriteFile(f, data, size, &wrote, nullptr)) e = GetLastError();
  else if (wrote != size) e = ERROR_WRITE_FAULT;
  CloseHandle(f);
  if (!e && !MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) e = GetLastError();
  if (e) DeleteFileW(fresh.c_str());
  return e;
}
static std::string installed_list(const std::wstring& dir) {  // "" when the mod was copied by hand
  std::string list;
  HANDLE f = CreateFileW((dir + L"\\" + kList).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  if (f == INVALID_HANDLE_VALUE) return list;
  char b[1024];
  DWORD got = 0;
  if (ReadFile(f, b, sizeof b, &got, nullptr)) list.assign(b, got);
  CloseHandle(f);
  return list;
}

// play: Play in Steam starts the mod, so the launcher takes the name of the game. If not, the game keeps its name and the launcher is wawss.exe.
static DWORD install(const std::wstring& dir, bool play) {  // 0 or the Windows error
  std::string list;
  const std::wstring exe = dir + L"\\CoDWaW.exe", real = dir + L"\\" + kReal;
  HRSRC l = FindResourceW(nullptr, MAKEINTRESOURCEW(kLauncher), RT_RCDATA);
  HGLOBAL lg = l ? LoadResource(nullptr, l) : nullptr;
  if (!lg) return ERROR_RESOURCE_DATA_NOT_FOUND;
  for (const File& file : kFiles) {
    const std::wstring to = dir + L"\\" + file.name;
    HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(file.id), RT_RCDATA);
    HGLOBAL g = r ? LoadResource(nullptr, r) : nullptr;
    if (!g) return ERROR_RESOURCE_DATA_NOT_FOUND;
    if (const DWORD e = write_file(to, LockResource(g), SizeofResource(nullptr, r))) return e;
    for (const wchar_t* c = file.name; *c; c++) list += char(*c);
    list += "\r\n";
  }
  const std::wstring own = dir + L"\\wawss.exe";
  if (!play) {
    if (const DWORD e = write_file(own, LockResource(lg), SizeofResource(nullptr, l))) return e;
    list += "wawss.exe\r\n";
    if (is_the_game(real)) {  // it was the other way before
      if (is_the_game(exe)) DeleteFileW(real.c_str());
      else if (!MoveFileExW(real.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING)) return GetLastError();
    }
    if (!is_the_game(exe)) return ERROR_FILE_NOT_FOUND;
    return write_file(dir + L"\\" + kList, list.data(), DWORD(list.size()));
  }
  // Last, so that nothing is half done: the game gets its second name, the launcher its first. If that fails the game goes back.
  const bool moved = is_the_game(exe);
  if (moved && !MoveFileExW(exe.c_str(), real.c_str(), MOVEFILE_REPLACE_EXISTING)) return GetLastError();
  if (!is_the_game(real)) return ERROR_FILE_NOT_FOUND;
  if (const DWORD e = write_file(exe, LockResource(lg), SizeofResource(nullptr, l))) {
    if (moved) MoveFileExW(real.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING);
    return e;
  }
  if (installed_list(dir).find("wawss.exe") != std::string::npos) DeleteFileW(own.c_str());
  return write_file(dir + L"\\" + kList, list.data(), DWORD(list.size()));
}

static std::wstring shortcut_path() {
  wchar_t desk[MAX_PATH];
  return SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, desk) == S_OK ? std::wstring(desk) + L"\\WaW Split-Screen.lnk" : L"";
}
static void make_shortcut(const std::wstring& dir, bool play) {
  IShellLinkW* link = nullptr;
  if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&link)))) return;
  link->SetPath((dir + (play ? L"\\CoDWaW.exe" : L"\\wawss.exe")).c_str());
  link->SetWorkingDirectory(dir.c_str());
  link->SetIconLocation((dir + L"\\" + (play ? kReal : L"CoDWaW.exe")).c_str(), 0);
  link->SetDescription(L"World at War with split screen");
  IPersistFile* file = nullptr;
  if (SUCCEEDED(link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file)))) {
    file->Save(shortcut_path().c_str(), TRUE);
    file->Release();
  }
  link->Release();
}

static DWORD uninstall(const std::wstring& dir) {
  const std::wstring exe = dir + L"\\CoDWaW.exe", real = dir + L"\\" + kReal;
  if (is_the_game(real)) {  // first of all the game gets its name back
    if (is_the_game(exe)) DeleteFileW(real.c_str());  // Steam has put a fresh one there
    else if (!MoveFileExW(real.c_str(), exe.c_str(), MOVEFILE_REPLACE_EXISTING)) return GetLastError();
  }
  std::string list = installed_list(dir);
  if (list.empty()) list = "wawss.dll";  // copied by hand
  for (const File& file : kFiles) {  // only names this setup knows, whatever the list says
    std::string name;
    for (const wchar_t* c = file.name; *c; c++) name += char(*c);
    if (list.find(name) != std::string::npos && !DeleteFileW((dir + L"\\" + file.name).c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) return GetLastError();
  }
  if (list.find("wawss.exe") != std::string::npos) DeleteFileW((dir + L"\\wawss.exe").c_str());
  for (const wchar_t* n : {L"wawss.log", L"wawss.cfg", kList}) DeleteFileW((dir + L"\\" + n).c_str());
  DeleteFileW(shortcut_path().c_str());
  return 0;
}

// Runs this program again as administrator when the folder needs it.
static DWORD elevated(const wchar_t* what, const std::wstring& dir) {
  wchar_t self[MAX_PATH];
  GetModuleFileNameW(nullptr, self, MAX_PATH);
  const std::wstring args = std::wstring(what) + L" \"" + dir + L"\"";
  SHELLEXECUTEINFOW s{};
  s.cbSize = sizeof s;
  s.fMask = SEE_MASK_NOCLOSEPROCESS;
  s.lpVerb = L"runas";
  s.lpFile = self;
  s.lpParameters = args.c_str();
  if (!ShellExecuteExW(&s) || !s.hProcess) return GetLastError() ? GetLastError() : ERROR_ACCESS_DENIED;
  WaitForSingleObject(s.hProcess, INFINITE);
  DWORD code = 1;
  GetExitCodeProcess(s.hProcess, &code);
  CloseHandle(s.hProcess);
  return code;
}

static std::wstring pick_folder() {
  std::wstring out;
  IFileDialog* d = nullptr;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, reinterpret_cast<void**>(&d)))) return out;
  d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
  d->SetTitle(L"Choose the World at War folder (with CoDWaW.exe in it)");
  IShellItem* item = nullptr;
  if (d->Show(nullptr) == S_OK && d->GetResult(&item) == S_OK) {
    wchar_t* p = nullptr;
    if (item->GetDisplayName(SIGDN_FILESYSPATH, &p) == S_OK) {
      out = p;
      if (!out.empty() && out.back() == L'\\') out.pop_back();  // a whole drive
      CoTaskMemFree(p);
    }
    item->Release();
  }
  d->Release();
  return out;
}

// How the mod is started: the ways to choose from, and the chosen one.
enum { kBoth = 21, kSteam, kIcon };
static int ask(const wchar_t* head, const std::wstring& text, const std::vector<TASKDIALOG_BUTTON>& buttons, int* way, PCWSTR icon) {
  static const TASKDIALOG_BUTTON ways[] = {{kBoth, L"Play in Steam and an icon on the desktop both start the mod"},
                                           {kSteam, L"Only Play in Steam starts the mod"},
                                           {kIcon, L"Only an icon on the desktop; Play in Steam starts the game without the mod"}};
  TASKDIALOGCONFIG c{};
  c.cbSize = sizeof c;
  c.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | (buttons.empty() ? 0 : TDF_USE_COMMAND_LINKS);
  c.dwCommonButtons = buttons.empty() ? TDCBF_OK_BUTTON : TDCBF_CANCEL_BUTTON;
  c.pszWindowTitle = kTitle;
  c.pszMainIcon = icon;
  c.pszMainInstruction = head;
  c.pszContent = text.c_str();
  c.cButtons = UINT(buttons.size());
  c.pButtons = buttons.data();
  if (way) c.pRadioButtons = ways, c.cRadioButtons = 3, c.nDefaultRadioButton = *way;
  int hit = IDCANCEL;
  TaskDialogIndirect(&c, &hit, way, nullptr);
  return hit;
}
static std::wstring error_text(DWORD e) {
  wchar_t* s = nullptr;
  FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, nullptr, e, 0, reinterpret_cast<wchar_t*>(&s), 0, nullptr);
  std::wstring out = s ? s : L"Error " + std::to_wstring(e);
  LocalFree(s);
  return out;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);  // nothing from the folder of downloads, above all not as administrator
  int argc = 0;
  wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argc == 3 && (!wcscmp(argv[1], L"/install") || !wcscmp(argv[1], L"/install-icon") || !wcscmp(argv[1], L"/uninstall"))) {
    if (!is_game(argv[2])) return ERROR_PATH_NOT_FOUND;
    if (argv[1][1] == L'i' && game_exe(argv[2]).empty()) return ERROR_BAD_EXE_FORMAT;
    if (game_running()) return ERROR_BUSY;
    return int(argv[1][1] == L'i' ? install(argv[2], !wcscmp(argv[1], L"/install")) : uninstall(argv[2]));
  }
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  std::wstring dir = find_game();
  int way = 0;
  for (;;) {
    const bool have = is_game(dir), old = have && (exists(dir + L"\\wawss.dll") || exists(dir + L"\\" + kReal) || exists(dir + L"\\" + kList));  // a virus scanner may have taken one
    if (!way) way = !old ? kBoth : !is_the_game(dir + L"\\" + kReal) ? kIcon : exists(shortcut_path()) ? kBoth : kSteam;  // as it is now
    std::vector<TASKDIALOG_BUTTON> b;
    if (have) b.push_back({10, old ? L"Update\nInstall this version over the one that is there" : L"Install\nPuts the mod into the game's folder"});
    b.push_back({11, have ? L"Choose another folder" : L"Choose the game's folder"});
    if (old) b.push_back({12, L"Uninstall\nRemoves the mod and gives the game its name back"});
    const std::wstring text = have ? L"Game folder:\n" + dir + L"\n\nNothing else is needed. For Play in Steam the game's program is renamed to CoDWaW_game.exe; uninstalling gives it its name back. Saves, multiplayer and other mods stay as they are."
                                   : L"World at War was not found in your Steam libraries. Install it with Steam first, or choose its folder.";
    const int hit = ask(L"Two players on one screen, for Nazi Zombies", text, b, have ? &way : nullptr, have ? TD_INFORMATION_ICON : TD_WARNING_ICON);
    if (hit == 11) {
      const std::wstring d = pick_folder();
      if (d.empty()) continue;
      if (is_game(d)) dir = d;
      else ask(L"That is not the right folder", L"There is no CoDWaW.exe in\n" + d, {}, nullptr, TD_WARNING_ICON);
      continue;
    }
    if (hit != 10 && hit != 12) return 0;
    if (game_running()) {
      ask(L"The game is running", L"Close World at War first, then try again.", {}, nullptr, TD_WARNING_ICON);
      continue;
    }
    if (hit == 10 && game_exe(dir).empty()) {
      ask(L"This is another version of the game", L"The mod needs World at War from Steam, version 1.7. Let Steam check the game's files (right-click the game, Properties, Installed Files), then try again.", {}, nullptr, TD_WARNING_ICON);
      continue;
    }
    const bool play = way != kIcon;
    DWORD e = hit == 10 ? install(dir, play) : uninstall(dir);
    if (e == ERROR_ACCESS_DENIED) e = elevated(hit == 12 ? L"/uninstall" : play ? L"/install" : L"/install-icon", dir);
    if (e) {
      ask(L"That did not work", error_text(e), {}, nullptr, TD_ERROR_ICON);
      continue;
    }
    if (hit == 12) {
      DeleteFileW(shortcut_path().c_str());
      ask(L"Uninstalled", L"The mod is gone. Start the game with Steam as before.", {}, nullptr, TD_INFORMATION_ICON);
      return 0;
    }
    if (way == kSteam) DeleteFileW(shortcut_path().c_str());
    else make_shortcut(dir, play);
    ask(L"Installed",
        std::wstring(L"1. Connect both controllers.\n2. ") + (way == kSteam ? L"Press Play in Steam" : way == kBoth ? L"Press Play in Steam, or use \"WaW Split-Screen\" on the desktop" : L"Start Steam, then the game with \"WaW Split-Screen\" on the desktop") +
            L".\n3. Choose COOPERATIVE, then SPLIT-SCREEN.\n\nPlay offline: this old game has security holes in online play.\nControls and help: wawss-readme.txt in the game's folder.",
        {}, nullptr, TD_INFORMATION_ICON);
    return 0;
  }
}
