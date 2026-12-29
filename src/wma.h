/*
 * WMA 2 decoder for the sounds of the game ("xWMA"), written after libavcodec/wma.c and wmadec.c of FFmpeg 4.4,
 * copyright (c) 2002 The FFmpeg Project. This file and wmadata.h are free software under the GNU Lesser General
 * Public License 2.1 or later (docs/LGPL-2.1.txt), without any warranty.
 *
 * Why: Proton (Steam Deck, SteamOS, Linux) has no working decoder for them. Every sound of this kind was silent there:
 * the boards and the cha-ching, the beginning of a dog round and its announcer, a good part of the others.
 * Only what these files use: version 2, exponents as codes, bit reservoir, blocks of different length.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
#include "wmadata.h"

namespace wma {

struct Bits {
  const uint8_t* p = nullptr;
  int size = 0, at = 0;  // in bits; behind the end there are only zeros
  int one() {
    const int b = at < size ? p[at >> 3] >> (7 - (at & 7)) & 1 : 0;
    at++;
    return b;
  }
  int get(int n) {
    unsigned v = 0;
    while (n--) v = v << 1 | unsigned(one());
    return int(v);
  }
  int left() const { return size - at; }
};

struct Codes {  // a tree: two ways from each knot, or ~symbol
  std::vector<int> way;
  void clear() { way.assign(2, 0); }
  void add(uint32_t code, int bits, int symbol) {
    int k = 0;
    for (int i = bits - 1; i >= 0; i--) {
      const int b = int(code >> i & 1);
      if (!i) { way[size_t(k + b)] = ~symbol; return; }
      if (way[size_t(k + b)] <= 0) {
        way[size_t(k + b)] = int(way.size());
        way.insert(way.end(), 2, 0);
      }
      k = way[size_t(k + b)];
    }
  }
  int read(Bits& in) const {  // -1000: no such code
    for (int k = 0;;) {
      const int w = way[size_t(k + in.one())];
      if (w < 0) return ~w;
      if (!w) return -1000;
      k = w;
    }
  }
};

class Decoder {
  static constexpr int kMostFrame = 2048, kMinBits = 7, kSizes = 5, kHigh = 16, kNoise = 8192, kMost = 32768;
  struct Turn { std::vector<float> c, s, wc, ws; };  // of the transform of one block length
  int channels, rate, align, sizes, offsetBits, frameBits, frameLen;  // a frame: 2048 samples, or 1024
  bool noise = true;
  Bits in;
  Codes exponentCodes, gainCodes, coefCodes[2];
  std::vector<int> run[2];
  std::vector<float> level[2];
  int bandN[kSizes]{}, band[kSizes][25]{}, highStart[kSizes]{}, end[kSizes]{}, highN[kSizes]{}, high[kSizes][kHigh]{};
  Turn turn[kSizes];
  std::vector<float> window[kSizes];
  int highOn[2][kHigh]{}, highValue[2][kHigh]{};
  int lenBits = 0, nextBits = 0, prevBits = 0, len = 0, pos = 0;
  bool reset = true, mid = false, coded[2]{}, known[2]{};
  int exponentSize[2]{};
  float most[2] = {1, 1}, exponents[2][kMostFrame + 64]{}, raw[2][kMostFrame]{}, coefs[2][kMostFrame + 64]{}, out[kMostFrame * 2]{}, frame[2][kMostFrame * 2]{};
  uint8_t last[kMost + 64]{};
  int lastAt = 0, lastN = 0, noiseAt = 0;
  float noiseTable[kNoise], noiseMult = 0.02f;

  void transform(const float* x, int k) {  // the inverse MDCT: len values to 2 * len, by way of a DCT-IV
    const int n = frameLen >> k, h = n / 2;
    const Turn& t = turn[k];
    static thread_local std::vector<float> re, im, c;
    re.resize(size_t(h)), im.resize(size_t(h)), c.resize(size_t(n));
    for (int i = 0, j = 0; i < h; i++) {  // turned, and at the place with the bits the other way round
      const float a = x[2 * i], b = x[n - 1 - 2 * i], co = t.c[size_t(i)], si = t.s[size_t(i)];
      re[size_t(j)] = a * co + b * si, im[size_t(j)] = b * co - a * si;
      int m = h >> 1;
      while (m && j & m) j ^= m, m >>= 1;
      j |= m;
    }
    for (int l = 2; l <= h; l *= 2)
      for (int i = 0; i < h; i += l)
        for (int q = 0; q < l / 2; q++) {
          const size_t u = size_t(i + q), v = u + size_t(l / 2), w = size_t(q * (h / l));
          const float r = re[v] * t.wc[w] + im[v] * t.ws[w], s = im[v] * t.wc[w] - re[v] * t.ws[w];
          re[v] = re[u] - r, im[v] = im[u] - s, re[u] += r, im[u] += s;
        }
    for (int i = 0; i < h; i++) {
      const float co = t.c[size_t(i)], si = t.s[size_t(i)];
      c[size_t(2 * i)] = re[size_t(i)] * co + im[size_t(i)] * si;
      c[size_t(n - 1 - 2 * i)] = re[size_t(i)] * si - im[size_t(i)] * co;
    }
    const float scale = 1 / 32768.f;
    for (int i = 0; i < h; i++) out[i] = -scale * c[size_t(i + h)];
    for (int i = h; i < 3 * h; i++) out[i] = scale * c[size_t(3 * h - 1 - i)];
    for (int i = 3 * h; i < 2 * n; i++) out[i] = scale * c[size_t(i - 3 * h)];
  }
  void add_window(float* to) {
    const float* from = out;
    int n = len, side = 0;
    if (lenBits > prevBits) n = 1 << prevBits, side = (len - n) / 2;
    const float* w = window[frameBits - (lenBits < prevBits ? lenBits : prevBits)].data();
    for (int i = 0; i < n; i++) to[side + i] += from[side + i] * w[i];
    if (side) memcpy(to + side + n, from + side + n, size_t(side) * sizeof(float));
    to += len, from += len, n = len, side = 0;
    if (lenBits > nextBits) n = 1 << nextBits, side = (len - n) / 2;
    w = window[frameBits - (lenBits < nextBits ? lenBits : nextBits)].data();
    memcpy(to, from, size_t(side) * sizeof(float));
    for (int i = 0; i < n; i++) to[side + i] = from[side + i] * w[n - 1 - i];
    memset(to + side + n, 0, size_t(side) * sizeof(float));
  }
  bool read_exponents(int ch, int k) {
    int e = 36, q = 0;
    float top = 0;
    for (int b = 0; q < len; b++) {
      if (b >= bandN[k]) return false;
      const int code = exponentCodes.read(in);
      e += code - 60;
      if (code < 0 || e < -60 || e > 95) return false;
      const float v = powf(10, float(e) / 16);
      if (v > top) top = v;
      for (int i = 0; i < band[k][b] && q < len; i++) exponents[ch][q++] = v;
    }
    most[ch] = top;
    return true;
  }
  float next_noise() {
    const float v = noiseTable[noiseAt];
    noiseAt = (noiseAt + 1) & (kNoise - 1);
    return v;
  }
  int block() {  // 1: the last of its frame, -1: broken
    int n = 0;
    while ((sizes - 1) >> n) n++;
    const auto size = [&](int& to) {
      const int v = in.get(n);
      to = frameBits - v;
      return v < sizes;
    };
    if (reset) {
      reset = false;
      if (!size(prevBits) || !size(lenBits)) return -1;
    } else {
      prevBits = lenBits, lenBits = nextBits;
    }
    if (!size(nextBits)) return -1;
    len = 1 << lenBits;
    if (pos + len > frameLen) return -1;
    if (channels == 2) mid = in.one();
    bool any = false;
    for (int ch = 0; ch < channels; ch++) coded[ch] = in.one(), any |= coded[ch];
    const int k = frameBits - lenBits;
    if (any && !spectrum(k)) return -1;
    for (int ch = 0; ch < channels; ch++) {
      if (coded[ch]) transform(coefs[ch], k);
      else if (!(mid && ch == 1)) memset(out, 0, sizeof out);
      add_window(&frame[ch][frameLen / 2 + pos - len / 2]);
    }
    pos += len;
    return pos >= frameLen;
  }
  bool spectrum(int k) {
    int gain = 1, count[2] = {end[k], end[k]};
    for (int a = 127; a == 127; gain += a) {
      if (in.left() < 7) return false;
      a = in.get(7);
    }
    const int bits = gain < 15 ? 13 : gain < 32 ? 12 : gain < 40 ? 11 : gain < 45 ? 10 : 9;
    if (noise) {
      for (int ch = 0; ch < channels; ch++)
        for (int i = 0; coded[ch] && i < highN[k]; i++)
          if ((highOn[ch][i] = in.one())) count[ch] -= high[k][i];
      for (int ch = 0; ch < channels; ch++) {
        bool first = true;
        for (int i = 0, v = 0; coded[ch] && i < highN[k]; i++) {
          if (!highOn[ch][i]) continue;
          v = first ? in.get(7) - 19 : v + gainCodes.read(in) - 18;
          first = false, highValue[ch][i] = v;
        }
      }
    }
    if (lenBits == frameBits || in.one())
      for (int ch = 0; ch < channels; ch++) {
        if (!coded[ch]) continue;
        if (!read_exponents(ch, k)) return false;
        exponentSize[ch] = k, known[ch] = true;
      }
    for (int ch = 0; ch < channels; ch++)
      if (coded[ch] && !known[ch]) return false;
    for (int ch = 0; ch < channels; ch++) {
      if (!coded[ch]) continue;
      const int t = ch == 1 && mid;
      memset(raw[ch], 0, size_t(len) * sizeof(float));
      for (int o = 0; o < count[ch]; o++) {
        const int code = coefCodes[t].read(in);
        if (code == 1) break;
        if (code < 0) return false;
        float v;
        if (code > 1) o += run[t][size_t(code)], v = level[t][size_t(code)];
        else v = float(in.get(bits)), o += in.get(frameBits);
        raw[ch][o & (len - 1)] = in.one() ? v : -v;
      }
    }
    const float norm = 2.f / float(len);
    for (int ch = 0; ch < channels; ch++) {
      if (!coded[ch]) continue;
      const int es = exponentSize[ch];
      const auto ex = [&](int i) { return exponents[ch][i << k >> es]; };  // the exponents may be those of a block of another length
      const float mult = powf(10, float(gain) * 0.05f) / most[ch] * norm;
      float* c = coefs[ch];
      const float* r = raw[ch];
      if (!noise) {
        for (int i = 0; i < count[ch]; i++) *c++ = r[i] * ex(i) * mult;
        while (c < coefs[ch] + len) *c++ = 0;
        continue;
      }
      float power[kHigh]{};
      int lastHigh = 0, base = highStart[k] << k >> es;
      const float* const all = exponents[ch];
      for (int j = 0; j < highN[k]; base += high[k][j] << k >> es, j++) {
        if (!highOn[ch][j]) continue;
        float sum = 0;
        for (int i = 0; i < high[k][j]; i++) sum += all[base + (i << k >> es)] * all[base + (i << k >> es)];
        power[j] = sum / float(high[k][j]), lastHigh = j;
      }
      base = 0;
      for (int j = -1; j < highN[k]; j++) {
        const int m = j < 0 ? highStart[k] : high[k][j];
        if (j >= 0 && highOn[ch][j]) {
          const float loud = sqrtf(power[j] / power[lastHigh]) * powf(10, float(highValue[ch][j]) * 0.05f) / (most[ch] * noiseMult) * norm;
          for (int i = 0; i < m; i++) *c++ = next_noise() * all[base + (i << k >> es)] * loud;
        } else {
          for (int i = 0; i < m; i++) *c++ = (*r++ + next_noise()) * all[base + (i << k >> es)] * mult;
        }
        base += m << k >> es;
      }
      const int before = base + ((-(1 << k)) >> es);
      const float loud = mult * all[before < 0 ? 0 : before];
      while (c < coefs[ch] + len) *c++ = next_noise() * loud;
    }
    if (mid && coded[1]) {
      if (!coded[0]) memset(coefs[0], 0, size_t(len) * sizeof(float)), coded[0] = true;
      for (int i = 0; i < len; i++) {
        const float a = coefs[0][i], b = coefs[1][i];
        coefs[0][i] = a + b, coefs[1][i] = a - b;
      }
    }
    return true;
  }
  static int16_t sample(float f) {
    const float v = f * 32768;
    return int16_t(v >= 32767 ? 32767 : v <= -32768 ? -32768 : lrintf(v));
  }
  bool one_frame(std::vector<int16_t>& to) {
    pos = 0;
    for (int r = 0; !r;)
      if ((r = block()) < 0) return false;
    const size_t at = to.size();
    to.resize(at + size_t(frameLen * channels));
    for (int ch = 0; ch < channels; ch++) {
      for (int i = 0; i < frameLen; i++) to[at + size_t(i * channels + ch)] = sample(frame[ch][i]);
      memmove(frame[ch], frame[ch] + frameLen, frameLen * sizeof(float));
    }
    return true;
  }

 public:
  bool good = false;
  Decoder(int channels_, int rate_, int align_) : channels(channels_), rate(rate_), align(align_) {
    if (channels < 1 || channels > 2 || rate < 22050 || rate > 48000 || align < 64 || align > kMost) return;  // others the game does not have
    frameBits = rate <= 22050 ? 10 : 11, frameLen = 1 << frameBits;
    // The rate in the header is wrong (96000 for all). A block holds 8 frames, that gives the real one: 96000 stereo and 48000 mono with 44100 Hz, 20000 mono with 32000 or 22050 Hz.
    const int bitRate = int((int64_t(align) * rate / frameLen + 500) / 1000) * 1000;
    if (bitRate < 5000) return;
    sizes = rate >= 44100 ? 5 : 4;  // 2048 down to 128, or to 256 with 32000 Hz; 1024 down to 128
    const float bps = float(bitRate) / float(channels * rate), bps1 = channels == 2 ? bps * 1.6f : bps;
    offsetBits = 2;
    for (int v = int(double(bps) * frameLen / 8.0 + 0.5); v > 1; v >>= 1) offsetBits++;
    float top = float(rate) * 0.5f;
    if (rate >= 44100) {
      if (bps1 >= 0.61f) noise = false;
      else top *= 0.4f;
    } else {
      if (bps1 >= 1.16f) noise = false;
      else top *= bps1 >= 0.72f ? 0.7f : 0.6f;
    }
    static const int kFreqs[25] = {100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150, 3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500, 24500};
    for (int k = 0; k < sizes; k++) {
      const int n = frameLen >> k, a = frameBits - kMinBits - k;
      if (a < 3) {
        const uint8_t* t = rate >= 44100 ? exponent_band_44100[a] : rate >= 32000 ? exponent_band_32000[a] : exponent_band_22050[a];
        bandN[k] = *t++;
        for (int i = 0; i < bandN[k]; i++) band[k][i] = t[i];
      } else {
        for (int i = 0, before = 0; i < 25; i++) {
          int p = (n * 2 * kFreqs[i] + (rate << 1)) / (4 * rate) << 2;
          if (p > n) p = n;
          if (p > before) band[k][bandN[k]++] = p - before;
          if (p >= n) break;
          before = p;
        }
      }
      end[k] = (frameLen - frameLen * 9 / 100) >> k;
      highStart[k] = int(float(n * 2) * top / float(rate) + 0.5f);
      for (int i = 0, p = 0; i < bandN[k]; i++) {
        int from = p, to = p += band[k][i];
        if (from < highStart[k]) from = highStart[k];
        if (to > end[k]) to = end[k];
        if (to > from && highN[k] < kHigh) high[k][highN[k]++] = to - from;
      }
      const double pi = 3.14159265358979323846;
      window[k].resize(size_t(n));
      for (int i = 0; i < n; i++) window[k][size_t(i)] = float(sin((i + 0.5) * pi / (2.0 * n)));
      Turn& t = turn[k];
      for (int i = 0; i < n / 2; i++) t.c.push_back(float(cos(pi * (8 * i + 1) / (8.0 * n)))), t.s.push_back(float(sin(pi * (8 * i + 1) / (8.0 * n))));
      for (int i = 0; i < n / 4; i++) t.wc.push_back(float(cos(4 * pi * i / n))), t.ws.push_back(float(sin(4 * pi * i / n)));
    }
    unsigned seed = 1;
    for (float& v : noiseTable) seed = seed * 314159 + 1, v = float(int(seed)) * float(1.0 / 2147483648.0 * 1.7320508075688772 * 0.02);
    exponentCodes.clear(), gainCodes.clear();
    for (int i = 0; i < 121; i++) exponentCodes.add(ff_aac_scalefactor_code[i], ff_aac_scalefactor_bits[i], i);
    uint32_t code = 0;
    for (const auto& h : ff_wma_hgain_hufftab) gainCodes.add(code >> (32 - h[1]), h[1], h[0]), code += 1u << (32 - h[1]);
    const int table = rate < 32000 ? 2 : bps1 < 0.72f ? 0 : bps1 < 1.16f ? 1 : 2;
    for (int t = 0; t < 2; t++) {
      const CoefVLCTable& v = coef_vlcs[table * 2 + t];
      coefCodes[t].clear(), run[t].assign(size_t(v.n), 0), level[t].assign(size_t(v.n), 0);
      for (int i = 0; i < v.n; i++) coefCodes[t].add(v.huffcodes[i], v.huffbits[i], i);
      for (int i = 2, k = 0; i < v.n && k < v.max_level; k++)
        for (int j = 0; j < v.levels[k] && i < v.n; j++, i++) run[t][size_t(i)] = j, level[t][size_t(i)] = float(k + 1);
    }
    good = true;
  }
  bool packet(const uint8_t* p, std::vector<int16_t>& to) {  // "align" bytes
    in = {p, align * 8, 4};
    int frames = in.get(4) - (lastN <= 0);
    if (frames < 0 || (!frames && in.left() <= 8)) return false;
    if (!frames) {  // all of it belongs to a frame that is not complete yet
      if (lastN + align - 1 > kMost) return lastN = 0, false;
      memcpy(last + lastN, p + 1, size_t(align - 1));
      lastN += align - 1;
      return true;
    }
    const int offset = in.get(offsetBits + 3), start = offset + 8 + offsetBits + 3;
    if (offset > in.left() || start > align * 8 || lastN + (offset + 7) / 8 > kMost) return lastN = 0, false;
    if (lastN > 0) {
      for (int o = 0; o < offset; o += 8) {
        const int n = offset - o < 8 ? offset - o : 8;
        last[lastN + o / 8] = uint8_t(in.get(n) << (8 - n));
      }
      in = {last, lastN * 8 + offset, lastAt};
      if (!one_frame(to)) return lastN = 0, false;
      frames--;
    }
    in = {p, align * 8, start};
    reset = true;
    while (frames-- > 0)
      if (!one_frame(to)) return lastN = 0, false;
    if (in.at > align * 8) return lastN = 0, false;
    lastAt = in.at & 7, lastN = align - (in.at >> 3);
    memcpy(last, p + (in.at >> 3), size_t(lastN));
    return true;
  }
  int lead() const { return frameLen * 2 * channels; }  // the first two frames are only the lead-in of the encoder
  void finish(std::vector<int16_t>& to) {              // the last one is still waiting for its other half
    for (int i = 0; i < frameLen; i++)
      for (int ch = 0; ch < channels; ch++) to.push_back(sample(frame[ch][i]));
  }
};

// A whole xWMA file as a WAV file with 16 bit. It has its full length from the beginning; more() fills in the next part.
class File {
  std::vector<uint8_t> packets_;
  std::vector<int16_t> pcm_;
  std::unique_ptr<Decoder> decoder_;
  size_t next_ = 0, align_ = 0, gone_ = 0, lead_ = 0;  // samples written, samples of the lead-in still to leave out

 public:
  std::vector<uint8_t> wav;  // never moves again; empty: not one we can read
  explicit File(const uint8_t* file) {
    const auto u32 = [](const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; };
    const auto u16 = [](const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; };
    if (!file || memcmp(file, "RIFF", 4) || memcmp(file + 8, "XWMA", 4)) return;
    const uint32_t all = u32(file + 4) + 8;
    const uint8_t *format = nullptr, *data = nullptr;
    uint32_t size = 0, bytes = 0;
    if (all > 64u << 20) return;
    for (uint32_t p = 12; p + 8 <= all && !data;) {
      const uint32_t n = u32(file + p + 4);
      if (n > all - p - 8) return;
      const uint8_t* const c = file + p + 8;
      if (!memcmp(file + p, "fmt ", 4) && n >= 16) format = c;
      else if (!memcmp(file + p, "dpds", 4) && n >= 4) bytes = u32(c + (n & ~3u) - 4) & ~3u;  // how long it is when decoded
      else if (!memcmp(file + p, "data", 4)) data = c, size = n;
      p += 8 + ((n + 1) & ~1u);
    }
    if (!format || !data || u16(format) != 0x161 || !bytes || bytes > 64u << 20) return;
    const int channels = u16(format + 2), rate = int(u32(format + 4)), align = u16(format + 12);
    decoder_ = std::make_unique<Decoder>(channels, rate, align);
    if (!decoder_->good || size < uint32_t(align)) return;
    packets_.assign(data, data + size);
    align_ = size_t(align), lead_ = size_t(decoder_->lead());
    const uint32_t block = uint32_t(channels) * 2;
    const uint32_t head[11] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 1u | uint32_t(channels) << 16, uint32_t(rate), uint32_t(rate) * block, block | 16u << 16, 0x61746164, bytes};
    wav.resize(44 + bytes);
    memcpy(wav.data(), head, 44);
  }
  bool more() {  // false: that was all
    if (wav.empty() || !decoder_) return false;
    pcm_.clear();
    const bool end = next_ + align_ > packets_.size();
    if (end) decoder_->finish(pcm_);
    else decoder_->packet(packets_.data() + next_, pcm_), next_ += align_;
    const size_t skip = std::min(lead_, pcm_.size()), room = (wav.size() - 44) / 2 - gone_, n = std::min(pcm_.size() - skip, room);
    lead_ -= skip;
    if (n) memcpy(wav.data() + 44 + gone_ * 2, pcm_.data() + skip, n * 2);
    gone_ += n;
    if (!end) return true;
    decoder_.reset(), packets_ = {}, pcm_ = {};
    return false;
  }
};
}  // namespace wma
