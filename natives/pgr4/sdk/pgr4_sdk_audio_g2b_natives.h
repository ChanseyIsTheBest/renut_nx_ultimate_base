// Project Gotham Racing 4 (XDK 2.0.6132, title 4D5307F9): hand-written natives of the XAudio library's glue code (slice G2 remainder (G2b), 0x82916000
// to 0x8291E000: accessors and setters, adjustor thunks, the effect parameter code, the voice / context lock wrappers, the worker
// thread's helpers and the voice category volume entry). Sample loops are not here.
//
// EXACT natives: the same guest bytes written (stores recorded first with s.Note, store cards marked), the same result
// registers (hand_lines.txt: exact=), the same calls: guest callees through C::sub_X / C::__imp__sub_X / C::__imp__<kernel
// import>, in the original's order and with its arguments (r1 is moved to the original's frame while a callee runs, the
// words the callee reads from that frame are written), indirect calls (bctr / bctrl) at the original's point with the
// target read at that moment. A native for a function that makes calls is `template <class C, class S> Native(ctx, base, s)`,
// the others `template <class S>`. A native returns false (declines, nothing written, nothing called) only where it says so;
// returning true with s.Stopped() means the guard's logged run was ended at a call (the tree's convention).
//
// Not reproduced (dead after the return): the scratch registers the original leaves behind (hand_lines.txt lists the registers
// a caller can read), the original's own frame below the caller's r1 (saved registers, the link register word, scratch).
//
// Kill switches, all default on: -DPGR4_SDK_AUDIO_G2B_OFF=1 (every native here) or -DPGR4_SDK_AUDIO_G2B_OFF_<ADDRESS>=1.
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <rex/ppc/diet_ops.h>

#include <rex/ppc/context.h>
#include <simde/x86/sse2.h>
#include "cpu/banjo_hot_common.h"

#ifndef PGR4_SDK_AUDIO_G2B_OFF
#define PGR4_SDK_AUDIO_G2B_OFF 0
#endif

#ifdef PGR4_CALL_VIRTUAL
#define G2B_CALL_VIRTUAL(fn) PGR4_CALL_VIRTUAL(fn)
#else
#define G2B_CALL_VIRTUAL(fn) REX_CALL_INDIRECT_FUNC(fn)
#endif

