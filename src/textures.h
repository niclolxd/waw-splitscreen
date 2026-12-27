// The game keeps every picture twice: on the graphics card and, for a card that forgets, once more in its own 2 GB ("managed"). On a large map there is hardly
// anything left. Direct3D 9Ex, part of Windows since Vista, does not forget, so one copy is enough: a picture goes through a passing copy to the card, and that is
// given back at once. If the computer does not have it, or save_memory in wawss.cfg is 0, everything stays as it was.
#pragma once
#include <d3d9.h>
#include <map>
#include <memory>
struct Passing { IDirect3DBaseTexture9* copy; DWORD at; uint32_t left; };  // the copy in the game's memory while a picture is being filled
std::map<IDirect3DBaseTexture9*, Passing> g_passing;
CRITICAL_SECTION g_passingLock;
void* g_d3d[16];  // what the exchanged functions were
enum { T_TEXTURE, T_VOLUME, T_CUBE, T_VERTICES, T_INDICES, T_RESET, T_LOCK, T_UNLOCK, T_CUBE_LOCK, T_CUBE_UNLOCK, T_CREATE, T_PRESENT, T_CHAIN, T_MORE_CHAIN, T_CHAIN_PRESENT };
int g_pictures = 0;
uint64_t g_picturesFailed = 0;
template <class F> void swap_entry(void* object, int n, F mine, int was) {
  void** const t = *static_cast<void***>(object);
  if (t[n] == reinterpret_cast<void*>(mine)) return;
  DWORD old;
  VirtualProtect(t + n, 4, PAGE_READWRITE, &old);
  g_d3d[was] = t[n], t[n] = reinterpret_cast<void*>(mine);
  VirtualProtect(t + n, 4, old, &old);
}
bool only_on_card(const D3DSURFACE_DESC& d) { return d.Pool == D3DPOOL_DEFAULT && !(d.Usage & (D3DUSAGE_DYNAMIC | D3DUSAGE_RENDERTARGET | D3DUSAGE_DEPTHSTENCIL)); }
struct PassingLock {
  PassingLock() { EnterCriticalSection(&g_passingLock); }
  ~PassingLock() { LeaveCriticalSection(&g_passingLock); }
};
IDirect3DBaseTexture9* passing_of(IDirect3DBaseTexture9* t, bool cube, const D3DSURFACE_DESC& top) {
  const auto it = g_passing.find(t);
  if (it != g_passing.end()) return it->second.at = GetTickCount(), it->second.copy;
  IDirect3DDevice9* device = nullptr;
  if (FAILED(t->GetDevice(&device))) return nullptr;
  IDirect3DBaseTexture9* copy = nullptr;
  HRESULT r;
  if (cube) r = device->CreateCubeTexture(top.Width, t->GetLevelCount(), 0, top.Format, D3DPOOL_SYSTEMMEM, reinterpret_cast<IDirect3DCubeTexture9**>(&copy), nullptr);
  else r = device->CreateTexture(top.Width, top.Height, t->GetLevelCount(), 0, top.Format, D3DPOOL_SYSTEMMEM, reinterpret_cast<IDirect3DTexture9**>(&copy), nullptr);
  device->Release();
  if (FAILED(r)) return logf("textures: no passing copy of %u x %u: %lx", top.Width, top.Height, r), nullptr;
  g_passing[t] = {copy, GetTickCount(), t->GetLevelCount() * (cube ? 6 : 1)};
  return copy;
}
void passing_done(IDirect3DBaseTexture9* t) {
  const auto it = g_passing.find(t);
  if (it != g_passing.end()) it->second.copy->Release(), g_passing.erase(it);
}
void to_card(IDirect3DSurface9* from, IDirect3DSurface9* to) {
  IDirect3DDevice9* device = nullptr;
  if (from && to && SUCCEEDED(to->GetDevice(&device))) {
    const HRESULT r = device->UpdateSurface(from, nullptr, to, nullptr);
    if (FAILED(r) && g_picturesFailed++ < 5) logf("textures: not taken by the card: %lx", r);
    device->Release();
  }
  if (from) from->Release();
  if (to) to->Release();
}
HRESULT WINAPI texture_lock(IDirect3DTexture9* t, UINT level, D3DLOCKED_RECT* out, const RECT* rect, DWORD flags) {
  D3DSURFACE_DESC d;
  if (FAILED(t->GetLevelDesc(0, &d)) || !only_on_card(d)) return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DTexture9*, UINT, D3DLOCKED_RECT*, const RECT*, DWORD)>(g_d3d[T_LOCK])(t, level, out, rect, flags);
  PassingLock lock;
  auto* copy = static_cast<IDirect3DTexture9*>(passing_of(t, false, d));
  const HRESULT r = copy ? copy->LockRect(level, out, rect, flags & ~DWORD(D3DLOCK_DISCARD | D3DLOCK_NOOVERWRITE)) : D3DERR_INVALIDCALL;
  if (FAILED(r)) logf("textures: %u x %u, format %x, level %u of %lu cannot be filled: %lx", d.Width, d.Height, unsigned(d.Format), level, t->GetLevelCount(), r);
  return r;
}
HRESULT WINAPI texture_unlock(IDirect3DTexture9* t, UINT level) {
  D3DSURFACE_DESC d;
  if (FAILED(t->GetLevelDesc(0, &d)) || !only_on_card(d)) return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DTexture9*, UINT)>(g_d3d[T_UNLOCK])(t, level);
  PassingLock lock;
  const auto it = g_passing.find(t);
  if (it == g_passing.end()) return D3DERR_INVALIDCALL;
  auto* copy = static_cast<IDirect3DTexture9*>(it->second.copy);
  const HRESULT r = copy->UnlockRect(level);
  IDirect3DSurface9 *from = nullptr, *to = nullptr;
  copy->GetSurfaceLevel(level, &from), t->GetSurfaceLevel(level, &to);
  to_card(from, to);
  if (!--it->second.left) passing_done(t);  // filled from the smallest size to the largest, each once
  return r;
}
HRESULT WINAPI cube_lock(IDirect3DCubeTexture9* t, D3DCUBEMAP_FACES face, UINT level, D3DLOCKED_RECT* out, const RECT* rect, DWORD flags) {
  D3DSURFACE_DESC d;
  if (FAILED(t->GetLevelDesc(0, &d)) || !only_on_card(d))
    return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DCubeTexture9*, D3DCUBEMAP_FACES, UINT, D3DLOCKED_RECT*, const RECT*, DWORD)>(g_d3d[T_CUBE_LOCK])(t, face, level, out, rect, flags);
  PassingLock lock;
  auto* copy = static_cast<IDirect3DCubeTexture9*>(passing_of(t, true, d));
  const HRESULT r = copy ? copy->LockRect(face, level, out, rect, flags & ~DWORD(D3DLOCK_DISCARD | D3DLOCK_NOOVERWRITE)) : D3DERR_INVALIDCALL;
  if (FAILED(r)) logf("textures: cube %u, format %x, level %u cannot be filled: %lx", d.Width, unsigned(d.Format), level, r);
  return r;
}
HRESULT WINAPI cube_unlock(IDirect3DCubeTexture9* t, D3DCUBEMAP_FACES face, UINT level) {
  D3DSURFACE_DESC d;
  if (FAILED(t->GetLevelDesc(0, &d)) || !only_on_card(d)) return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DCubeTexture9*, D3DCUBEMAP_FACES, UINT)>(g_d3d[T_CUBE_UNLOCK])(t, face, level);
  PassingLock lock;
  const auto it = g_passing.find(t);
  if (it == g_passing.end()) return D3DERR_INVALIDCALL;
  auto* copy = static_cast<IDirect3DCubeTexture9*>(it->second.copy);
  const HRESULT r = copy->UnlockRect(face, level);
  IDirect3DSurface9 *from = nullptr, *to = nullptr;
  copy->GetCubeMapSurface(face, level, &from), t->GetCubeMapSurface(face, level, &to);
  to_card(from, to);
  if (!--it->second.left) passing_done(t);
  return r;
}
void textures_frame() {  // copies whose picture was not finished
  static DWORD last = 0;
  if (!g_d3d[T_CREATE] || GetTickCount() - last < 500) return;
  last = GetTickCount();
  PassingLock lock;
  for (auto it = g_passing.begin(); it != g_passing.end();)
    if (GetTickCount() - it->second.at > 3000) it->second.copy->Release(), it = g_passing.erase(it);
    else ++it;
}
void fresh(IDirect3DBaseTexture9* t) {  // a new picture often gets the address of one that is gone, and a copy of that one may still wait here
  PassingLock lock;
  passing_done(t);
}
HRESULT WINAPI make_texture(IDirect3DDevice9* d, UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT f, D3DPOOL pool, IDirect3DTexture9** out, HANDLE* share) {
  const bool ours = pool == D3DPOOL_MANAGED;
  const HRESULT r = reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DTexture9**, HANDLE*)>(g_d3d[T_TEXTURE])(d, w, h, levels, usage, f, ours ? D3DPOOL_DEFAULT : pool, out, share);
  if (FAILED(r)) return logf("textures: %u x %u, format %x, pool %d: %lx", w, h, unsigned(f), int(pool), r), r;
  if (ours) g_pictures++, fresh(*out), swap_entry(*out, 19, texture_lock, T_LOCK), swap_entry(*out, 20, texture_unlock, T_UNLOCK);
  return r;
}
HRESULT WINAPI make_volume(IDirect3DDevice9* d, UINT w, UINT h, UINT deep, UINT levels, DWORD usage, D3DFORMAT f, D3DPOOL pool, IDirect3DVolumeTexture9** out, HANDLE* share) {
  if (pool == D3DPOOL_MANAGED) pool = D3DPOOL_DEFAULT, usage |= D3DUSAGE_DYNAMIC;  // few and small
  return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DVolumeTexture9**, HANDLE*)>(g_d3d[T_VOLUME])(d, w, h, deep, levels, usage, f, pool, out, share);
}
HRESULT WINAPI make_cube(IDirect3DDevice9* d, UINT w, UINT levels, DWORD usage, D3DFORMAT f, D3DPOOL pool, IDirect3DCubeTexture9** out, HANDLE* share) {
  const bool ours = pool == D3DPOOL_MANAGED;
  const HRESULT r = reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DCubeTexture9**, HANDLE*)>(g_d3d[T_CUBE])(d, w, levels, usage, f, ours ? D3DPOOL_DEFAULT : pool, out, share);
  if (SUCCEEDED(r) && ours) g_pictures++, fresh(*out), swap_entry(*out, 19, cube_lock, T_CUBE_LOCK), swap_entry(*out, 20, cube_unlock, T_CUBE_UNLOCK);
  return r;
}
HRESULT WINAPI make_vertices(IDirect3DDevice9* d, UINT n, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer9** out, HANDLE* share) {
  return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, DWORD, DWORD, D3DPOOL, IDirect3DVertexBuffer9**, HANDLE*)>(g_d3d[T_VERTICES])(d, n, usage, fvf, pool == D3DPOOL_MANAGED ? D3DPOOL_DEFAULT : pool, out, share);
}
HRESULT WINAPI make_indices(IDirect3DDevice9* d, UINT n, DWORD usage, D3DFORMAT f, D3DPOOL pool, IDirect3DIndexBuffer9** out, HANDLE* share) {
  return reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DIndexBuffer9**, HANDLE*)>(g_d3d[T_INDICES])(d, n, usage, f, pool == D3DPOOL_MANAGED ? D3DPOOL_DEFAULT : pool, out, share);
}
D3DDISPLAYMODEEX* full_mode(const D3DPRESENT_PARAMETERS* p, D3DDISPLAYMODEEX* m) {  // only for a picture without a window
  if (p->Windowed) return nullptr;
  *m = {sizeof *m, p->BackBufferWidth, p->BackBufferHeight, p->FullScreen_RefreshRateInHz, p->BackBufferFormat, D3DSCANLINEORDERING_PROGRESSIVE};
  return m;
}
HRESULT WINAPI device_reset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p) {
  D3DDISPLAYMODEEX m;
  const HRESULT r = static_cast<IDirect3DDevice9Ex*>(d)->ResetEx(p, full_mode(p, &m));
  return logf("textures: the picture is set up anew: %lx", r), r;
}
HRESULT shown(HRESULT r) {  // 9Ex has news besides errors; the game takes everything but 0 for an error, and ended when it was put aside
  static HRESULT last = 0;
  if (r != last) logf("textures: picture shown: %lx", last = r);
  if (r == S_PRESENT_OCCLUDED) Sleep(15);  // nobody sees it
  return SUCCEEDED(r) ? D3D_OK : r;
}
#ifdef WAWSS_TEST
// "!shots NAME COUNT GAP": pictures of the whole window, half as large, from the game itself: also with no screen on. Beside the mod, in shots/NAME-N.bmp.
struct { char name[40]; int left, n; DWORD gap, next; } g_shots;
void take_shot(IDirect3DDevice9* d) {
  if (g_shots.left <= 0 || GetTickCount() < g_shots.next) return;
  g_shots.next = GetTickCount() + g_shots.gap, g_shots.left--;
  IDirect3DSurface9 *back = nullptr, *small = nullptr, *copy = nullptr;
  D3DSURFACE_DESC s;
  D3DLOCKED_RECT r;
  if (SUCCEEDED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) && SUCCEEDED(back->GetDesc(&s))) {
    const int w = s.Width / 2, h = s.Height / 2;
    if (SUCCEEDED(d->CreateRenderTarget(w, h, s.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &small, nullptr)) && SUCCEEDED(d->StretchRect(back, nullptr, small, nullptr, D3DTEXF_LINEAR)) &&
        SUCCEEDED(d->CreateOffscreenPlainSurface(w, h, s.Format, D3DPOOL_SYSTEMMEM, &copy, nullptr)) && SUCCEEDED(d->GetRenderTargetData(small, copy)) && SUCCEEDED(copy->LockRect(&r, nullptr, D3DLOCK_READONLY))) {
      char path[MAX_PATH];
      HMODULE self = nullptr;
      GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<const char*>(&g_shots), &self);
      GetModuleFileNameA(self, path, sizeof path);
      if (char* const end = strrchr(path, '\\')) strcpy(end, "\\shots"), CreateDirectoryA(path, nullptr);
      snprintf(path + strlen(path), sizeof path - strlen(path), "\\%s-%02d.bmp", g_shots.name, g_shots.n++);
      if (FILE* f = fopen(path, "wb")) {
        BITMAPFILEHEADER a{0x4d42, DWORD(54 + w * h * 4), 0, 0, 54};
        BITMAPINFOHEADER b{40, w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        fwrite(&a, sizeof a, 1, f), fwrite(&b, sizeof b, 1, f);
        for (int y = 0; y < h; y++) fwrite(static_cast<char*>(r.pBits) + y * r.Pitch, 4, w, f);
        fclose(f);
      }
      copy->UnlockRect();
    } else logf("shots: no picture"), g_shots.left = 0;
  }
  if (copy) copy->Release();
  if (small) small->Release();
  if (back) back->Release();
}
#endif
HRESULT WINAPI device_present(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND window, const RGNDATA* region) {
#ifdef WAWSS_TEST
  take_shot(d);
#endif
  return shown(reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*)>(g_d3d[T_PRESENT])(d, a, b, window, region));
}
HRESULT WINAPI chain_present(IDirect3DSwapChain9* c, const RECT* a, const RECT* b, HWND window, const RGNDATA* region, DWORD flags) {
#ifdef WAWSS_TEST
  if (IDirect3DDevice9* d; SUCCEEDED(c->GetDevice(&d))) take_shot(d), d->Release();
#endif
  return shown(reinterpret_cast<HRESULT(WINAPI*)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD)>(g_d3d[T_CHAIN_PRESENT])(c, a, b, window, region, flags));
}
HRESULT WINAPI device_chain(IDirect3DDevice9* d, UINT n, IDirect3DSwapChain9** out) {
  const HRESULT r = reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, UINT, IDirect3DSwapChain9**)>(g_d3d[T_CHAIN])(d, n, out);
  if (SUCCEEDED(r) && *out) swap_entry(*out, 3, chain_present, T_CHAIN_PRESENT);
  return r;
}
HRESULT WINAPI device_more_chain(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* p, IDirect3DSwapChain9** out) {
  const HRESULT r = reinterpret_cast<HRESULT(WINAPI*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*, IDirect3DSwapChain9**)>(g_d3d[T_MORE_CHAIN])(d, p, out);
  if (SUCCEEDED(r) && *out) swap_entry(*out, 3, chain_present, T_CHAIN_PRESENT);
  return r;
}
void pictures_forget();  // lobby.h
HRESULT WINAPI device_create(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, HWND window, DWORD flags, D3DPRESENT_PARAMETERS* p, IDirect3DDevice9** out) {
  D3DDISPLAYMODEEX m;
  IDirect3DDevice9Ex* d = nullptr;
  pictures_forget();
  {  // A copy still waiting keeps the device before this one alive. Given back seconds later (textures_frame), it ended while the new one was drawing, and the driver crashed.
    PassingLock lock;
    if (!g_passing.empty()) logf("textures: %u copies of the picture before given back", unsigned(g_passing.size()));
    for (auto& p : g_passing) p.second.copy->Release();
    g_passing.clear();
  }
  const HRESULT r = static_cast<IDirect3D9Ex*>(d3d)->CreateDeviceEx(adapter, type, window, flags | D3DCREATE_MULTITHREADED, p, full_mode(p, &m), &d);
  logf("textures: device %lx", r);
  if (FAILED(r)) return r;
  swap_entry(d, 16, device_reset, T_RESET), swap_entry(d, 17, device_present, T_PRESENT), swap_entry(d, 13, device_more_chain, T_MORE_CHAIN), swap_entry(d, 14, device_chain, T_CHAIN), swap_entry(d, 23, make_texture, T_TEXTURE), swap_entry(d, 24, make_volume, T_VOLUME), swap_entry(d, 25, make_cube, T_CUBE);
  swap_entry(d, 26, make_vertices, T_VERTICES), swap_entry(d, 27, make_indices, T_INDICES);
  return *out = d, r;
}
bool g_saveMemory = true;
IDirect3D9* WINAPI d3d_create(UINT version) {
  const HMODULE dll = GetModuleHandleA("d3d9.dll");
  const auto make = reinterpret_cast<HRESULT(WINAPI*)(UINT, IDirect3D9Ex**)>(GetProcAddress(dll, "Direct3DCreate9Ex"));
  IDirect3D9Ex* ex = nullptr;
  if (make && SUCCEEDED(make(version, &ex)) && ex) return swap_entry(ex, 16, device_create, T_CREATE), ex;
  logf("textures: no 9Ex here, everything as before");
  return reinterpret_cast<IDirect3D9*(WINAPI*)(UINT)>(GetProcAddress(dll, "Direct3DCreate9"))(version);
}
bool install_textures() {
  char path[MAX_PATH + 20], line[200];
  snprintf(path, sizeof path, "%swawss.cfg", g_dir);
  if (FILE* f = fopen(path, "r")) {
    while (fgets(line, sizeof line, f))
      if (int v; sscanf(line, "save_memory %d", &v) == 1) g_saveMemory = v != 0;
    fclose(f);
  }
  if (!g_saveMemory) return logf("textures: as before, by the settings"), true;
  if (at<uintptr_t>(0x3bf3b04)) return logf("textures: the picture is set up already"), false;
  uintptr_t& place = at<uintptr_t>(0x7eb46c);  // Direct3DCreate9 in the game's list of imports
  if (place != uintptr_t(GetProcAddress(GetModuleHandleA("d3d9.dll"), "Direct3DCreate9"))) return logf("textures: another mod has the picture"), false;
  InitializeCriticalSection(&g_passingLock);
  DWORD old;
  VirtualProtect(&place, 4, PAGE_READWRITE, &old);
  place = uintptr_t(&d3d_create);
  VirtualProtect(&place, 4, old, &old);
  return true;
}
