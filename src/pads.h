// Controllers of both players: Xbox pads (XInput) and PlayStation pads (DualSense, DualShock 4), read directly.
#pragma once
#include <windows.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <setupapi.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cwchar>

void logf(const char* f, ...);
struct XPad { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
using XInputGetState_t = DWORD(WINAPI*)(DWORD, XPad*);
XInputGetState_t g_xget = nullptr;
enum : WORD {
  X_UP = 0x1, X_DOWN = 0x2, X_LEFT = 0x4, X_RIGHT = 0x8, X_START = 0x10, X_BACK = 0x20, X_L3 = 0x40, X_R3 = 0x80,
  X_LB = 0x100, X_RB = 0x200, X_A = 0x1000, X_B = 0x2000, X_X = 0x4000, X_Y = 0x8000
};
struct HidPad {
  CRITICAL_SECTION lock;
  XPad state{};
  bool open = false;
  DWORD lastReport = 0;
  bool onlyChanges = false;  // short Bluetooth reports may stop while nothing moves
  char name[48] = "";
  wchar_t path[260] = L"";  // of the last pad read here, kept while it is gone: it comes back here, and so to the same player
  uint64_t serial = 0;      // the same by cable and by Bluetooth; 0 not known
} g_hid[4];  // 0, 1 PlayStation pads, 2, 3 Steam Controllers; as slots 4 to 7
constexpr int kSlots = 8;
bool slot_ps(int slot) { return slot == 4 || slot == 5; }  // its buttons are cross, circle, square, triangle
SRWLOCK g_hidFind = SRWLOCK_INIT;  // held while looking for a pad: path and serial of both

bool hid_parse(const uint8_t* r, DWORD n, bool dualsense, bool shortReport, XPad& out) {
  // Returns false for reports we do not understand. o = offset of the left stick X byte.
  int o;
  if (r[0] == 0x01 && n >= 10) o = 1;                       // USB (both), or Bluetooth simple mode
  else if (dualsense && r[0] == 0x31 && n >= 12) o = 2;     // DualSense Bluetooth full report
  else if (!dualsense && r[0] == 0x11 && n >= 12) o = 3;    // DualShock 4 Bluetooth full report
  else return false;
  const bool btSimple = shortReport;                         // triggers come after the buttons
  const uint8_t lx = r[o], ly = r[o + 1], rx = r[o + 2], ry = r[o + 3];
  uint8_t lt, rt, b0, b1;
  if (dualsense && !btSimple) {
    lt = r[o + 4]; rt = r[o + 5]; b0 = r[o + 7]; b1 = r[o + 8];
  } else {
    b0 = r[o + 4]; b1 = r[o + 5]; lt = r[o + 7]; rt = r[o + 8];
  }
  XPad p{};
  p.lx = SHORT((int(lx) - 128) * 256);
  p.ly = SHORT(-(int(ly) - 128) * 256 - (ly < 128 ? 1 : 0));
  p.rx = SHORT((int(rx) - 128) * 256);
  p.ry = SHORT(-(int(ry) - 128) * 256 - (ry < 128 ? 1 : 0));
  p.lt = lt;
  p.rt = rt;
  WORD b = 0;
  static const WORD hat[8] = {X_UP, X_UP | X_RIGHT, X_RIGHT, X_RIGHT | X_DOWN, X_DOWN, X_DOWN | X_LEFT, X_LEFT, X_LEFT | X_UP};
  if ((b0 & 0xf) < 8) b |= hat[b0 & 0xf];
  if (b0 & 0x10) b |= X_X;  // square
  if (b0 & 0x20) b |= X_A;  // cross
  if (b0 & 0x40) b |= X_B;  // circle
  if (b0 & 0x80) b |= X_Y;  // triangle
  if (b1 & 0x01) b |= X_LB;
  if (b1 & 0x02) b |= X_RB;
  if (b1 & 0x10) b |= X_BACK;   // create / share
  if (b1 & 0x20) b |= X_START;  // options
  if (b1 & 0x40) b |= X_L3;
  if (b1 & 0x80) b |= X_R3;
  p.buttons = b;
  out = p;
  return true;
}

// The Steam Controller of 2026 (0x28de, 0x1302 by cable, 0x1303 Bluetooth, 0x1304 and 0x1305 its receivers) sends its state to everybody who listens,
// also while Steam runs. Report 0x42, 0x45 or 0x47: number, 32 buttons, triggers and sticks as 16 bit. Format as in SDL.
bool steam_parse(const uint8_t* r, DWORD n, XPad& out) {
  if (n < 18 || (r[0] != 0x42 && r[0] != 0x45 && r[0] != 0x47)) return false;
  uint32_t is;
  int16_t v[6];
  memcpy(&is, r + 2, 4), memcpy(v, r + 6, 12);
  static const struct { uint32_t bit; WORD button; } map[] = {{1, X_A}, {2, X_B}, {4, X_X}, {8, X_Y}, {0x20, X_R3}, {0x40, X_START}, {0x200, X_RB}, {0x400, X_DOWN}, {0x800, X_RIGHT},
                                                              {0x1000, X_LEFT}, {0x2000, X_UP}, {0x4000, X_BACK}, {0x8000, X_L3}, {0x80000, X_LB}};
  XPad p{};
  for (const auto& m : map)
    if (is & m.bit) p.buttons |= m.button;
  p.lt = BYTE((v[0] < 0 ? 0 : v[0]) >> 7), p.rt = BYTE((v[1] < 0 ? 0 : v[1]) >> 7);
  p.lx = v[2], p.ly = v[3], p.rx = v[4], p.ry = v[5];
  out = p;
  return true;
}
// The Bluetooth address of a pad. By cable the pad is asked; over Bluetooth that would change its reports, but Windows knows it.
uint64_t hid_serial(HANDLE d, bool dualsense, const HIDP_CAPS& caps) {
  wchar_t s[128] = L"";
  if (HidD_GetSerialNumberString(d, s, sizeof s) && wcslen(s) == 12) return wcstoull(s, nullptr, 16);
  uint8_t r[64] = {uint8_t(dualsense ? 0x09 : 0x12)};
  if (caps.InputReportByteLength != 64 || caps.FeatureReportByteLength > sizeof r || !HidD_GetFeature(d, r, sizeof r)) return 0;
  uint64_t n = 0;
  for (int i = 6; i > 0; i--) n = n << 8 | r[i];
  return n;
}
DWORD WINAPI hid_thread(void* number) {
  const int index = int(uintptr_t(number)), kind = index & ~1;
  const bool steam = kind == 2;
  HidPad& pad = g_hid[index];
  const HidPad& other = g_hid[index ^ 1];
  while ((index & 1) && !g_hid[kind].path[0]) Sleep(1000);  // a single pad is always the first of its kind
  for (;;) {
    // Find a PlayStation pad that is not the other one.
    AcquireSRWLockExclusive(&g_hidFind);
    HANDLE h = INVALID_HANDLE_VALUE;
    bool dualsense = false;
    DWORD len = 64;  // of a report: 64 over USB, more over Bluetooth, also for the short ones (the rest is padding)
    GUID guid;
    HidD_GetHidGuid(&guid);
    HDEVINFO set = SetupDiGetClassDevsW(&guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    SP_DEVICE_INTERFACE_DATA ifd{sizeof ifd};
    for (DWORD i = 0; set != INVALID_HANDLE_VALUE && h == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(set, nullptr, &guid, i, &ifd); i++) {
      DWORD need = 0;
      SetupDiGetDeviceInterfaceDetailW(set, &ifd, nullptr, 0, &need, nullptr);
      auto* det = static_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(calloc(1, need));
      if (!det) continue;
      det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
      if (SetupDiGetDeviceInterfaceDetailW(set, &ifd, det, need, nullptr, nullptr) && wcsncmp(det->DevicePath, other.path, 259)) {
        HANDLE d = CreateFileW(det->DevicePath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (d != INVALID_HANDLE_VALUE) {
          HIDD_ATTRIBUTES a{sizeof a};
          PHIDP_PREPARSED_DATA pp = nullptr;
          HIDP_CAPS caps{};
          bool ok = HidD_GetAttributes(d, &a) &&
                    (steam ? a.VendorID == 0x28de && a.ProductID >= 0x1302 && a.ProductID <= 0x1305 : a.VendorID == 0x054c && (a.ProductID == 0x0ce6 || a.ProductID == 0x0df2 || a.ProductID == 0x05c4 || a.ProductID == 0x09cc)) &&
                    HidD_GetPreparsedData(d, &pp) && HidP_GetCaps(pp, &caps) == HIDP_STATUS_SUCCESS &&
                    (steam ? caps.UsagePage == 0xff00 && caps.InputReportByteLength >= 18
                           : caps.UsagePage == 1 && (caps.Usage == 5 || caps.Usage == 4));  // the gamepad collection
          if (pp) HidD_FreePreparsedData(pp);
          uint64_t serial = 0;
          if (ok && !steam) {
            dualsense = a.ProductID == 0x0ce6 || a.ProductID == 0x0df2;
            serial = hid_serial(d, dualsense, caps);
            ok = !serial || serial != other.serial;  // else the other pad, by cable and Bluetooth at once
          }
          if (ok) {
            h = d;
            len = caps.InputReportByteLength;
            snprintf(pad.name, sizeof pad.name, "%s", steam ? "Steam Controller" : dualsense ? "DualSense" : "DualShock 4");
            wcsncpy(pad.path, det->DevicePath, 259);
            pad.serial = serial;
          } else {
            CloseHandle(d);
          }
        }
      }
      free(det);
    }
    if (set != INVALID_HANDLE_VALUE) SetupDiDestroyDeviceInfoList(set);
    ReleaseSRWLockExclusive(&g_hidFind);
    if (h == INVALID_HANDLE_VALUE) {
      Sleep(2000);
      continue;
    }
    logf("pad %d read directly: %s, reports of %lu bytes", index + 1, pad.name, len);
    uint8_t buf[1024];
    if (len < 10 || len > sizeof buf) len = sizeof buf;
    DWORD n = 0;
    while (ReadFile(h, buf, len, &n, nullptr)) {
      XPad p;
      const bool shortReport = !steam && buf[0] == 0x01 && len != 64;
      if (!(steam ? steam_parse(buf, n, p) : hid_parse(buf, n, dualsense, shortReport, p))) continue;
      EnterCriticalSection(&pad.lock);
      pad.state = p;
      pad.open = true;
      pad.onlyChanges = shortReport;
      pad.lastReport = GetTickCount();
      LeaveCriticalSection(&pad.lock);
    }
    EnterCriticalSection(&pad.lock);
    pad.open = false;
    pad.state = XPad{};
    LeaveCriticalSection(&pad.lock);
    CloseHandle(h);
    logf("pad %d disconnected", index + 1);
    Sleep(1000);
  }
}

bool hid_get(HidPad& pad, XPad& out) {
  EnterCriticalSection(&pad.lock);
  const bool ok = pad.open && (pad.onlyChanges || GetTickCount() - pad.lastReport < 1000);
  if (ok) out = pad.state;
  LeaveCriticalSection(&pad.lock);
  return ok;
}

// The time for "since when", never 0. (Not "| 1": that can lie a millisecond ahead, and the difference is huge then.)
DWORD tick() {
  const DWORD t = GetTickCount();
  return t ? t : 1;
}

struct Pad {
  int slot = -1;  // XInput slot; from 4 on: a pad read directly
  bool on = false;
  XPad now{};
} g_pads[2];
#ifdef WAWSS_TEST
int g_kind[2] = {-1, -1};  // "!kind 0 1": as if player 1 had an Xbox pad (0) and player 2 a PlayStation pad (1); -1: what is there
#endif
bool is_ps(const Pad& p) {
#ifdef WAWSS_TEST
  if (g_kind[&p - g_pads] >= 0) return g_kind[&p - g_pads] == 1;
#endif
  return slot_ps(p.slot);
}
bool pad_read(int slot, XPad& out) {
  if (slot >= 4) return hid_get(g_hid[slot - 4], out);
  return slot >= 0 && g_xget && g_xget(DWORD(slot), &out) == ERROR_SUCCESS;
}
int g_firstSlot = -1;  // the slot player 1 wants, chosen in the settings; -1: the first one found
void pads_swap() {
  const int a = g_pads[0].slot;
  g_pads[0].slot = g_pads[1].slot, g_pads[1].slot = a;
  g_firstSlot = g_pads[0].slot;
}
bool g_slotUsed[4] = {};  // as of the last look at all of them, once a second: asking an empty slot takes long
// Are two pads one, seen in two ways? They go down at the same moment, four times in a row, with the sticks alike.
// (The same buttons were not enough: two players in a menu do that at times, and player 2's pad was gone until it was plugged in again.)
struct PadTwin {
  int same = 0;
  WORD was[2] = {};
  DWORD since[2] = {}, apart = 0;  // apart: since when the two differ
  bool seen[2] = {};               // these buttons of the one were met by the other
};
bool pads_alike(PadTwin& t, const XPad& a, const XPad& b) {  // once per picture
  const DWORD now = tick();
  const WORD is[2] = {a.buttons, b.buttons};
  for (int k = 0; k < 2; k++) {
    if (is[k] == t.was[k]) continue;
    if (t.was[k] && !t.seen[k]) t.same = 0;  // a press of one pad only
    t.was[k] = is[k], t.since[k] = now, t.seen[k] = false;
  }
  if (is[0] != is[1] || abs(a.lx - b.lx) + abs(a.ly - b.ly) + abs(a.rx - b.rx) + abs(a.ry - b.ry) > 0x4000) {
    // for a moment: one is read later than the other. Longer: another player's pad
    if (!t.apart) t.apart = now;
    else if (now - t.apart > 150) t.same = 0;
    return false;
  }
  t.apart = 0;
  if (is[0] && !t.seen[0] && !t.seen[1]) t.same = abs(int(t.since[0] - t.since[1])) <= 80 ? t.same + 1 : 0;
  t.seen[0] = t.seen[1] = true;
  return t.same >= 4;
}
// Steam may present the PlayStation pad as an Xbox pad, too: then both show the same buttons at the same time.
// Other programs make a second PlayStation pad of it: so slot 5 is also compared with slot 4.
bool hid_is_double(int slot) {
  static struct {
    PadTwin with[kSlots];
    bool yes, before;  // before: it was one until it was unplugged, so one press is enough
  } seen[4] = {};
  auto& [with, yes, before] = seen[slot - 4];
  XPad hid, x;
  if (!pad_read(slot, hid)) {
    before |= yes;
    for (PadTwin& t : with) t = PadTwin{before ? 3 : 0};
    return yes = false;
  }
  if (yes) {  // of nothing, once Steam stopped showing it
    bool any = false;
    for (int i = 4; i < slot; i++) any |= pad_read(i, x);
    for (const bool used : g_slotUsed) any |= used;
    return yes = any;
  }
  for (int i = 0; i < slot; i++)
    if ((i >= 4 || g_slotUsed[i]) && pad_read(i, x) && pads_alike(with[i], x, hid)) {
      yes = true;
      logf("pad %d is also %s %d", slot - 3, i >= 4 ? "pad" : "XInput slot", i >= 4 ? i - 3 : i);
    }
  return yes;
}
void pads_assign() {  // the first one found is player 1's; who has one keeps it
  bool there[kSlots];
  XPad p;
  for (int i = 0; i < kSlots; i++) {
    there[i] = pad_read(i, p) && !(i >= 4 && hid_is_double(i));
    if (i < 4) g_slotUsed[i] = there[i];
  }
  for (int k = 0; k < 2; k++)
    if (g_pads[k].slot >= 0 && !there[g_pads[k].slot]) logf("player %d's pad is gone", k + 1), g_pads[k].slot = -1;
  if (g_firstSlot >= 0 && there[g_firstSlot]) {  // it may have been found later than the other one
    if (g_pads[1].slot == g_firstSlot) pads_swap();
    else if (g_pads[0].slot != g_firstSlot) g_pads[0].slot = g_firstSlot;
  }
  for (int k = 0; k < 2; k++)
    for (int i = 0; i < kSlots && g_pads[k].slot < 0; i++)
      if (there[i] && i != g_pads[1 - k].slot) g_pads[k].slot = i, logf("player %d: %s %d", k + 1, i >= 4 ? g_hid[i - 4].name : "XInput slot", i);
}
void pads_poll() {  // once per picture
  static DWORD scan = 0;
  for (int i = 4; i < kSlots; i++) hid_is_double(i);
  if (!scan || GetTickCount() - scan > 1000) scan = tick(), pads_assign();
  for (Pad& p : g_pads)
    if (!(p.on = pad_read(p.slot, p.now))) p.now = XPad{};
}
void pads_init() {
  for (HidPad& pad : g_hid) InitializeCriticalSection(&pad.lock);
  for (int i = 0; i < 4; i++) CloseHandle(CreateThread(nullptr, 0, hid_thread, reinterpret_cast<void*>(uintptr_t(i)), 0, nullptr));
}