namespace banjo::hand {

namespace pgr4_sdk_audio_g2b {

using u8 = uint8_t;
using u32 = uint32_t;
using u64 = uint64_t;
using s32 = int32_t;
using i64 = int64_t;

[[gnu::always_inline]] inline u32 LdW(u8* base, u32 a) { u32 v; std::memcpy(&v, ::banjo::hot::Raw(base, a), 4); return __builtin_bswap32(v); }
[[gnu::always_inline]] inline u32 LdH(u8* base, u32 a) { uint16_t v; std::memcpy(&v, ::banjo::hot::Raw(base, a), 2); return __builtin_bswap16(v); }
[[gnu::always_inline]] inline u32 LdB(u8* base, u32 a) { return *::banjo::hot::Raw(base, a); }
// A guest store: recorded first (false = the guard's run is over: the native returns true at once), then made, then the
// page's store card marked (the generated code's REX_STORE_*_C). The S forms are the stack's: no card (REX_STORE_D_U32).
template <class S> [[gnu::always_inline]] inline bool StW(S& s, u8* base, u32 a, u32 v) {
  if (!s.Note(a, 4)) [[unlikely]] return false;
  v = __builtin_bswap32(v); std::memcpy(::banjo::hot::Raw(base, a), &v, 4); ::banjo::hot::Card(base, a, 1); return true;
}
template <class S> [[gnu::always_inline]] inline bool StH(S& s, u8* base, u32 a, u32 v) {
  if (!s.Note(a, 2)) [[unlikely]] return false;
  const uint16_t h = __builtin_bswap16(uint16_t(v)); std::memcpy(::banjo::hot::Raw(base, a), &h, 2); ::banjo::hot::Card(base, a, 1); return true;
}
template <class S> [[gnu::always_inline]] inline bool StB(S& s, u8* base, u32 a, u32 v) {
  if (!s.Note(a, 1)) [[unlikely]] return false;
  *::banjo::hot::Raw(base, a) = u8(v); ::banjo::hot::Card(base, a, 1); return true;
}
template <class S> [[gnu::always_inline]] inline bool StD(S& s, u8* base, u32 a, u64 v) {
  if (!s.Note(a, 8)) [[unlikely]] return false;
  v = __builtin_bswap64(v); std::memcpy(::banjo::hot::Raw(base, a), &v, 8); ::banjo::hot::Card(base, a, 1); return true;
}
template <class S> [[gnu::always_inline]] inline bool StWs(S& s, u8* base, u32 a, u32 v) {
  if (!s.Note(a, 4)) [[unlikely]] return false;
  v = __builtin_bswap32(v); std::memcpy(::banjo::hot::Raw(base, a), &v, 4); return true;
}
template <class S> [[gnu::always_inline]] inline bool StBs(S& s, u8* base, u32 a, u32 v) {
  if (!s.Note(a, 1)) [[unlikely]] return false;
  *::banjo::hot::Raw(base, a) = u8(v); return true;
}
template <class S> [[gnu::always_inline]] inline bool StDs(S& s, u8* base, u32 a, u64 v) {
  if (!s.Note(a, 8)) [[unlikely]] return false;
  v = __builtin_bswap64(v); std::memcpy(::banjo::hot::Raw(base, a), &v, 8); return true;
}
[[gnu::always_inline]] inline u64 LdD(u8* base, u32 a) { u64 v; std::memcpy(&v, ::banjo::hot::Raw(base, a), 8); return __builtin_bswap64(v); }
// stfs of a loaded single's bits (lfs then stfs: a signalling NaN is quieted), and the float load as the generated code makes it
[[gnu::always_inline]] inline u32 QuietBits(u32 w) { return rex::ppc::QuietSingleBits(w); }

// a `lis` constant in a register: sign-extended to 64 bits as the generated code has it
[[gnu::always_inline]] constexpr u64 SX(u32 v) { return u64(int64_t(int32_t(v))); }

#define G2B_ST(call) do { if (!(call)) [[unlikely]] return true; } while (0)

// rlwinm-style helpers (IBM bit numbering: bit 0 is the most significant of 32)
[[gnu::always_inline]] constexpr u32 Rotl(u32 x, unsigned n) { n &= 31u; return n ? (x << n) | (x >> (32u - n)) : x; }
[[gnu::always_inline]] constexpr u32 MaskBits(unsigned mb, unsigned me) {  // mb <= me (no wrap)
  const u32 hi = 0xFFFFFFFFu >> mb;
  const u32 lo = 0xFFFFFFFFu << (31u - me);
  return hi & lo;
}
[[gnu::always_inline]] constexpr u32 Rlwinm(u32 x, unsigned sh, unsigned mb, unsigned me) { return Rotl(x, sh) & MaskBits(mb, me); }

// the 96-byte entry of the voice / context array: obj + 8 holds the array, the index is the low 32 bits of r4 (idx * 96 as
// the original's three shifts and adds make it)
[[gnu::always_inline]] inline u32 EntAddr(u8* base, u32 obj, u32 idx) { return idx * 96u + LdW(base, obj + 8u); }

#define G2B_ENTER(N) \
  const u32 sp0 = ctx.r1.u32, sp1 = sp0 - (N); \
  { bool ok_ = true; REX_CHAIN_STORE(ok_ = StWs(s, base, sp1, sp0)); if (!ok_) [[unlikely]] return true; } \
  ctx.r1.u32 = sp1
#define G2B_LEAVE() ctx.r1.u32 = sp0
#define G2B_CALL(x) do { x; if (s.Stopped()) [[unlikely]] return true; } while (0)
#define G2B_VCALL(t) do { if (s.Open()) [[unlikely]] return true; G2B_CALL_VIRTUAL(t); } while (0)

constexpr u64 kEFail = 0xFFFFFFFF80004005ull;      // lis r3,-32768; ori r3,r3,16389
constexpr u64 kENotImpl = 0xFFFFFFFF80004001ull;   // ... 16385
constexpr u64 kEAbort = 0xFFFFFFFF80004004ull;     // ... 16388
constexpr u64 kEInvalidArg = 0xFFFFFFFF80070057ull;  // lis r3,-32761; ori r3,r3,87 (sign-extended)
constexpr u64 kEOutOfMemory = 0xFFFFFFFF8007000Eull; // ... 14
constexpr u64 kEAccessDenied = 0xFFFFFFFF80070005ull; // lis r3,-32761; ori r3,r3,5

#define G2B_MEMSET_CONST(n, call) do { if (s.Open()) [[unlikely]] return true; REX_MEMSET_CONST(n, call); if (s.Stopped()) [[unlikely]] return true; } while (0)
// A constant-size memcpy / memset call as the generated code makes it: REX_MEMCPY_CONST copies inline when it can (and writes the stack slot r1-8
// the original's memcpy saves r3 in), else makes the call. A guarded (Logged) run ends before it (the inline copy is not recorded).
#define G2B_MEMCPY_CONST(n, call) do { if (s.Open()) [[unlikely]] return true; REX_MEMCPY_CONST(n, call); if (s.Stopped()) [[unlikely]] return true; } while (0)
// ---------------------------------------------------------------------------------------------------------------------
// Functions with float / vector math ported statement by statement from the recompiled code (the generated statements with the frame,
// link register and card-run bookkeeping dropped, stores through the guard, calls through C::).
// ---------------------------------------------------------------------------------------------------------------------
#define G2B_STORE_D_F32ANYC(r, d, v) do { const u32 a_ = u32(r) + u32(d); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_D_F32ANY(a_, 0, v); ::banjo::hot::Card(base, a_, 1); } while (0)
#define G2B_STORE_D_F32ANYN(r, d, v) do { const u32 a_ = u32(r) + u32(d); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_D_F32ANY(a_, 0, v); } while (0)
#define G2B_STORE_D_F32BEC(r, d, v) do { const u32 a_ = u32(r) + u32(d); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_D_F32BE(a_, 0, v); ::banjo::hot::Card(base, a_, 1); } while (0)
#define G2B_STORE_F32ANYC(x, v) do { const u32 a_ = u32(x); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_F32ANY(a_, v); ::banjo::hot::Card(base, a_, 1); } while (0)
#define G2B_STORE_F32ANYN(x, v) do { const u32 a_ = u32(x); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_F32ANY(a_, v); } while (0)
#define G2B_STORE_F32BEC(x, v) do { const u32 a_ = u32(x); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_F32BE(a_, v); ::banjo::hot::Card(base, a_, 1); } while (0)
#define G2B_STORE_F32BEN(x, v) do { const u32 a_ = u32(x); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_F32BE(a_, v); } while (0)
#define G2B_STORE_D_F32BEN(r, d, v) do { const u32 a_ = u32(r) + u32(d); if (!s.Note(a_, 4)) [[unlikely]] return true; REX_STORE_D_F32BE(a_, 0, v); } while (0)

// sub_82916E20: effect (reverb) parameter setup of the object at r3 (about 150 KB): stores default parameter words / floats (constants read from the image), sub_828D92F0 (a pow) five times, sub_82915B90 twice and the seven delay-line preload calls 82915CF8 / 82915D60 / 82915DC8 / 82915E30 / 82915E98 / 82915F00 / 82915F68 (several of them repeated); straight-line, returns r3 = this. Called by 82917E20 and one other caller. Ported from the recompiled statements.
namespace n_82916E20 {

#if PGR4_SDK_AUDIO_G2B_OFF || defined(PGR4_SDK_AUDIO_G2B_OFF_82916E20)
inline constexpr bool kOff = true;
#else
inline constexpr bool kOff = false;
#endif
template <class C, class S> inline bool Native(PPCContext& __restrict ctx, u8* base, S& s) {
  if (kOff) return false;
  PPCRegister& r1l = ctx.r1;
  PPCRegister r11{};
  PPCRegister r12{};
  PPCRegister r20{};
  PPCRegister r21{};
  PPCRegister r22{};
  PPCRegister r23{};
  PPCRegister r24{};
  PPCRegister r25{};
  PPCRegister r26{};
  PPCRegister r27{};
  PPCRegister r28{};
  PPCRegister r29{};
  PPCRegister r30{};
  PPCRegister r31{};
  PPCRegister f0{};
  PPCRegister f17{};
  PPCRegister f18{};
  PPCRegister f19{};
  PPCRegister f20{};
  PPCRegister f21{};
  PPCRegister f22{};
  PPCRegister f23{};
  PPCRegister f24{};
  PPCRegister f25{};
  PPCRegister f26{};
  PPCRegister f27{};
  PPCRegister f28{};
  PPCRegister f29{};
  PPCRegister f30{};
  PPCRegister f31{};
  PPCRegister temp{};
  PPCRegister fb0{};
  PPCRegister fb8{};
  PPCRegister fb9{};
  PPCRegister fb10{};
  PPCRegister fb11{};
  PPCRegister fb12{};
  PPCRegister fb13{};
  PPCRegister fb17{};
  PPCRegister fb18{};
  PPCRegister fb19{};
  PPCRegister fb20{};
  PPCRegister fb21{};
  PPCRegister fb22{};
  PPCRegister fb23{};
  PPCRegister fb24{};
  PPCRegister fb25{};
  PPCRegister fb26{};
  PPCRegister fb27{};
  PPCRegister fb30{};
  PPCRegister fb31{};
  uint32_t ea{};
  // mflr r12
  r12.u64 = ctx.lr;
  // bl 0x828d7d18
  // addi r12,r1,-104
  r12.s64 = r1l.s64 + -104;
  // bl 0x828d867c
  // stwu r1,-304(r1)
  ea = -304 + r1l.u32;
  REX_CHAIN_STORE(if (!StWs(s, base, ea, r1l.u32)) return true;);
  r1l.u64 = ea;
  // lis r11,-32220
  r11.s64 = -2111569920;
  // mr r31,r3
  r31.u64 = ctx.r3.u64;
  // lis r25,-32220
  r25.s64 = -2111569920;
  // lis r30,-32220
  r30.s64 = -2111569920;
  // li r10,5
  ctx.r10.s64 = 5;
  // lfs f12,22060(r11)
  fb12.u32 = REX_RO_CFG_U32(0x8224562C, 0x459C4000u, REX_LOAD_D_U32(r11.u32, 22060));
  ctx.f12.f64 = rex::ppc::SingleToDoublePure(fb12.u32);
  // lis r11,-32220
  r11.s64 = -2111569920;
  // li r7,6
  ctx.r7.s64 = 6;
  // addi r9,r11,22036
  ctx.r9.s64 = r11.s64 + 22036;
  // lfs f9,22068(r25)
  fb9.u32 = REX_RO_CFG_U32(0x82245634, 0x3F800000u, REX_LOAD_D_U32(r25.u32, 22068));
  ctx.f9.f64 = rex::ppc::SingleToDoublePure(fb9.u32);
  // lis r11,-32220
  r11.s64 = -2111569920;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r8,4
  ctx.r8.s64 = 4;
  // fmr f10,f9
  ctx.f10.f64 = ctx.f9.f64;
  // lis r24,-32220
  r24.s64 = -2111569920;
  // stw r9,0(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 0, ctx.r9.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lis r9,-32256
  ctx.r9.s64 = -2113929216;
  // lfs f13,22072(r11)
  fb13.u32 = REX_RO_CFG_U32(0x82245638, 0x42C80000u, REX_LOAD_D_U32(r11.u32, 22072));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // li r11,8
  r11.s64 = 8;
  // stfs f12,56(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb12.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 56, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,4(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 4, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfs f11,22076(r24)
  fb11.u32 = REX_RO_CFG_U32(0x8224563C, 0x473B8000u, REX_LOAD_D_U32(r24.u32, 22076));
  ctx.f11.f64 = rex::ppc::SingleToDoublePure(fb11.u32);
  // stw r10,8(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 8, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,60(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 60, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r7,12(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 12, ctx.r7.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfd f29,4776(r9)
  f29.u64 = REX_RO_U64(0x820012A8, 0x0000000000000000ull);
  // lis r9,-32226
  ctx.r9.s64 = -2111963136;
  // stfs f0,64(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 64, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r7,16(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 16, ctx.r7.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,68(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 68, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r11,28(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 28, r11.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,72(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 72, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r11,32(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 32, r11.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f9,76(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb9.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 76, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r11,36(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 36, r11.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfd f28,16928(r9)
  f28.u64 = REX_RO_U64(0x821E4220, 0x4024000000000000ull);
  // stw r8,40(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 40, ctx.r8.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,80(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 80, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r11,44(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 44, r11.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,84(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 84, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r8,48(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 48, ctx.r8.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,52(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 52, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f2,f29
  ctx.f2.f64 = f29.f64;
  // stfs f11,88(r31)
  temp.u32 = rex::ppc::QuietSingleBits(fb11.u32);
  BANJO_HOT_STORE_D_U32_C(r31.u32, 88, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f1,f28
  ctx.f1.f64 = f28.f64;
  // stfs f10,92(r31)
  ctx.fpscr.disableFlushMode();
  G2B_STORE_D_F32BEC(r31.u32, 92, ctx.f10.f64);
  // bl 0x828d92f0
  G2B_CALL(C::sub_828D92F0(ctx, base, s));
  // addi r11,r31,104
  r11.s64 = r31.s64 + 104;
  // frsp f12,f1
  ctx.fpscr.disableFlushMode();
  ctx.f12.f64 = double(float(ctx.f1.f64));
  // li r29,0
  r29.s64 = 0;
  // stfs f12,96(r31)
  G2B_STORE_D_F32BEC(r31.u32, 96, ctx.f12.f64);
  // li r28,40
  r28.s64 = 40;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // lfs f13,22076(r24)
  fb13.u32 = REX_RO_CFG_U32(0x8224563C, 0x473B8000u, REX_LOAD_D_U32(r24.u32, 22076));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // stw r29,100(r31)
  BANJO_HOT_STORE_D_U32_C(r31.u32, 100, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,0(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,8(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,16(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915cf8
  G2B_CALL(C::__imp__sub_82915CF8(ctx, base, s));
  // addis r11,r31,1
  r11.s64 = r31.s64 + 65536;
  // lfs f13,22064(r30)
  fb13.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // lfs f0,22076(r24)
  fb0.u32 = REX_RO_CFG_U32(0x8224563C, 0x473B8000u, REX_LOAD_D_U32(r24.u32, 22076));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r11,r11,136
  r11.s64 = r11.s64 + 136;
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f0,0(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f0,f13
  f0.f64 = ctx.f13.f64;
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,8(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 20, f0.f64);
  // stw r28,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,16(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, f0.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915cf8
  G2B_CALL(C::__imp__sub_82915CF8(ctx, base, s));
  // lfs f13,88(r31)
  fb13.u32 = REX_LOAD_D_U32(r31.u32, 88);
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addis r3,r31,2
  ctx.r3.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lis r26,-32218
  r26.s64 = -2111438848;
  // addi r3,r3,168
  ctx.r3.s64 = ctx.r3.s64 + 168;
  // lfs f12,-30184(r26)
  REX_FLUSH_KNOWN_OFF();
  temp.u32 = REX_RO_U32(0x82258A18, 0x3F000000);
  ctx.f12.f64 = double(temp.f32);
  // fmuls f12,f13,f12
  ctx.f12.f64 = REX_FMULS(ctx.f13.f64, ctx.f12.f64);
  // stfs f13,0(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,4(r3)
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, ctx.f12.f64);
  // stfs f0,8(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,28(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915b90
  G2B_CALL(C::sub_82915B90(ctx, base, s));
  // addis r3,r31,2
  ctx.r3.s64 = r31.s64 + 131072;
  // lfs f13,88(r31)
  fb13.u32 = REX_LOAD_D_U32(r31.u32, 88);
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // lfs f12,-30184(r26)
  ctx.fpscr.disableFlushMode();
  temp.u32 = REX_RO_U32(0x82258A18, 0x3F000000);
  ctx.f12.f64 = double(temp.f32);
  // addi r3,r3,200
  ctx.r3.s64 = ctx.r3.s64 + 200;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // fmuls f12,f13,f12
  ctx.f12.f64 = REX_FMULS(ctx.f13.f64, ctx.f12.f64);
  // stfs f13,0(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,4(r3)
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, ctx.f12.f64);
  // stfs f0,8(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,28(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915b90
  G2B_CALL(C::sub_82915B90(ctx, base, s));
  // lis r11,-32220
  r11.s64 = -2111569920;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lis r9,2
  ctx.r9.s64 = 131072;
  // fmr f13,f0
  ctx.f13.f64 = f0.f64;
  // addi r28,r11,22080
  r28.s64 = r11.s64 + 22080;
  // fmr f12,f0
  ctx.f12.f64 = f0.f64;
  // lis r11,2
  r11.s64 = 131072;
  // ori r9,r9,236
  ctx.r9.u64 = ctx.r9.u64 | 236;
  // ori r10,r11,232
  ctx.r10.u64 = r11.u64 | 232;
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // li r20,509
  r20.s64 = 509;
  // lfs f26,44(r28)
  fb26.u32 = REX_RO_CFG_U32(0x8224566C, 0xBC4CCCCDu, REX_LOAD_D_U32(r28.u32, 44));
  f26.f64 = rex::ppc::SingleToDoublePure(fb26.u32);
  // addi r11,r11,240
  r11.s64 = r11.s64 + 240;
  // lfs f25,48(r28)
  fb25.u32 = REX_RO_CFG_U32(0x82245670, 0xBD8A3D71u, REX_LOAD_D_U32(r28.u32, 48));
  f25.f64 = rex::ppc::SingleToDoublePure(fb25.u32);
  // li r21,508
  r21.s64 = 508;
  // stfsx f25,r31,r9
  temp.u32 = rex::ppc::QuietSingleBits(fb25.u32);
  BANJO_HOT_STORE_U32_C(r31.u32 + ctx.r9.u32, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // li r27,1
  r27.s64 = 1;
  // stfsx f26,r31,r10
  temp.u32 = rex::ppc::QuietSingleBits(fb26.u32);
  BANJO_HOT_STORE_U32_C(r31.u32 + ctx.r10.u32, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addi r3,r11,36
  ctx.r3.s64 = r11.s64 + 36;
  // lfs f30,0(r28)
  fb30.u32 = REX_RO_CFG_U32(0x82245640, 0x3E4CCCCDu, REX_LOAD_D_U32(r28.u32, 0));
  f30.f64 = rex::ppc::SingleToDoublePure(fb30.u32);
  // lfs f24,4(r28)
  fb24.u32 = REX_RO_CFG_U32(0x82245644, 0x3ECCCCCDu, REX_LOAD_D_U32(r28.u32, 4));
  f24.f64 = rex::ppc::SingleToDoublePure(fb24.u32);
  // lfs f23,8(r28)
  fb23.u32 = REX_RO_CFG_U32(0x82245648, 0xBA83126Fu, REX_LOAD_D_U32(r28.u32, 8));
  f23.f64 = rex::ppc::SingleToDoublePure(fb23.u32);
  // stw r20,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r20.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb30.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r21,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r21.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  ctx.fpscr.disableFlushMode();
  G2B_STORE_D_F32BEC(r11.u32, 8, ctx.f13.f64);
  // stw r27,24(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f24,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb24.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,20(r11)
  G2B_STORE_D_F32BEC(r11.u32, 20, ctx.f12.f64);
  // stfs f23,28(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb23.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,32(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 32, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // lis r11,-32225
  r11.s64 = -2111897600;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,83
  ctx.r10.s64 = 83;
  // lfs f21,12(r28)
  fb21.u32 = REX_RO_CFG_U32(0x8224564C, 0x3EC00000u, REX_LOAD_D_U32(r28.u32, 12));
  f21.f64 = rex::ppc::SingleToDoublePure(fb21.u32);
  // lfs f22,31020(r11)
  fb22.u32 = REX_RO_CFG_U32(0x821F792C, 0xBEC00000u, REX_LOAD_D_U32(r11.u32, 31020));
  f22.f64 = rex::ppc::SingleToDoublePure(fb22.u32);
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // addi r11,r11,2332
  r11.s64 = r11.s64 + 2332;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f22,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb22.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f21,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb21.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915dc8
  G2B_CALL(C::__imp__sub_82915DC8(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lfs f20,20(r28)
  fb20.u32 = REX_RO_CFG_U32(0x82245654, 0x3F19999Au, REX_LOAD_D_U32(r28.u32, 20));
  f20.f64 = rex::ppc::SingleToDoublePure(fb20.u32);
  // li r9,2039
  ctx.r9.s64 = 2039;
  // addi r11,r11,2868
  r11.s64 = r11.s64 + 2868;
  // li r8,2038
  ctx.r8.s64 = 2038;
  // lis r10,-32256
  ctx.r10.s64 = -2113929216;
  // stfs f30,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // li r22,600
  r22.s64 = 600;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addi r3,r11,36
  ctx.r3.s64 = r11.s64 + 36;
  // stfs f20,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb20.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r9,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r9.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,32(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 32, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r8,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r8.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfs f19,4752(r10)
  fb19.u32 = REX_RO_CFG_U32(0x82001290, 0x3D4CCCCDu, REX_LOAD_D_U32(ctx.r10.u32, 4752));
  f19.f64 = rex::ppc::SingleToDoublePure(fb19.u32);
  // stfs f19,28(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb19.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r22,24(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, r22.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // lis r11,-32256
  r11.s64 = -2113929216;
  // li r10,211
  ctx.r10.s64 = 211;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lfs f27,-30184(r26)
  fb27.u32 = REX_RO_CFG_U32(0x82258A18, 0x3F000000u, REX_LOAD_D_U32(r26.u32, -30184));
  f27.f64 = rex::ppc::SingleToDoublePure(fb27.u32);
  // lfs f31,4232(r11)
  fb31.u32 = REX_RO_CFG_U32(0x82001088, 0xBF000000u, REX_LOAD_D_U32(r11.u32, 4232));
  f31.f64 = rex::ppc::SingleToDoublePure(fb31.u32);
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // addi r11,r11,11104
  r11.s64 = r11.s64 + 11104;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb31.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb27.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e98
  G2B_CALL(C::__imp__sub_82915E98(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,311
  ctx.r10.s64 = 311;
  // addi r11,r11,12152
  r11.s64 = r11.s64 + 12152;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r23,1020
  r23.s64 = 1020;
  // lfs f18,36(r28)
  fb18.u32 = REX_RO_CFG_U32(0x82245664, 0xBF333333u, REX_LOAD_D_U32(r28.u32, 36));
  f18.f64 = rex::ppc::SingleToDoublePure(fb18.u32);
  // addi r11,r11,14224
  r11.s64 = r11.s64 + 14224;
  // lfs f17,40(r28)
  fb17.u32 = REX_RO_CFG_U32(0x82245668, 0x3D333333u, REX_LOAD_D_U32(r28.u32, 40));
  f17.f64 = rex::ppc::SingleToDoublePure(fb17.u32);
  // fmr f13,f0
  ctx.f13.f64 = f0.f64;
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // fmr f12,f0
  ctx.f12.f64 = f0.f64;
  // stfs f18,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb18.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r23,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r23.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 8, ctx.f13.f64);
  // stw r27,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f17,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb17.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,20(r11)
  G2B_STORE_D_F32BEC(r11.u32, 20, ctx.f12.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f00
  G2B_CALL(C::__imp__sub_82915F00(ctx, base, s));
  // lis r11,2
  r11.s64 = 131072;
  // lfs f13,22064(r30)
  fb13.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // lis r9,2
  ctx.r9.s64 = 131072;
  // fmr f12,f13
  ctx.f12.f64 = ctx.f13.f64;
  // ori r10,r11,18352
  ctx.r10.u64 = r11.u64 | 18352;
  // fmr f0,f13
  f0.f64 = ctx.f13.f64;
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // ori r9,r9,18356
  ctx.r9.u64 = ctx.r9.u64 | 18356;
  // addi r11,r11,18360
  r11.s64 = r11.s64 + 18360;
  // stfsx f26,r31,r10
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_F32BEC(r31.u32 + ctx.r10.u32, f26.f64);
  // addi r3,r11,36
  ctx.r3.s64 = r11.s64 + 36;
  // stfsx f25,r31,r9
  G2B_STORE_F32BEC(r31.u32 + ctx.r9.u32, f25.f64);
  // stfs f30,4(r11)
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // stw r20,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r20.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r21,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r21.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f24,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, f24.f64);
  // stw r27,24(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,20(r11)
  G2B_STORE_D_F32BEC(r11.u32, 20, ctx.f12.f64);
  // stfs f23,28(r11)
  G2B_STORE_D_F32BEC(r11.u32, 28, f23.f64);
  // stfs f0,32(r11)
  G2B_STORE_D_F32BEC(r11.u32, 32, f0.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, f0.f64);
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,97
  ctx.r10.s64 = 97;
  // addi r11,r11,20452
  r11.s64 = r11.s64 + 20452;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f22,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f22.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f21,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f21.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915dc8
  G2B_CALL(C::__imp__sub_82915DC8(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,1297
  ctx.r10.s64 = 1297;
  // fmr f13,f0
  ctx.f13.f64 = f0.f64;
  // addi r11,r11,20988
  r11.s64 = r11.s64 + 20988;
  // li r9,1296
  ctx.r9.s64 = 1296;
  // addi r3,r11,36
  ctx.r3.s64 = r11.s64 + 36;
  // stfs f30,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r9,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r9.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f20,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, f20.f64);
  // stw r22,24(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, r22.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f19,28(r11)
  G2B_STORE_D_F32BEC(r11.u32, 28, f19.f64);
  // stfs f13,32(r11)
  G2B_STORE_D_F32BEC(r11.u32, 32, ctx.f13.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,223
  ctx.r10.s64 = 223;
  // addi r11,r11,29224
  r11.s64 = r11.s64 + 29224;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e98
  G2B_CALL(C::__imp__sub_82915E98(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,293
  ctx.r10.s64 = 293;
  // addi r11,r11,30272
  r11.s64 = r11.s64 + 30272;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,2
  r11.s64 = r31.s64 + 131072;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r11,r11,32344
  r11.s64 = r11.s64 + 32344;
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f18,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f18.f64);
  // stw r23,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r23.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f17,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, f17.f64);
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f00
  G2B_CALL(C::__imp__sub_82915F00(ctx, base, s));
  // lis r11,-32220
  r11.s64 = -2111569920;
  // lfs f0,76(r28)
  fb0.u32 = REX_RO_CFG_U32(0x8224568C, 0x3F1E353Fu, REX_LOAD_D_U32(r28.u32, 76));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,409
  ctx.r10.s64 = 409;
  // lfs f13,22064(r30)
  fb13.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // lfs f30,25396(r11)
  fb30.u32 = REX_RO_CFG_U32(0x82246334, 0xBF1E353Fu, REX_LOAD_D_U32(r11.u32, 25396));
  f30.f64 = rex::ppc::SingleToDoublePure(fb30.u32);
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // addi r11,r11,-29064
  r11.s64 = r11.s64 + -29064;
  // stfs f30,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb30.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f0,f13
  f0.f64 = ctx.f13.f64;
  // stfs f0,4(r3)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, f0.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // li r10,257
  ctx.r10.s64 = 257;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r11,r11,-26992
  r11.s64 = r11.s64 + -26992;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r9,r31,3
  ctx.r9.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f13,52(r28)
  fb13.u32 = REX_RO_CFG_U32(0x82245674, 0xBF7F9A6Bu, REX_LOAD_D_U32(r28.u32, 52));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r9,r9,-24920
  ctx.r9.s64 = ctx.r9.s64 + -24920;
  // lfs f12,56(r28)
  fb12.u32 = REX_RO_CFG_U32(0x82245678, 0x3E74CC25u, REX_LOAD_D_U32(r28.u32, 56));
  ctx.f12.f64 = rex::ppc::SingleToDoublePure(fb12.u32);
  // addis r10,r31,3
  ctx.r10.s64 = r31.s64 + 196608;
  // lfs f11,60(r28)
  fb11.u32 = REX_RO_CFG_U32(0x8224567C, 0x3F7C0A28u, REX_LOAD_D_U32(r28.u32, 60));
  ctx.f11.f64 = rex::ppc::SingleToDoublePure(fb11.u32);
  // addi r11,r11,-24896
  r11.s64 = r11.s64 + -24896;
  // lfs f10,64(r28)
  fb10.u32 = REX_RO_CFG_U32(0x82245680, 0xBDB88659u, REX_LOAD_D_U32(r28.u32, 64));
  ctx.f10.f64 = rex::ppc::SingleToDoublePure(fb10.u32);
  // addi r10,r10,-24864
  ctx.r10.s64 = ctx.r10.s64 + -24864;
  // lfs f9,68(r28)
  fb9.u32 = REX_RO_CFG_U32(0x82245684, 0x3E4D6A16u, REX_LOAD_D_U32(r28.u32, 68));
  ctx.f9.f64 = rex::ppc::SingleToDoublePure(fb9.u32);
  // lfs f8,72(r28)
  fb8.u32 = REX_RO_CFG_U32(0x82245688, 0x3F42CCF7u, REX_LOAD_D_U32(r28.u32, 72));
  ctx.f8.f64 = rex::ppc::SingleToDoublePure(fb8.u32);
  // fmr f2,f29
  ctx.f2.f64 = f29.f64;
  // stfs f13,4(r9)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r9)
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r9)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f1,f28
  ctx.f1.f64 = f28.f64;
  // stfs f0,12(r9)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r9)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r9)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r9.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb12.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f11,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb11.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f10,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb10.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,28(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f9,8(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb9.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f8,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb8.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x828d92f0
  G2B_CALL(C::sub_828D92F0(ctx, base, s));
  // frsp f13,f1
  ctx.fpscr.disableFlushMode();
  ctx.f13.f64 = double(float(ctx.f1.f64));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // li r10,3432
  ctx.r10.s64 = 3432;
  // lfs f0,84(r28)
  temp.u32 = REX_RO_U32(0x82245694, 0x3F7FF972);
  f0.f64 = double(temp.f32);
  // addi r11,r11,-24836
  r11.s64 = r11.s64 + -24836;
  // lfs f12,22068(r25)
  fb12.u32 = REX_RO_CFG_U32(0x82245634, 0x3F800000u, REX_LOAD_D_U32(r25.u32, 22068));
  ctx.f12.f64 = rex::ppc::SingleToDoublePure(fb12.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f12,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb12.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmuls f13,f13,f0
  ctx.f13.f64 = REX_FMULS(ctx.f13.f64, f0.f64);
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, ctx.f13.f64);
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f68
  G2B_CALL(C::__imp__sub_82915F68(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addis r10,r31,3
  ctx.r10.s64 = r31.s64 + 196608;
  // fmr f13,f20
  ctx.f13.f64 = f20.f64;
  // addi r11,r11,-8420
  r11.s64 = r11.s64 + -8420;
  // addi r10,r10,-8396
  ctx.r10.s64 = ctx.r10.s64 + -8396;
  // li r9,383
  ctx.r9.s64 = 383;
  // addi r3,r10,16
  ctx.r3.s64 = ctx.r10.s64 + 16;
  // stfs f13,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, ctx.f13.f64);
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r9,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, ctx.r9.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfs f12,76(r28)
  fb12.u32 = REX_RO_CFG_U32(0x8224568C, 0x3F1E353Fu, REX_LOAD_D_U32(r28.u32, 76));
  ctx.f12.f64 = rex::ppc::SingleToDoublePure(fb12.u32);
  // stfs f30,4(r10)
  G2B_STORE_D_F32BEC(ctx.r10.u32, 4, f30.f64);
  // stfs f12,8(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb12.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,233
  ctx.r10.s64 = 233;
  // fmr f13,f27
  ctx.f13.f64 = f27.f64;
  // addi r11,r11,-6324
  r11.s64 = r11.s64 + -6324;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, ctx.f13.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r10,r31,3
  ctx.r10.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lfs f13,52(r28)
  fb13.u32 = REX_RO_CFG_U32(0x82245674, 0xBF7F9A6Bu, REX_LOAD_D_U32(r28.u32, 52));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // fmr f12,f0
  ctx.f12.f64 = f0.f64;
  // addi r10,r10,-4252
  ctx.r10.s64 = ctx.r10.s64 + -4252;
  // lfs f11,64(r28)
  fb11.u32 = REX_RO_CFG_U32(0x82245680, 0xBDB88659u, REX_LOAD_D_U32(r28.u32, 64));
  ctx.f11.f64 = rex::ppc::SingleToDoublePure(fb11.u32);
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f10,68(r28)
  fb10.u32 = REX_RO_CFG_U32(0x82245684, 0x3E4D6A16u, REX_LOAD_D_U32(r28.u32, 68));
  ctx.f10.f64 = rex::ppc::SingleToDoublePure(fb10.u32);
  // lfs f9,72(r28)
  fb9.u32 = REX_RO_CFG_U32(0x82245688, 0x3F42CCF7u, REX_LOAD_D_U32(r28.u32, 72));
  ctx.f9.f64 = rex::ppc::SingleToDoublePure(fb9.u32);
  // fmr f2,f29
  ctx.f2.f64 = f29.f64;
  // addi r11,r11,-4228
  r11.s64 = r11.s64 + -4228;
  // fmr f1,f28
  ctx.f1.f64 = f28.f64;
  // stfs f13,4(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,16(r10)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(ctx.r10.u32, 16, ctx.f12.f64);
  // stfs f0,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addis r10,r31,3
  ctx.r10.s64 = r31.s64 + 196608;
  // lfs f13,56(r28)
  fb13.u32 = REX_RO_CFG_U32(0x82245678, 0x3E74CC25u, REX_LOAD_D_U32(r28.u32, 56));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addi r10,r10,-4196
  ctx.r10.s64 = ctx.r10.s64 + -4196;
  // lfs f12,60(r28)
  fb12.u32 = REX_RO_CFG_U32(0x8224567C, 0x3F7C0A28u, REX_LOAD_D_U32(r28.u32, 60));
  ctx.f12.f64 = rex::ppc::SingleToDoublePure(fb12.u32);
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb12.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f11,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb11.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,28(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 28, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f10,8(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb10.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f9,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb9.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x828d92f0
  G2B_CALL(C::sub_828D92F0(ctx, base, s));
  // frsp f11,f1
  ctx.fpscr.disableFlushMode();
  ctx.f11.f64 = double(float(ctx.f1.f64));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // li r10,3820
  ctx.r10.s64 = 3820;
  // lfs f12,84(r28)
  temp.u32 = REX_RO_U32(0x82245694, 0x3F7FF972);
  ctx.f12.f64 = double(temp.f32);
  // addi r11,r11,-4168
  r11.s64 = r11.s64 + -4168;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // lfs f13,22068(r25)
  fb13.u32 = REX_RO_CFG_U32(0x82245634, 0x3F800000u, REX_LOAD_D_U32(r25.u32, 22068));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmuls f12,f11,f12
  ctx.f12.f64 = REX_FMULS(ctx.f11.f64, ctx.f12.f64);
  // stfs f12,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, ctx.f12.f64);
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f68
  G2B_CALL(C::__imp__sub_82915F68(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // fmr f13,f20
  ctx.f13.f64 = f20.f64;
  // addi r11,r11,12248
  r11.s64 = r11.s64 + 12248;
  // lfs f27,76(r28)
  fb27.u32 = REX_RO_CFG_U32(0x8224568C, 0x3F1E353Fu, REX_LOAD_D_U32(r28.u32, 76));
  f27.f64 = rex::ppc::SingleToDoublePure(fb27.u32);
  // li r10,1511
  ctx.r10.s64 = 1511;
  // stfs f13,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, ctx.f13.f64);
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // addi r11,r11,12272
  r11.s64 = r11.s64 + 12272;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f30,4(r11)
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb27.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,1061
  ctx.r10.s64 = 1061;
  // addi r11,r11,20488
  r11.s64 = r11.s64 + 20488;
  // addi r3,r11,20
  ctx.r3.s64 = r11.s64 + 20;
  // stfs f27,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f27.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f30,12(r11)
  G2B_STORE_D_F32BEC(r11.u32, 12, f30.f64);
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,3
  r11.s64 = r31.s64 + 196608;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,853
  ctx.r10.s64 = 853;
  // addi r11,r11,28708
  r11.s64 = r11.s64 + 28708;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f30,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,541
  ctx.r10.s64 = 541;
  // lfs f13,-30184(r26)
  fb13.u32 = REX_RO_CFG_U32(0x82258A18, 0x3F000000u, REX_LOAD_D_U32(r26.u32, -30184));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r11,r11,-28612
  r11.s64 = r11.s64 + -28612;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f00
  G2B_CALL(C::__imp__sub_82915F00(ctx, base, s));
  // fmr f2,f29
  ctx.f2.f64 = f29.f64;
  // fmr f1,f28
  ctx.f1.f64 = f28.f64;
  // bl 0x828d92f0
  G2B_CALL(C::sub_828D92F0(ctx, base, s));
  // frsp f12,f1
  ctx.fpscr.disableFlushMode();
  ctx.f12.f64 = double(float(ctx.f1.f64));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,84(r28)
  temp.u32 = REX_RO_U32(0x82245694, 0x3F7FF972);
  f0.f64 = double(temp.f32);
  // li r10,1510
  ctx.r10.s64 = 1510;
  // addi r11,r11,-24492
  r11.s64 = r11.s64 + -24492;
  // lfs f13,22068(r25)
  fb13.u32 = REX_RO_CFG_U32(0x82245634, 0x3F800000u, REX_LOAD_D_U32(r25.u32, 22068));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmuls f12,f12,f0
  ctx.f12.f64 = REX_FMULS(ctx.f12.f64, f0.f64);
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // fmr f11,f0
  ctx.f11.f64 = f0.f64;
  // stfs f12,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, ctx.f12.f64);
  // stfs f11,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, ctx.f11.f64);
  // fmr f10,f0
  ctx.f10.f64 = f0.f64;
  // stfs f10,20(r11)
  G2B_STORE_D_F32BEC(r11.u32, 20, ctx.f10.f64);
  // stw r10,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f68
  G2B_CALL(C::__imp__sub_82915F68(ctx, base, s));
  // lis r10,-32256
  ctx.r10.s64 = -2113929216;
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r9,1657
  ctx.r9.s64 = 1657;
  // addi r11,r11,-8076
  r11.s64 = r11.s64 + -8076;
  // lfs f13,4704(r10)
  fb13.u32 = REX_RO_CFG_U32(0x82001260, 0x3E99999Au, REX_LOAD_D_U32(ctx.r10.u32, 4704));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addis r10,r31,4
  ctx.r10.s64 = r31.s64 + 262144;
  // addi r10,r10,-8048
  ctx.r10.s64 = ctx.r10.s64 + -8048;
  // stfs f0,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // addi r3,r10,16
  ctx.r3.s64 = ctx.r10.s64 + 16;
  // stfs f13,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r9,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, ctx.r9.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,4(r10)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(ctx.r10.u32, 4, f30.f64);
  // stfs f27,8(r10)
  G2B_STORE_D_F32BEC(ctx.r10.u32, 8, f27.f64);
  // stfs f0,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,1103
  ctx.r10.s64 = 1103;
  // addi r11,r11,168
  r11.s64 = r11.s64 + 168;
  // addi r3,r11,20
  ctx.r3.s64 = r11.s64 + 20;
  // stfs f27,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f27.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f30,12(r11)
  G2B_STORE_D_F32BEC(r11.u32, 12, f30.f64);
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,887
  ctx.r10.s64 = 887;
  // addi r11,r11,8388
  r11.s64 = r11.s64 + 8388;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f30,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f30.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f27,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f27.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e30
  G2B_CALL(C::__imp__sub_82915E30(ctx, base, s));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,491
  ctx.r10.s64 = 491;
  // lfs f13,-30184(r26)
  fb13.u32 = REX_RO_CFG_U32(0x82258A18, 0x3F000000u, REX_LOAD_D_U32(r26.u32, -30184));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r11,r11,16604
  r11.s64 = r11.s64 + 16604;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f00
  G2B_CALL(C::__imp__sub_82915F00(ctx, base, s));
  // fmr f2,f29
  ctx.f2.f64 = f29.f64;
  // fmr f1,f28
  ctx.f1.f64 = f28.f64;
  // bl 0x828d92f0
  G2B_CALL(C::sub_828D92F0(ctx, base, s));
  // frsp f11,f1
  ctx.fpscr.disableFlushMode();
  ctx.f11.f64 = double(float(ctx.f1.f64));
  // addis r11,r31,4
  r11.s64 = r31.s64 + 262144;
  // li r10,1438
  ctx.r10.s64 = 1438;
  // lfs f12,84(r28)
  temp.u32 = REX_RO_U32(0x82245694, 0x3F7FF972);
  ctx.f12.f64 = double(temp.f32);
  // addi r11,r11,20724
  r11.s64 = r11.s64 + 20724;
  // lfs f13,22068(r25)
  fb13.u32 = REX_RO_CFG_U32(0x82245634, 0x3F800000u, REX_LOAD_D_U32(r25.u32, 22068));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmuls f12,f11,f12
  ctx.f12.f64 = REX_FMULS(ctx.f11.f64, ctx.f12.f64);
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r10,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f12,16(r11)
  G2B_STORE_D_F32BEC(r11.u32, 16, ctx.f12.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915f68
  G2B_CALL(C::__imp__sub_82915F68(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addis r10,r31,5
  ctx.r10.s64 = r31.s64 + 327680;
  // lfs f13,120(r28)
  fb13.u32 = REX_RO_CFG_U32(0x822456B8, 0xBE99999Au, REX_LOAD_D_U32(r28.u32, 120));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r11,r11,-28396
  r11.s64 = r11.s64 + -28396;
  // lfs f30,124(r28)
  fb30.u32 = REX_RO_CFG_U32(0x822456BC, 0x3E9E353Fu, REX_LOAD_D_U32(r28.u32, 124));
  f30.f64 = rex::ppc::SingleToDoublePure(fb30.u32);
  // addi r10,r10,-28368
  ctx.r10.s64 = ctx.r10.s64 + -28368;
  // lis r9,-32220
  ctx.r9.s64 = -2111569920;
  // li r8,131
  ctx.r8.s64 = 131;
  // addi r3,r10,16
  ctx.r3.s64 = ctx.r10.s64 + 16;
  // stfs f0,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r27,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, r27.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,8(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f13,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,16(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,24(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 24, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r8,0(r10)
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 0, ctx.r8.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // lfs f31,25392(r9)
  fb31.u32 = REX_RO_CFG_U32(0x82246330, 0xBE9E353Fu, REX_LOAD_D_U32(ctx.r9.u32, 25392));
  f31.f64 = rex::ppc::SingleToDoublePure(fb31.u32);
  // stfs f31,4(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb31.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,8(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb30.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 8, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,12(r10)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r10.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,113
  ctx.r10.s64 = 113;
  // addi r11,r11,-26296
  r11.s64 = r11.s64 + -26296;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f30.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,107
  ctx.r10.s64 = 107;
  // addi r11,r11,-24224
  r11.s64 = r11.s64 + -24224;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f30.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r10,127
  ctx.r10.s64 = 127;
  // addi r11,r11,-22152
  r11.s64 = r11.s64 + -22152;
  // addi r3,r11,16
  ctx.r3.s64 = r11.s64 + 16;
  // stfs f31,4(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 4, f31.f64);
  // stw r10,0(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, ctx.r10.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f30,8(r11)
  G2B_STORE_D_F32BEC(r11.u32, 8, f30.f64);
  // stfs f0,12(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915d60
  G2B_CALL(C::__imp__sub_82915D60(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f0,22064(r30)
  fb0.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // li r28,20
  r28.s64 = 20;
  // lfs f13,22076(r24)
  fb13.u32 = REX_RO_CFG_U32(0x8224563C, 0x473B8000u, REX_LOAD_D_U32(r24.u32, 22076));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r11,r11,-20080
  r11.s64 = r11.s64 + -20080;
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f13,0(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,8(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 20, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,16(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e98
  G2B_CALL(C::__imp__sub_82915E98(ctx, base, s));
  // addis r11,r31,5
  r11.s64 = r31.s64 + 327680;
  // lfs f13,22064(r30)
  fb13.u32 = REX_RO_CFG_U32(0x82245630, 0x0u, REX_LOAD_D_U32(r30.u32, 22064));
  ctx.f13.f64 = rex::ppc::SingleToDoublePure(fb13.u32);
  // addi r11,r11,-19024
  r11.s64 = r11.s64 + -19024;
  // lfs f0,22076(r24)
  fb0.u32 = REX_RO_CFG_U32(0x8224563C, 0x473B8000u, REX_LOAD_D_U32(r24.u32, 22076));
  f0.f64 = rex::ppc::SingleToDoublePure(fb0.u32);
  // addi r3,r11,24
  ctx.r3.s64 = r11.s64 + 24;
  // stfs f0,0(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb0.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 0, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // fmr f0,f13
  f0.f64 = ctx.f13.f64;
  // stfs f13,4(r11)
  temp.u32 = rex::ppc::QuietSingleBits(fb13.u32);
  BANJO_HOT_STORE_D_U32_C(r11.u32, 4, temp.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,8(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 8, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,20(r11)
  REX_FLUSH_KNOWN_OFF();
  G2B_STORE_D_F32BEC(r11.u32, 20, f0.f64);
  // stw r28,12(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 12, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stw r28,16(r11)
  BANJO_HOT_STORE_D_U32_C(r11.u32, 16, r28.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // stfs f0,4(r3)
  G2B_STORE_D_F32BEC(ctx.r3.u32, 4, f0.f64);
  // stw r29,0(r3)
  BANJO_HOT_STORE_D_U32_C(ctx.r3.u32, 0, r29.u32);
  if (s.Stopped()) [[unlikely]] return true;
  // bl 0x82915e98
  G2B_CALL(C::__imp__sub_82915E98(ctx, base, s));
  // mr r3,r31
  ctx.r3.u64 = r31.u64;
  // addi r1,r1,304
  r1l.s64 = r1l.s64 + 304;
  // addi r12,r1,-104
  r12.s64 = r1l.s64 + -104;
  // bl 0x828d86c8
  // b 0x828d7d68
  return true;
}
}

// n_829195F0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_82919C78: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_8291ABA0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_8291AD10: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_8291C1A0: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

// n_8291D558: left out, its code is the game's own (recompiled) with edits; natives.csv says what it does.

}  // namespace pgr4_sdk_audio_g2b

namespace n_82916E20 = pgr4_sdk_audio_g2b::n_82916E20;
namespace n_829195F0 = pgr4_sdk_audio_g2b::n_829195F0;
namespace n_82919C78 = pgr4_sdk_audio_g2b::n_82919C78;
namespace n_8291ABA0 = pgr4_sdk_audio_g2b::n_8291ABA0;
namespace n_8291AD10 = pgr4_sdk_audio_g2b::n_8291AD10;
namespace n_8291C1A0 = pgr4_sdk_audio_g2b::n_8291C1A0;
namespace n_8291D558 = pgr4_sdk_audio_g2b::n_8291D558;

}  // namespace banjo::hand
