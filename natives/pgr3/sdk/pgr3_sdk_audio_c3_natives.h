// Project Gotham Racing 3 (XDK 2.0.2099, title 4D5307D1): natives of the SDK's XAudio library code, slice C3 (19 functions).
//
//   1. The ten vector dispatchers of the unity-rate and 2x-rate sample sources, hand-written (this first part):
//        8242AAA8 8242AC88 8242AEB8 (float 1 / 2 / 6 channels)  8242B200 8242B438 8242B688 (int16 1 / 2 / 6)  8242BA08 (uint8 1)
//        8242BCF8 (float 2x rate 1)  8242BF80 (int16 2x 1)  8242C248 (uint8 2x 1)
//   2. Nine more: 82414DA0 82416CC0 824384E0 8240FEE8 82415200 82416098 82430B10 824320B0 82432408. Register-local copies of the
//      recompiled statements made by tools/lift.py (see notes.md): exact by construction, not faster than the originals.
//
// Every native here is EXACT for the inputs it accepts: the same output samples, state words, store-card marks and flush-mode state as
// the recompiled original; for any input outside what it reproduces it returns false before writing anything (the flush mode put
// back as it was found) and the recompiled function runs instead (the dispatchers' scalar path; the others decline nothing).
//
// Form: banjo_hand_natives.h's: template <class S> bool Native(PPCContext&, uint8_t*, S&) (the ones that make guest calls: template
// <class C, class S>, calls as C::sub_X(ctx, base, s) / C::__imp__X(ctx, base, s) then `if (s.Stopped()) return true;`; false =
// declined, nothing written; s.Note before the stores. Kill switches: -DPGR3_SDK_AUDIO_C3_OFF (all) or -DPGR3_SDK_AUDIO_C3_OFF_<ADDRESS>
// (one); all default to on. Include after the generated pch (the macros of the recompiled statements: REX_LOAD_*, REX_RO_*, REX_FMULS,
// REX_FMADDS_KNOWN, ... in scope), inside namespace banjo::hand's file scope as the tree's hot natives are.
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <rex/ppc/diet_ops.h>

#include <rex/ppc/context.h>
#include <simde/x86/sse2.h>
#include "cpu/banjo_hot_common.h"

// Kill switches: -DPGR3_SDK_AUDIO_C3_OFF turns every native of this header off, -DPGR3_SDK_AUDIO_C3_OFF_<ADDRESS> one of them (the native
// then returns false and the recompiled function runs); all default to on.
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242AAA8)
#define PGR3_C3_ON_8242AAA8 0
#else
#define PGR3_C3_ON_8242AAA8 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242AC88)
#define PGR3_C3_ON_8242AC88 0
#else
#define PGR3_C3_ON_8242AC88 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242AEB8)
#define PGR3_C3_ON_8242AEB8 0
#else
#define PGR3_C3_ON_8242AEB8 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242B200)
#define PGR3_C3_ON_8242B200 0
#else
#define PGR3_C3_ON_8242B200 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242B438)
#define PGR3_C3_ON_8242B438 0
#else
#define PGR3_C3_ON_8242B438 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242B688)
#define PGR3_C3_ON_8242B688 0
#else
#define PGR3_C3_ON_8242B688 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242BA08)
#define PGR3_C3_ON_8242BA08 0
#else
#define PGR3_C3_ON_8242BA08 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242BCF8)
#define PGR3_C3_ON_8242BCF8 0
#else
#define PGR3_C3_ON_8242BCF8 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242BF80)
#define PGR3_C3_ON_8242BF80 0
#else
#define PGR3_C3_ON_8242BF80 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8242C248)
#define PGR3_C3_ON_8242C248 0
#else
#define PGR3_C3_ON_8242C248 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_8240FEE8)
#define PGR3_C3_ON_8240FEE8 0
#else
#define PGR3_C3_ON_8240FEE8 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82414DA0)
#define PGR3_C3_ON_82414DA0 0
#else
#define PGR3_C3_ON_82414DA0 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82415200)
#define PGR3_C3_ON_82415200 0
#else
#define PGR3_C3_ON_82415200 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82416098)
#define PGR3_C3_ON_82416098 0
#else
#define PGR3_C3_ON_82416098 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82416CC0)
#define PGR3_C3_ON_82416CC0 0
#else
#define PGR3_C3_ON_82416CC0 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82430B10)
#define PGR3_C3_ON_82430B10 0
#else
#define PGR3_C3_ON_82430B10 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_824320B0)
#define PGR3_C3_ON_824320B0 0
#else
#define PGR3_C3_ON_824320B0 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_82432408)
#define PGR3_C3_ON_82432408 0
#else
#define PGR3_C3_ON_82432408 1
#endif
#if defined(PGR3_SDK_AUDIO_C3_OFF) || defined(PGR3_SDK_AUDIO_C3_OFF_824384E0)
#define PGR3_C3_ON_824384E0 0
#else
#define PGR3_C3_ON_824384E0 1
#endif

