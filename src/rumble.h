// Rumble of both controllers, from what happens to a player. The motors are set by a thread of their own.
#pragma once
#include "pads.h"
#include <cmath>
using XInputSetState_t = DWORD(WINAPI*)(DWORD, WORD*);
bool g_rumble[2] = {true, true};
struct RumbleOut { volatile int slot; volatile int low, high; } g_rumbleOut[2] = {{-1, 0, 0}, {-1, 0, 0}};  // 0 to 255: the heavy and the light motor
volatile DWORD g_rumbleAt = 0;  // last picture that said something
void ps_rumble(int index, int low, int high) {
  static HANDLE h[4] = {INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE, INVALID_HANDLE_VALUE};
  static wchar_t path[4][260] = {};
  static int length[4] = {};
  AcquireSRWLockShared(&g_hidFind);
  const bool other = wcscmp(path[index], g_hid[index].path) != 0;
  if (other) wcscpy(path[index], g_hid[index].path);
  ReleaseSRWLockShared(&g_hidFind);
  if (other || !g_hid[index].open) {
    if (h[index] != INVALID_HANDLE_VALUE) CloseHandle(h[index]), h[index] = INVALID_HANDLE_VALUE;
    if (!other) return;
  }
  if (h[index] == INVALID_HANDLE_VALUE) {
    h[index] = CreateFileW(path[index], GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h[index] == INVALID_HANDLE_VALUE) return;
    PHIDP_PREPARSED_DATA pp = nullptr;
    HIDP_CAPS caps{};
    if (HidD_GetPreparsedData(h[index], &pp)) HidP_GetCaps(pp, &caps), HidD_FreePreparsedData(pp);
    length[index] = caps.OutputReportByteLength;
  }
  uint8_t r[64] = {};
  if (index >= 2 && length[index] >= 10 && length[index] <= 64) {  // Steam Controller: 0x80, kind, strength, then speed and gain of the left and the right side
    r[0] = 0x80;
    r[4] = uint8_t(low), r[5] = uint8_t(low), r[7] = uint8_t(high), r[8] = uint8_t(high);
  } else if (length[index] == 48) r[0] = 0x02, r[1] = 0x03, r[3] = uint8_t(high), r[4] = uint8_t(low);       // DualSense
  else if (length[index] == 32) r[0] = 0x05, r[1] = 0x01, r[4] = uint8_t(high), r[5] = uint8_t(low);  // DualShock 4
  else return;
  DWORD n = 0;
  const BOOL sent = WriteFile(h[index], r, DWORD(length[index]), &n, nullptr);
  static bool told[4] = {};
  if (!told[index]) told[index] = true, logf("rumble of pad %d: %s", index + 1, sent ? "ok" : "FAILED");
  if (!sent) CloseHandle(h[index]), h[index] = INVALID_HANDLE_VALUE, path[index][0] = 0;
}
DWORD WINAPI rumble_thread(void*) {
  XInputSetState_t set = nullptr;
  struct { int slot = -1, low = 0, high = 0; DWORD at = 0; } was[2];
  auto send = [&](int slot, int low, int high) {
    WORD speeds[2] = {WORD(low * 257), WORD(high * 257)};
    if (slot >= 4) ps_rumble(slot - 4, low, high);
    else if (slot >= 0 && set) set(DWORD(slot), speeds);
  };
  for (;; Sleep(8)) {
    const DWORD now = GetTickCount();
    for (const char* dll : {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"})  // whichever the reading part has loaded by now
      if (const HMODULE m = !set && g_rumbleAt ? GetModuleHandleA(dll) : nullptr) set = reinterpret_cast<XInputSetState_t>(GetProcAddress(m, "XInputSetState"));
    const bool alive = int(now - g_rumbleAt) < 250;  // loading or hanging: quiet
    for (int p = 0; p < 2; p++) {
      const int slot = g_rumbleOut[p].slot, low = alive ? g_rumbleOut[p].low : 0, high = alive ? g_rumbleOut[p].high : 0;
      if (slot != was[p].slot && (was[p].low || was[p].high)) send(was[p].slot, 0, 0);
      const bool moved = slot != was[p].slot ? low || high : abs(low - was[p].low) > 6 || abs(high - was[p].high) > 6 || (!low != !was[p].low) || (!high != !was[p].high);
      if (moved || ((low || high) && now - was[p].at > (slot >= 6 ? 40u : 1000u))) send(slot, low, high), was[p].at = now, was[p].low = low, was[p].high = high;
      was[p].slot = slot;
    }
  }
}
struct Rumbler {
  int shots = 0, health = 0;
  bool known = false, down = false;
  DWORD shotUntil = 0, hurtUntil = 0;
  float shotLow = 0, shotHigh = 0, hurt = 0;
};
Rumbler g_rumbler[2];
// shots: a number that grows with every shot
void rumble_player(int p, int slot, int shots, int health, bool down) {
  Rumbler& r = g_rumbler[p];
  const DWORD now = GetTickCount();
  if (r.known && shots != r.shots) {
    const float s = 0.5f;
    r.shotLow = s * s, r.shotHigh = s, r.shotUntil = now + 80;
  }
  if (r.known && health < r.health) r.hurt = fminf(1.f, 0.35f + float(r.health - health) / 80.f), r.hurtUntil = now + 220;
  if (r.known && down && !r.down) r.hurt = 1.f, r.hurtUntil = now + 600;
  r.shots = shots, r.health = health, r.down = down, r.known = true;
  float low = 0, high = 0;
  if (int(r.shotUntil - now) > 0) low = fmaxf(low, r.shotLow), high = fmaxf(high, r.shotHigh);
  if (int(r.hurtUntil - now) > 0) low = fmaxf(low, r.hurt), high = fmaxf(high, r.hurt * 0.6f);
  const bool on = g_rumble[p] && slot >= 0;
  g_rumbleOut[p].slot = slot;
  g_rumbleOut[p].low = on ? int(low * 255) : 0;
  g_rumbleOut[p].high = on ? int(high * 255) : 0;
}
void rumble_quiet() {
  for (int p = 0; p < 2; p++) {
    g_rumbler[p].known = false;
    g_rumbleOut[p].low = 0;
    g_rumbleOut[p].high = 0;
  }
}