namespace banjo::hand {

namespace pgr3_sdk_audio_c3 {

using u8 = uint8_t;
using u32 = uint32_t;
using u64 = uint64_t;

[[gnu::always_inline]] inline u32 Ld32(const u8* p) { u32 v; std::memcpy(&v, p, 4); return __builtin_bswap32(v); }
[[gnu::always_inline]] inline void St32(u8* p, u32 v) { v = __builtin_bswap32(v); std::memcpy(p, &v, 4); }
[[gnu::always_inline]] inline u32 Ld16(const u8* p) { uint16_t v; std::memcpy(&v, p, 2); return __builtin_bswap16(v); }
[[gnu::always_inline]] inline void St16(u8* p, u32 v) { uint16_t w = __builtin_bswap16(uint16_t(v)); std::memcpy(p, &w, 2); }
[[gnu::always_inline]] inline float LdF(const u8* p) { return std::bit_cast<float>(Ld32(p)); }
// lfs then stfs: a signalling NaN comes out quiet.
[[gnu::always_inline]] inline u32 QuietBits(u32 w) {
  return ((w & 0x7F800000u) == 0x7F800000u && (w & 0x007FFFFFu)) ? (w | 0x00400000u) : w;
}
[[gnu::always_inline]] inline u32 GetW(u8* base, u32 a) { return Ld32(::banjo::hot::Raw(base, a)); }
[[gnu::always_inline]] inline u32 GetB(u8* base, u32 a) { return *::banjo::hot::Raw(base, a); }
[[gnu::always_inline]] inline double GetFd(u8* base, u32 a) { return double(LdF(::banjo::hot::Raw(base, a))); }

// [a, a + n) is one stretch of host memory (no wrap round 4 GB, not across the physical-view boundary). n >= 1.
[[gnu::always_inline]] inline bool Straight(u32 a, u64 n) {
  if (u64(a) + n > 0x100000000ull) return false;
  return ::banjo::hot::PhysOff(a) == ::banjo::hot::PhysOff(u32(a + n - 1u));
}
[[gnu::always_inline]] inline bool Overlap(u32 a, u64 an, u32 b, u64 bn) { return u64(a) < u64(b) + bn && u64(b) < u64(a) + an; }
[[gnu::always_inline]] inline void CardStores(u8* base, u32 a, u32 count, u32 size) {
  if (count) ::banjo::hot::Card(base, a, (count - 1) * size + 1);
}
[[gnu::always_inline]] inline bool DeclineFlush(PPCContext& ctx, u32 csr0) {
  if (ctx.fpscr.csr != csr0) [[unlikely]] {
    ctx.fpscr.csr = csr0;
    ctx.fpscr.setcsr(csr0);
  }
  return false;
}
// A compiler fence on a floating-point value: the value is computed before it and used after it. The flush-mode switch (an
// asm volatile / ldmxcsr) is not an ordering point for the compiler's arithmetic, which it may hoist or sink across it (seen:
// GCC 16 -O2 moved a scalar multiply below the switch to flush-on); the generated code is safe because its values pass through
// the context. Every value that crosses a switch goes through one of these.
#if defined(__aarch64__)
#define PGR3_C3_FENCE(x) __asm__ volatile("" : "+w"(x))
#else
#define PGR3_C3_FENCE(x) __asm__ volatile("" : "+x"(x))
#endif
[[gnu::always_inline]] inline bool IsNanBits(u32 v) { return (v << 1) > 0xFF000000u; }

// The voice's source block (r3): +0 the data, +4 its frames, +8 the frame position, +13 the channels (byte), +20 the output,
// +24 its samples per channel, +28 the output position, +36 / +40 the gain now / its target (floats), +52 the history word of
// the 2x kernels.
inline constexpr u32 kStateBytes = 56;

// ---------------------------------------------------------------------------------------------------------------------
// The vector dispatchers. Each is the head of one source kernel (the kernels 82425D30 ... 82429318 of the first audio
// slice): it takes n = min(frames - position, room) (room = samples - outpos; for the 2x kernels room / 2 truncating),
// and when the output and the input are 16-byte aligned and n is a multiple of the block (8, 16 or 32 frames; 4, 8 or 16
// for the 2x ones) runs a vector loop of its own; otherwise it calls the scalar kernel, which these natives leave to the
// recompiled dispatcher (they decline). Callers: none direct (the function-pointer tables at 0x820F2058 / 0x820F20A8).
//
//   gain: g = float at +36, target at +40, d = fdivs(target - g, float(samples - outpos)) (the full room, also for 2x);
//         the gain written back to +36 is fmadds(float(2 n), d, g) (the SDK's, not the gain after n samples);
//         the vector gain lanes are g + d k (k the sample's place in the block, the multiply first) and step by vector
//         adds of the block's d multiples (see GainMode), which differ from the scalar kernels' running gain.
//   data: sample = in * 2^-15 (int16) / ((in + 0x80) as int8) * 2^-7 (uint8) / the float; out = sample * lane gain;
//         channels deinterleaved, 1024 bytes apart; the 2x ones (mono) write two floats a frame: (x + previous) (float),
//         avg(x, previous) (int16 vavgsh, uint8 vavgsb: (a + b + 1) >> 1) first, x second, each times its lane gain, and
//         keep the last input sample in the history word (+52: a float, the halfword, the byte).
//   then position = min((in end - data) / (channels * sample bytes), frames), outpos = min((out end - output) / 4, samples).
// Declined: the scalar path, channels = 0 (the original traps), more than 256 frames (1x, several channels; 1024 mono, 512
// the 2x ones), ranges that are not one stretch of memory, the output over the input or the state block, the input over the
// state block, and any NaN in the results or in the gain written back (which of two NaNs an operation returns follows the
// host's operand order). Flush mode: on afterwards, as the first vector operation of the original leaves it.
enum class Fmt { F32, S16, U8 };
enum class GainMode { K4, K8x2, K16x2, F2x, G };

struct Gains {
  simde__m128 g[8];
};

// The multiples of d: 0..31 as the image's tables at 0x820F22B0.. hold them (vectors of four floats, in element order).
[[gnu::always_inline]] inline simde__m128 KVec(u32 k) {
  return simde_mm_setr_ps(float(4 * k), float(4 * k + 1), float(4 * k + 2), float(4 * k + 3));
}

template <Fmt F, u32 C, bool X2, u32 BS, GainMode M, u32 NG, u32 MulAddr, u32 MulBits, class S>
[[gnu::always_inline]] inline bool VecDispatch(PPCContext& ctx, u8* base, S& s) {
  constexpr u32 sh = F == Fmt::F32 ? 2u : (F == Fmt::S16 ? 1u : 0u);  // log2 of the sample bytes
  constexpr u32 outPerIter = X2 ? 2 * BS : BS;                         // floats a channel an iteration
  constexpr u32 maxN = X2 ? 512u : (C > 1 ? 256u : 1024u);
  const u32 st = ctx.r3.u32;
  if (!Straight(st, kStateBytes)) [[unlikely]] return false;
  const u32 pos = GetW(base, st + 8);
  const u32 ch = GetB(base, st + 13);
  const u32 outpos = GetW(base, st + 28);
  const u32 cap = GetW(base, st + 24);
  const u32 frames = GetW(base, st + 4);
  const u32 outbuf = GetW(base, st + 20);
  const u32 inbuf = GetW(base, st + 0);
  const int32_t avail = int32_t(frames - pos);
  const int32_t room = int32_t(cap - outpos);
  int32_t lim = room;
  if constexpr (X2) lim = (room + int32_t(u32(room) >> 31)) >> 1;  // srawi 1 + addze: truncating
  const int32_t n = avail < lim ? avail : lim;
  const u32 inptr = u32(u32(int32_t(ch) * int32_t(pos)) << sh) + inbuf;
  const u32 outptr = (outpos << 2) + outbuf;
  if ((u32(n) & (BS - 1u)) != 0 || ((inptr | outptr) & 15u) != 0) [[unlikely]] return false;  // the scalar kernel
  if (ch == 0 || (n > 0 && u32(n) > maxN)) [[unlikely]] return false;
  const u32 iters = n > 0 ? u32(n) / BS : 0u;
  const u64 in_bytes = u64(iters) * BS * C << sh;
  const u64 row_bytes = u64(iters) * outPerIter * 4u;
  const u64 out_bytes = row_bytes ? u64(C - 1) * 1024u + row_bytes : 0;
  if (in_bytes && !Straight(inptr, in_bytes)) [[unlikely]] return false;
  if (out_bytes && !Straight(outptr, out_bytes)) [[unlikely]] return false;
  if (out_bytes && (Overlap(outptr, out_bytes, st, kStateBytes) || (in_bytes && Overlap(outptr, out_bytes, inptr, in_bytes)))) [[unlikely]] return false;
  if (in_bytes && Overlap(inptr, in_bytes, st, kStateBytes)) [[unlikely]] return false;
  // 2x: the history sample is read from the word before the input when no frame is made (and from the state).
  const u32 csr0 = ctx.fpscr.csr;
  ctx.fpscr.disableFlushMode();
  const double g = GetFd(base, st + 36);
  const double target = GetFd(base, st + 40);
  const double f6 = REX_FSUBS(target, g);
  const double d = REX_FDIVS(f6, double(float(double(int64_t(room)))));
  const double f7 = double(float(double(int64_t(int32_t(u32(n) << 1)))));
  const double f5 = REX_FMADDS_KNOWN(f7, d, g);
  const u32 mulw = REX_RO_U32(MulAddr, MulBits);
  const double dm = REX_FMULS(d, double(std::bit_cast<float>(mulw)));
  float gf5 = float(f5);
  PGR3_C3_FENCE(gf5);
  if (IsNanBits(std::bit_cast<u32>(gf5))) [[unlikely]] return DeclineFlush(ctx, csr0);
  u32 hist_word = 0;  // the 2x history: the word at +52
  if constexpr (X2) hist_word = GetW(base, st + 52);
  // ---- the vector part: flush mode on
  float gfq = std::bit_cast<float>(QuietBits(std::bit_cast<u32>(float(g)))), df = float(d), dmf = float(dm);
  PGR3_C3_FENCE(gfq);
  PGR3_C3_FENCE(df);
  PGR3_C3_FENCE(dmf);
  ctx.fpscr.enableFlushModeUnconditional();
  simde__m128 vg = simde_mm_set1_ps(gfq), vd = simde_mm_set1_ps(df), vm = simde_mm_set1_ps(dmf);
  PGR3_C3_FENCE(vg);
  PGR3_C3_FENCE(vd);
  PGR3_C3_FENCE(vm);
  Gains G;       // the gain groups of the iteration
  Gains base_g;  // the running vectors
  simde__m128 s2 = vm, s2b = vm, F2c = vm, F2s = vm;
  if constexpr (M == GainMode::K4) {
    base_g.g[0] = simde_mm_add_ps(vg, simde_mm_mul_ps(vd, KVec(0)));
    s2b = simde_mm_add_ps(vm, vm);
  } else if constexpr (M == GainMode::K8x2) {
    base_g.g[0] = simde_mm_add_ps(vg, simde_mm_mul_ps(vd, KVec(0)));
    base_g.g[1] = simde_mm_add_ps(vg, simde_mm_mul_ps(vd, KVec(1)));
    s2b = simde_mm_add_ps(vm, vm);
  } else if constexpr (M == GainMode::K16x2) {
    for (u32 k = 0; k < 4; ++k) base_g.g[k] = simde_mm_add_ps(vg, simde_mm_mul_ps(vd, KVec(k)));
    s2b = simde_mm_add_ps(vm, vm);
  } else if constexpr (M == GainMode::F2x) {
    F2c = simde_mm_setr_ps(0.5f, 1.0f, 0.5f, 1.0f);  // the image's 0x82001090 (0.5) and 0x8200084C (1.0)
    const simde__m128 dc = simde_mm_mul_ps(vd, F2c), gc = simde_mm_mul_ps(vg, F2c);
    F2s = simde_mm_mul_ps(vm, F2c);
    base_g.g[0] = simde_mm_add_ps(gc, simde_mm_mul_ps(dc, KVec(0)));
    base_g.g[1] = simde_mm_add_ps(gc, simde_mm_mul_ps(dc, KVec(1)));
  } else {
    for (u32 k = 0; k < NG; ++k) base_g.g[k] = simde_mm_add_ps(vg, simde_mm_mul_ps(vd, KVec(k)));
  }
  (void)s2;
  // The outputs (a local array: nothing is written before the NaN test).
  float w[C * outPerIter * (maxN / BS > 0 ? (maxN / BS) : 1) + 16];
  const u8* ip = in_bytes ? ::banjo::hot::Raw(base, inptr) : nullptr;
  u32 nan = 0;
  // 2x: the previous sample (float / int) of the first frame
  float prevf = 0.0f;
  int32_t previ = 0;
  if constexpr (X2) {
    if constexpr (F == Fmt::F32) prevf = std::bit_cast<float>(QuietBits(hist_word));
    else if constexpr (F == Fmt::S16) previ = int16_t(hist_word >> 16);
    else previ = int8_t(u8(hist_word >> 24) ^ 0x80u);
  }
  for (u32 it = 0; it < iters; ++it) {
    // the gains of this iteration
    if constexpr (M == GainMode::K4) {
      G.g[0] = base_g.g[0];
      G.g[1] = simde_mm_add_ps(base_g.g[0], vm);
      base_g.g[0] = simde_mm_add_ps(base_g.g[0], s2b);
    } else if constexpr (M == GainMode::K8x2) {
      G.g[0] = base_g.g[0];
      G.g[1] = base_g.g[1];
      G.g[2] = simde_mm_add_ps(base_g.g[0], vm);
      G.g[3] = simde_mm_add_ps(base_g.g[1], vm);
      base_g.g[0] = simde_mm_add_ps(base_g.g[0], s2b);
      base_g.g[1] = simde_mm_add_ps(base_g.g[1], s2b);
    } else if constexpr (M == GainMode::K16x2) {
      for (u32 k = 0; k < 4; ++k) {
        G.g[k] = base_g.g[k];
        G.g[4 + k] = simde_mm_add_ps(base_g.g[k], vm);
        base_g.g[k] = simde_mm_add_ps(base_g.g[k], s2b);
      }
    } else if constexpr (M == GainMode::F2x) {
      G.g[0] = base_g.g[0];
      G.g[1] = base_g.g[1];
      base_g.g[0] = simde_mm_add_ps(base_g.g[0], F2s);
      base_g.g[1] = simde_mm_add_ps(base_g.g[1], F2s);
    } else {
      for (u32 k = 0; k < NG; ++k) {
        G.g[k] = base_g.g[k];
        base_g.g[k] = simde_mm_add_ps(base_g.g[k], vm);
      }
    }
    float* wo = w + it * outPerIter;  // channel c's row is at w + c * (iters * outPerIter)
    const u32 rowstride = iters * outPerIter;
    if constexpr (!X2) {
      for (u32 c = 0; c < C; ++c) {
        alignas(16) float x[BS];
        for (u32 e = 0; e < BS; ++e) {
          const u8* p = ip + (u64(e) * C + c) * (1u << sh);
          if constexpr (F == Fmt::F32) x[e] = LdF(p);
          else if constexpr (F == Fmt::S16) x[e] = float(int32_t(int16_t(Ld16(p)))) * 0x1p-15f;
          else x[e] = float(int32_t(int8_t(*p ^ 0x80u))) * 0x1p-7f;
        }
        for (u32 k = 0; k < BS / 4; ++k) {
          alignas(16) float y[4];
          simde_mm_store_ps(y, simde_mm_mul_ps(simde_mm_load_ps(x + 4 * k), G.g[k]));
          std::memcpy(wo + c * rowstride + 4 * k, y, 16);
        }
      }
      ip += (u64(BS) * C) << sh;
    } else {
      alignas(16) float x[BS], a[BS];
      for (u32 e = 0; e < BS; ++e) {
        const u8* p = ip + (u64(e) << sh);
        if constexpr (F == Fmt::F32) {
          x[e] = LdF(p);
          a[e] = 0;
        } else if constexpr (F == Fmt::S16) {
          const int32_t cur = int16_t(Ld16(p));
          const int32_t av = (cur + previ + 1) >> 1;
          previ = cur;
          x[e] = float(cur) * 0x1p-15f;
          a[e] = float(av) * 0x1p-15f;
        } else {
          const int32_t cur = int8_t(*p ^ 0x80u);
          const int32_t av = (cur + previ + 1) >> 1;
          previ = cur;
          x[e] = float(cur) * 0x1p-7f;
          a[e] = float(av) * 0x1p-7f;
        }
      }
      if constexpr (F == Fmt::F32) {
        // vaddfp(x shifted by one with the previous sample in front, x)
        alignas(16) float sx[BS];
        for (u32 e = 0; e < BS; ++e) sx[e] = e == 0 ? prevf : x[e - 1];
        for (u32 e = 0; e < BS; e += 4) simde_mm_store_ps(a + e, simde_mm_add_ps(simde_mm_load_ps(sx + e), simde_mm_load_ps(x + e)));
        prevf = x[BS - 1];
      }
      for (u32 k = 0; k < outPerIter / 4; ++k) {
        alignas(16) float t[4];
        const u32 e0 = 2 * k;
        t[0] = a[e0];
        t[1] = x[e0];
        t[2] = a[e0 + 1];
        t[3] = x[e0 + 1];
        alignas(16) float y[4];
        simde_mm_store_ps(y, simde_mm_mul_ps(simde_mm_load_ps(t), G.g[k]));
        std::memcpy(wo + 4 * k, y, 16);
      }
      ip += u64(BS) << sh;
    }
  }
  {
    const u32 total = C * iters * outPerIter;
    for (u32 i = 0; i < total; ++i) nan |= u32(IsNanBits(std::bit_cast<u32>(w[i])));
  }
  if (nan) [[unlikely]] return DeclineFlush(ctx, csr0);
  // ---- the stores
  const u32 rowstride = iters * outPerIter;
  for (u32 c = 0; row_bytes && c < C; ++c)
    if (!s.Note(outptr + c * 1024u, u32(row_bytes))) [[unlikely]] return true;
  if (!s.Note(st + 8, 4) || !s.Note(st + 28, 4) || !s.Note(st + 36, 4)) [[unlikely]] return true;
  u32 hist_new = 0;
  if constexpr (X2) {
    // lfs / lhz / lbz of the last input sample (the word, halfword, byte before the input pointer after the loop)
    const u32 in_end0 = inptr + u32(in_bytes);
    if constexpr (F == Fmt::F32) hist_new = QuietBits(GetW(base, in_end0 - 4u));
    else if constexpr (F == Fmt::S16) hist_new = Ld16(::banjo::hot::Raw(base, in_end0 - 2u));
    else hist_new = GetB(base, in_end0 - 1u);
    if (!s.Note(st + 52, F == Fmt::F32 ? 4u : (F == Fmt::S16 ? 2u : 1u))) [[unlikely]] return true;
  }
  u8* op = ::banjo::hot::Raw(base, outptr);
  for (u32 c = 0; row_bytes && c < C; ++c) {
    for (u32 i = 0; i < rowstride; ++i) St32(op + c * 1024u + 4u * i, std::bit_cast<u32>(w[c * rowstride + i]));
    CardStores(base, outptr + c * 1024u, rowstride / 4u, 16);
  }
  St32(::banjo::hot::Raw(base, st + 36), std::bit_cast<u32>(gf5));
  ::banjo::hot::Card(base, st + 36, 4);
  if constexpr (X2) {
    if constexpr (F == Fmt::F32) {
      St32(::banjo::hot::Raw(base, st + 52), hist_new);
      ::banjo::hot::Card(base, st + 52, 4);
    } else if constexpr (F == Fmt::S16) {
      St16(::banjo::hot::Raw(base, st + 52), hist_new);
      ::banjo::hot::Card(base, st + 52, 2);
    } else {
      *::banjo::hot::Raw(base, st + 52) = u8(hist_new);
      ::banjo::hot::Card(base, st + 52, 1);
    }
  }
  const u32 in_end = inptr + u32(in_bytes);
  const u32 out_end = outptr + u32(row_bytes);
  const u32 q = (in_end - inbuf) / (ch << sh);
  const u32 newpos = q < frames ? q : frames;
  const u32 o = (out_end - outbuf) >> 2;
  const u32 newout = o < cap ? o : cap;
  St32(::banjo::hot::Raw(base, st + 8), newpos);
  ::banjo::hot::Card(base, st + 8, 4);
  St32(::banjo::hot::Raw(base, st + 28), newout);
  ::banjo::hot::Card(base, st + 28, 4);
  return true;
}

}  // namespace pgr3_sdk_audio_c3

#define PGR3_SDK_AUDIO_C3_VEC(ADDR, F, C, X2, BS, M, NG, MA, MB)                                                         \
  namespace n_##ADDR {                                                                                                    \
  template <class S>                                                                                                      \
  [[gnu::always_inline]] inline bool Native(PPCContext& __restrict ctx, uint8_t* base, S& s) {                            \
    if (!PGR3_C3_ON_##ADDR) [[unlikely]] return false;                                                                    \
    return ::banjo::hand::pgr3_sdk_audio_c3::VecDispatch<::banjo::hand::pgr3_sdk_audio_c3::Fmt::F, C, X2, BS,             \
        ::banjo::hand::pgr3_sdk_audio_c3::GainMode::M, NG, MA, MB>(ctx, base, s);                                         \
  }                                                                                                                       \
  }
// address, format, channels, 2x rate, frames a block, gain mode, gain groups, the multiplier constant (address, bits)
PGR3_SDK_AUDIO_C3_VEC(8242AAA8, F32, 1, false, 8, K4, 2, 0x82001190u, 0x40800000u)
PGR3_SDK_AUDIO_C3_VEC(8242AC88, F32, 2, false, 8, K4, 2, 0x82001190u, 0x40800000u)
PGR3_SDK_AUDIO_C3_VEC(8242AEB8, F32, 6, false, 8, K4, 2, 0x82001190u, 0x40800000u)
PGR3_SDK_AUDIO_C3_VEC(8242B200, S16, 1, false, 16, K8x2, 4, 0x82000EA8u, 0x41000000u)
PGR3_SDK_AUDIO_C3_VEC(8242B438, S16, 2, false, 8, K4, 2, 0x82001190u, 0x40800000u)
PGR3_SDK_AUDIO_C3_VEC(8242B688, S16, 6, false, 8, K4, 2, 0x82001190u, 0x40800000u)
PGR3_SDK_AUDIO_C3_VEC(8242BA08, U8, 1, false, 32, K16x2, 8, 0x82000BF8u, 0x41800000u)
PGR3_SDK_AUDIO_C3_VEC(8242BCF8, F32, 1, true, 4, F2x, 2, 0x82000EA8u, 0x41000000u)
PGR3_SDK_AUDIO_C3_VEC(8242BF80, S16, 1, true, 8, G, 4, 0x82000BF8u, 0x41800000u)
PGR3_SDK_AUDIO_C3_VEC(8242C248, U8, 1, true, 16, G, 8, 0x820048FCu, 0x42000000u)

// n_82414DA0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82416CC0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_824384E0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_8240FEE8: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82415200: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82416098: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82430B10: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_824320B0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82432408: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

}  // namespace banjo::hand
