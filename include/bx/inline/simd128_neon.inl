/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_SIMD_T_H_HEADER_GUARD
#	error "Must be included from bx/simd_t.h!"
#endif // BX_SIMD_T_H_HEADER_GUARD

namespace bx
{

#if BX_COMPILER_CLANG
#	define BX_SIMD_SHUFFLE_A(_a,  _i0, _i1, _i2, _i3)     __builtin_shufflevector(_a, _a, _i0, _i1, _i2, _i3 )
#	define BX_SIMD_SHUFFLE_AB(_a, _b, _i0, _i1, _i2, _i3) __builtin_shufflevector(_a, _b, _i0, _i1, _i2, _i3 )
#elif BX_COMPILER_MSVC
	template<uint8_t I0, uint8_t I1, uint8_t I2, uint8_t I3>
	BX_SIMD_FORCE_INLINE float32x4_t simd128_neon_shuffle(float32x4_t _a, float32x4_t _b)
	{
		alignas(16) static constexpr uint8_t kIndex[16] =
		{
			uint8_t(I0*4+0), uint8_t(I0*4+1), uint8_t(I0*4+2), uint8_t(I0*4+3),
			uint8_t(I1*4+0), uint8_t(I1*4+1), uint8_t(I1*4+2), uint8_t(I1*4+3),
			uint8_t(I2*4+0), uint8_t(I2*4+1), uint8_t(I2*4+2), uint8_t(I2*4+3),
			uint8_t(I3*4+0), uint8_t(I3*4+1), uint8_t(I3*4+2), uint8_t(I3*4+3),
		};

		const uint8x16_t   index  = vld1q_u8(kIndex);
		const uint8x16x2_t table  = { { vreinterpretq_u8_f32(_a), vreinterpretq_u8_f32(_b) } };
		const uint8x16_t   result = vqtbl2q_u8(table, index);
		return vreinterpretq_f32_u8(result);
	}

#	define BX_SIMD_SHUFFLE_A(_a,  _i0, _i1, _i2, _i3)     simd128_neon_shuffle<_i0, _i1, _i2, _i3>(_a, _a)
#	define BX_SIMD_SHUFFLE_AB(_a, _b, _i0, _i1, _i2, _i3) simd128_neon_shuffle<_i0, _i1, _i2, _i3>(_a, _b)
#else
#	define BX_SIMD_SHUFFLE_A(_a,  _i0, _i1, _i2, _i3)     __builtin_shuffle(_a, (uint32x4_t){ _i0, _i1, _i2, _i3 })
#	define BX_SIMD_SHUFFLE_AB(_a, _b, _i0, _i1, _i2, _i3) __builtin_shuffle(_a, _b, (uint32x4_t){ _i0, _i1, _i2, _i3 })
#endif

#define ELEMx 0
#define ELEMy 1
#define ELEMz 2
#define ELEMw 3
#define BX_SIMD128_IMPLEMENT_SWIZZLE(_x, _y, _z, _w)                                                 \
			template<>                                                                               \
			BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_swiz_##_x##_y##_z##_w(simd128_neon_t _a) \
			{                                                                                        \
				return BX_SIMD_SHUFFLE_A(_a, ELEM##_x, ELEM##_y, ELEM##_z, ELEM##_w);                \
			}

#include "simd128_swizzle.inl"

#undef BX_SIMD128_IMPLEMENT_SWIZZLE
#undef ELEMw
#undef ELEMz
#undef ELEMy
#undef ELEMx

#define BX_SIMD128_IMPLEMENT_TEST(_xyzw, _swizzle)                                    \
			template<>                                                                \
			BX_SIMD_FORCE_INLINE bool simd128_test_any_##_xyzw(simd128_neon_t _test)  \
			{                                                                         \
				const simd128_neon_t tmp0 = simd128_x32_swiz_##_swizzle(_test);       \
				return simd128_test_any_ni(tmp0);                                     \
			}                                                                         \
			                                                                          \
			template<>                                                                \
			BX_SIMD_FORCE_INLINE bool simd128_test_all_##_xyzw(simd128_neon_t _test)  \
			{                                                                         \
				const simd128_neon_t tmp0 = simd128_x32_swiz_##_swizzle(_test);       \
				return simd128_test_all_ni(tmp0);                                     \
			}

	BX_SIMD128_IMPLEMENT_TEST(x,    xxxx);
	BX_SIMD128_IMPLEMENT_TEST(y,    yyyy);
	BX_SIMD128_IMPLEMENT_TEST(xy,   xyyy);
	BX_SIMD128_IMPLEMENT_TEST(z,    zzzz);
	BX_SIMD128_IMPLEMENT_TEST(xz,   xzzz);
	BX_SIMD128_IMPLEMENT_TEST(yz,   yzzz);
	BX_SIMD128_IMPLEMENT_TEST(xyz,  xyzz);
	BX_SIMD128_IMPLEMENT_TEST(w,    wwww);
	BX_SIMD128_IMPLEMENT_TEST(xw,   xwww);
	BX_SIMD128_IMPLEMENT_TEST(yw,   ywww);
	BX_SIMD128_IMPLEMENT_TEST(xyw,  xyww);
	BX_SIMD128_IMPLEMENT_TEST(zw,   zwww);
	BX_SIMD128_IMPLEMENT_TEST(xzw,  xzww);
	BX_SIMD128_IMPLEMENT_TEST(yzw,  yzww);

#undef BX_SIMD128_IMPLEMENT_TEST

	template<>
	BX_SIMD_FORCE_INLINE bool simd128_test_any_xyzw(simd128_neon_t _test)
	{
		return simd128_test_any_ni(_test);
	}

	template<>
	BX_SIMD_FORCE_INLINE bool simd128_test_all_xyzw(simd128_neon_t _test)
	{
		return simd128_test_all_ni(_test);
	}

	template<>
	BX_SIMD_FORCE_INLINE bool simd128_test_zero(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const uint32x4_t ai     = vreinterpretq_u32_f32(_a);
		const uint32x4_t bi     = vreinterpretq_u32_f32(_b);
		const uint32x4_t masked = vandq_u32(ai, bi);
		return 0 == vmaxvq_u32(masked);
#else
		return simd128_test_zero_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_xyAB(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 0, 1, 4, 5);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_ABxy(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 4, 5, 0, 1);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_CDzw(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 6, 7, 2, 3);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_zwCD(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 2, 3, 6, 7);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_xAyB(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 0, 4, 1, 5);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_AxBy(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 4, 0, 5, 1);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_zCwD(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 2, 6, 3, 7);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_CzDw(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 6, 2, 7, 3);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_xzAC(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 0, 2, 4, 6);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_ywBD(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 1, 3, 5, 7);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_xxAA(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 0, 0, 4, 4);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_yyBB(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 1, 1, 5, 5);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_zzCC(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 2, 2, 6, 6);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_wwDD(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 3, 3, 7, 7);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_xAzC(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 0, 4, 2, 6);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_shuf_yBwD(simd128_neon_t _a, simd128_neon_t _b)
	{
		return BX_SIMD_SHUFFLE_AB(_a, _b, 1, 5, 3, 7);
	}

#undef BX_SIMD_SHUFFLE_A
#undef BX_SIMD_SHUFFLE_AB

	template<>
	BX_SIMD_FORCE_INLINE float simd128_f32_x(simd128_neon_t _a) { return vgetq_lane_f32(_a, 0); }

	template<>
	BX_SIMD_FORCE_INLINE float simd128_f32_y(simd128_neon_t _a) { return vgetq_lane_f32(_a, 1); }

	template<>
	BX_SIMD_FORCE_INLINE float simd128_f32_z(simd128_neon_t _a) { return vgetq_lane_f32(_a, 2); }

	template<>
	BX_SIMD_FORCE_INLINE float simd128_f32_w(simd128_neon_t _a) { return vgetq_lane_f32(_a, 3); }

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_ld(const void* _ptr)
	{
		return vld1q_f32(reinterpret_cast<const float32_t*>(_ptr));
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_ldu(const void* _ptr)
	{
		return simd128_ld<simd128_neon_t>(_ptr);
	}

	template<>
	BX_SIMD_FORCE_INLINE void simd128_st(void* _ptr, simd128_neon_t _a)
	{
		vst1q_f32(reinterpret_cast<float32_t*>(_ptr), _a);
	}

	template<>
	BX_SIMD_FORCE_INLINE void simd128_stu(void* _ptr, simd128_neon_t _a)
	{
		simd128_st(_ptr, _a);
	}

	template<>
	BX_SIMD_FORCE_INLINE void simd128_x32_st1(void* _ptr, simd128_neon_t _a)
	{
		vst1q_lane_f32(reinterpret_cast<float32_t*>(_ptr), _a, 0);
	}

	template<>
	BX_SIMD_FORCE_INLINE void simd128_stream(void* _ptr, simd128_neon_t _a)
	{
		vst1q_f32(reinterpret_cast<float32_t*>(_ptr), _a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_ld(float _x, float _y, float _z, float _w)
	{
		const float32_t val[4] = {_x, _y, _z, _w};
		return vld1q_f32(val);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_ld(uint32_t _x, uint32_t _y, uint32_t _z, uint32_t _w)
	{
		const uint32_t val[4] = {_x, _y, _z, _w};
		const uint32x4_t tmp  = vld1q_u32(val);
		return vreinterpretq_f32_u32(tmp);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_ld(int32_t _x, int32_t _y, int32_t _z, int32_t _w)
	{
		const int32_t val[4] = {_x, _y, _z, _w};
		const int32x4_t tmp  = vld1q_s32(val);
		return vreinterpretq_f32_s32(tmp);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(float _a)
	{
		return vdupq_n_f32(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(int32_t _a)
	{
		const int32x4_t tmp = vdupq_n_s32(_a);
		return vreinterpretq_f32_s32(tmp);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(uint32_t _a)
	{
		const int32x4_t tmp = vdupq_n_s32(int32_t(_a));
		return vreinterpretq_f32_s32(tmp);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(double _a)
	{
#if BX_ARCH_64BIT
		const float64x2_t tmp = vdupq_n_f64(_a);
		return vreinterpretq_f32_f64(tmp);
#else
		const float val = float(_a);
		return vdupq_n_f32(val);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_zero()
	{
		return simd128_splat<simd128_neon_t>(0);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_itof(simd128_neon_t _a)
	{
		const int32x4_t itof = vreinterpretq_s32_f32(_a);
		return vcvtq_f32_s32(itof);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_ftoi_trunc(simd128_neon_t _a)
	{
		const int32x4_t ftoi = vcvtq_s32_f32(_a);
		return vreinterpretq_f32_s32(ftoi);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_ftoi_round(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const int32x4_t ftoi = vcvtnq_s32_f32(_a);
		return vreinterpretq_f32_s32(ftoi);
#else
		return simd_f32_ftoi_round_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_round(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		return vrndnq_f32(_a);
#else
		return simd_f32_round_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_ceil(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		return vrndpq_f32(_a);
#else
		return simd_f32_ceil_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_floor(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		return vrndmq_f32(_a);
#else
		return simd_f32_floor_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_trunc(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		return vrndq_f32(_a);
#else
		return simd_f32_trunc_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		return vaddq_f32(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		return vsubq_f32(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_mul(simd128_neon_t _a, simd128_neon_t _b)
	{
		return vmulq_f32(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_div(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		return vdivq_f32(_a, _b);
#else
		return simd_f32_div_nr_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rcp_est(simd128_neon_t _a)
	{
		return vrecpeq_f32(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rcp(simd128_neon_t _a)
	{
		return simd_f32_rcp_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rsqrt_est(simd128_neon_t _a)
	{
		return vrsqrteq_f32(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_sqrt(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		return vsqrtq_f32(_a);
#else
		float a[4], r[4];
		vst1q_f32(a, _a);
		__asm__("vsqrt.f32 %0, %1" : "=t"(r[0]) : "t"(a[0]) );
		__asm__("vsqrt.f32 %0, %1" : "=t"(r[1]) : "t"(a[1]) );
		__asm__("vsqrt.f32 %0, %1" : "=t"(r[2]) : "t"(a[2]) );
		__asm__("vsqrt.f32 %0, %1" : "=t"(r[3]) : "t"(a[3]) );
		return vld1q_f32(r);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_sqrt1(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const float32x2_t lo     = vget_low_f32(_a);
		const float32x2_t result = vsqrt_f32(lo);
		return vcombine_f32(result, result);
#else
		const float a = vgetq_lane_f32(_a, 0);
		float r;
		__asm__("vsqrt.f32 %0, %1" : "=t"(r) : "t"(a) );
		return vdupq_n_f32(r);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rsqrt(simd128_neon_t _a)
	{
		return simd_f32_rsqrt_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		return vminq_f32(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		return vmaxq_f32(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t result = vceqq_f32(_a, _b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t result = vcltq_f32(_a, _b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmple(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t result = vcleq_f32(_a, _b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t result = vcgtq_f32(_a, _b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmpge(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t result = vcgeq_f32(_a, _b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t a   = vreinterpretq_s32_f32(_a);
		const int32x4_t b   = vreinterpretq_s32_f32(_b);
		const int32x4_t add = vaddq_s32(a, b);
		return vreinterpretq_f32_s32(add);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t a   = vreinterpretq_s32_f32(_a);
		const int32x4_t b   = vreinterpretq_s32_f32(_b);
		const int32x4_t sub = vsubq_s32(a, b);
		return vreinterpretq_f32_s32(sub);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_neg(simd128_neon_t _a)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t result = vnegq_s32(a);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_abs(simd128_neon_t _a)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t result = vabsq_s32(a);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t b      = vreinterpretq_s32_f32(_b);
		const int32x4_t result = vminq_s32(a, b);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t b      = vreinterpretq_s32_f32(_b);
		const int32x4_t result = vmaxq_s32(a, b);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t  a      = vreinterpretq_s32_f32(_a);
		const int32x4_t  b      = vreinterpretq_s32_f32(_b);
		const uint32x4_t result = vceqq_s32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t  a      = vreinterpretq_s32_f32(_a);
		const int32x4_t  b      = vreinterpretq_s32_f32(_b);
		const uint32x4_t result = vcltq_s32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int32x4_t  a      = vreinterpretq_s32_f32(_a);
		const int32x4_t  b      = vreinterpretq_s32_f32(_b);
		const uint32x4_t result = vcgtq_s32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd128_i32_min(simd128_i32_max(_a, _min), _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vaddq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vsubq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_mul(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vmulq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vminq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vmaxq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd128_u32_min(simd128_u32_max(_a, _min), _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vceqq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vcltq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i32_div_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i32_mod(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i32_mod_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u32_div_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_mod(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u32_mod_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u32_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vcgtq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i16_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int16x8_t a      = vreinterpretq_s16_f32(_a);
		const int16x8_t b      = vreinterpretq_s16_f32(_b);
		const int16x8_t result = vaddq_s16(a, b);
		return vreinterpretq_f32_s16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i16_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int16x8_t a      = vreinterpretq_s16_f32(_a);
		const int16x8_t b      = vreinterpretq_s16_f32(_b);
		const int16x8_t result = vsubq_s16(a, b);
		return vreinterpretq_f32_s16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i16_mullo(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int16x8_t a      = vreinterpretq_s16_f32(_a);
		const int16x8_t b      = vreinterpretq_s16_f32(_b);
		const int16x8_t result = vmulq_s16(a, b);
		return vreinterpretq_f32_s16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i16_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int16x8_t  a      = vreinterpretq_s16_f32(_a);
		const int16x8_t  b      = vreinterpretq_s16_f32(_b);
		const uint16x8_t result = vceqq_s16(a, b);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x16_sll(simd128_neon_t _a, int _count)
	{
		const uint16x8_t a       = vreinterpretq_u16_f32(_a);
		const int16x8_t  shift   = vdupq_n_s16((int16_t)_count);
		const uint16x8_t result  = vshlq_u16(a, shift);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x16_srl(simd128_neon_t _a, int _count)
	{
		const uint16x8_t a       = vreinterpretq_u16_f32(_a);
		const int16x8_t  shift   = vdupq_n_s16((int16_t)-_count);
		const uint16x8_t result  = vshlq_u16(a, shift);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(int16_t _a)
	{
		const int16x8_t result = vdupq_n_s16(_a);
		return vreinterpretq_f32_s16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(uint16_t _a)
	{
		const uint16x8_t result = vdupq_n_u16(_a);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i8_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int8x16_t a      = vreinterpretq_s8_f32(_a);
		const int8x16_t b      = vreinterpretq_s8_f32(_b);
		const int8x16_t result = vaddq_s8(a, b);
		return vreinterpretq_f32_s8(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i8_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int8x16_t a      = vreinterpretq_s8_f32(_a);
		const int8x16_t b      = vreinterpretq_s8_f32(_b);
		const int8x16_t result = vsubq_s8(a, b);
		return vreinterpretq_f32_s8(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i8_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int8x16_t  a      = vreinterpretq_s8_f32(_a);
		const int8x16_t  b      = vreinterpretq_s8_f32(_b);
		const uint8x16_t result = vceqq_s8(a, b);
		return vreinterpretq_f32_u8(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u8_satadd(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint8x16_t a      = vreinterpretq_u8_f32(_a);
		const uint8x16_t b      = vreinterpretq_u8_f32(_b);
		const uint8x16_t result = vqaddq_u8(a, b);
		return vreinterpretq_f32_u8(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u8_satsub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint8x16_t a      = vreinterpretq_u8_f32(_a);
		const uint8x16_t b      = vreinterpretq_u8_f32(_b);
		const uint8x16_t result = vqsubq_u8(a, b);
		return vreinterpretq_f32_u8(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u16_satadd(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint16x8_t a      = vreinterpretq_u16_f32(_a);
		const uint16x8_t b      = vreinterpretq_u16_f32(_b);
		const uint16x8_t result = vqaddq_u16(a, b);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u16_satsub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint16x8_t a      = vreinterpretq_u16_f32(_a);
		const uint16x8_t b      = vreinterpretq_u16_f32(_b);
		const uint16x8_t result = vqsubq_u16(a, b);
		return vreinterpretq_f32_u16(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_and(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vandq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_andc(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vbicq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_or(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vorrq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_xor(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = veorq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_sll(simd128_neon_t _a, int _count)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const int32x4_t  shift  = vdupq_n_s32(_count);
		const uint32x4_t result = vshlq_u32(a, shift);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_srl(simd128_neon_t _a, int _count)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const int32x4_t  shift  = vdupq_n_s32(-_count);
		const uint32x4_t result = vshlq_u32(a, shift);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_sra(simd128_neon_t _a, int _count)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t shift  = vdupq_n_s32(-_count);
		const int32x4_t result = vshlq_s32(a, shift);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_sll(simd128_neon_t _a, simd128_neon_t _count)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const int32x4_t  c      = vreinterpretq_s32_f32(_count);
		const uint32x4_t result = vshlq_u32(a, c);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_srl(simd128_neon_t _a, simd128_neon_t _count)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const int32x4_t  c      = vreinterpretq_s32_f32(_count);
		const int32x4_t  cneg   = vnegq_s32(c);
		const uint32x4_t result = vshlq_u32(a, cneg);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x32_sra(simd128_neon_t _a, simd128_neon_t _count)
	{
		const int32x4_t a      = vreinterpretq_s32_f32(_a);
		const int32x4_t c      = vreinterpretq_s32_f32(_count);
		const int32x4_t cneg   = vnegq_s32(c);
		const int32x4_t result = vshlq_s32(a, cneg);
		return vreinterpretq_f32_s32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x8_shuffle(simd128_neon_t _a, simd128_neon_t _indices)
	{
#if BX_ARCH_64BIT
		const uint8x16_t a       = vreinterpretq_u8_f32(_a);
		const uint8x16_t indices = vreinterpretq_u8_f32(_indices);
		const uint8x16_t result  = vqtbl1q_u8(a, indices);
		return vreinterpretq_f32_u8(result);
#else
		return simd_x8_shuffle_ni(_a, _indices);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x8_shuffle(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _indices)
	{
#if BX_ARCH_64BIT
		const uint8x16x2_t tbl     = { { vreinterpretq_u8_f32(_a), vreinterpretq_u8_f32(_b) } };
		const uint8x16_t   indices = vreinterpretq_u8_f32(_indices);
		const uint8x16_t   result  = vqtbl2q_u8(tbl, indices);
		return vreinterpretq_f32_u8(result);
#else
		return simd_x8_shuffle_ni(_a, _b, _indices);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_selb(simd128_neon_t _mask, simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t mask   = vreinterpretq_u32_f32(_mask);
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vbslq_u32(mask, a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_sels(simd128_neon_t _test, simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_sels_ni(_test, _a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_not(simd128_neon_t _a)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t result = vmvnq_u32(a);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_orc(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint32x4_t a      = vreinterpretq_u32_f32(_a);
		const uint32x4_t b      = vreinterpretq_u32_f32(_b);
		const uint32x4_t result = vornq_u32(a, b);
		return vreinterpretq_f32_u32(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_orx(simd128_neon_t _a)
	{
		return simd128_orx_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_madd(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		return vfmaq_f32(_c, _a, _b);
#else
		return simd_f32_madd_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_msub(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		const simd128_neon_t nmsub  = vfmsq_f32(_c, _a, _b);
		const simd128_neon_t result = vnegq_f32(nmsub);
		return result;
#else
		return simd_f32_msub_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_nmsub(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		return vfmsq_f32(_c, _a, _b);
#else
		return simd_f32_nmsub_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE int simd128_x32_signbitsmask(simd128_neon_t _a)
	{
		const uint32x4_t a       = vreinterpretq_u32_f32(_a);
		const uint32x4_t msb     = vshrq_n_u32(a, 31);
		const int32x2_t  shiftLo = vcreate_s32(UINT64_C(0x0000000100000000) );
		const int32x2_t  shiftHi = vcreate_s32(UINT64_C(0x0000000300000002) );
		const int32x4_t  shift   = vcombine_s32(shiftLo, shiftHi);
		const uint32x4_t bits    = vshlq_u32(msb, shift);
		const uint64x2_t sum     = vpaddlq_u32(bits);
		const uint64_t   lo      = vgetq_lane_u64(sum, 0);
		const uint64_t   hi      = vgetq_lane_u64(sum, 1);
		return int(lo | hi);
	}

	template<>
	BX_SIMD_FORCE_INLINE int simd128_x8_signbitsmask(simd128_neon_t _a)
	{
		const uint8x16_t a       = vreinterpretq_u8_f32(_a);
		const uint8x16_t msb     = vshrq_n_u8(a, 7);
		const int8x8_t   shiftLo = vcreate_s8(UINT64_C(0x0706050403020100) );
		const int8x16_t  shift   = vcombine_s8(shiftLo, shiftLo);
		const uint8x16_t bits    = vshlq_u8(msb, shift);
		const uint16x8_t sum16   = vpaddlq_u8(bits);
		const uint32x4_t sum32   = vpaddlq_u16(sum16);
		const uint64x2_t sum64   = vpaddlq_u32(sum32);
		const uint64_t   lo      = vgetq_lane_u64(sum64, 0);
		const uint64_t   hi      = vgetq_lane_u64(sum64, 1);
		return int(lo | (hi << 8) );
	}

	template<>
	BX_SIMD_FORCE_INLINE bool simd128_x8_signbits_any(simd128_neon_t _a)
	{
		const int8x16_t  a       = vreinterpretq_s8_f32(_a);
		const int8x16_t  signs   = vshrq_n_s8(a, 7);
		const uint16x8_t pairs   = vreinterpretq_u16_s8(signs);
		const uint8x8_t  nibbles = vshrn_n_u16(pairs, 4);
		const uint64x1_t bits    = vreinterpret_u64_u8(nibbles);
		const uint64_t   mask    = vget_lane_u64(bits, 0);
		return 0 != mask;
	}

	template<>
	BX_SIMD_FORCE_INLINE int32_t simd128_x8_signbits_first(simd128_neon_t _a)
	{
		const int8x16_t  a       = vreinterpretq_s8_f32(_a);
		const int8x16_t  signs   = vshrq_n_s8(a, 7);
		const uint16x8_t pairs   = vreinterpretq_u16_s8(signs);
		const uint8x8_t  nibbles = vshrn_n_u16(pairs, 4);
		const uint64x1_t bits    = vreinterpret_u64_u8(nibbles);
		const uint64_t   mask    = vget_lane_u64(bits, 0);
		const simd64_t   word    = simd64_splat(mask);
		const simd64_t   cnt     = simd64_x64_cnttz(word);
		return int32_t(cnt.u64 >> 2);
	}

	template<>
	BX_SIMD_FORCE_INLINE int32_t simd128_x8_signbits_last(simd128_neon_t _a)
	{
		const int8x16_t  a       = vreinterpretq_s8_f32(_a);
		const int8x16_t  signs   = vshrq_n_s8(a, 7);
		const uint16x8_t pairs   = vreinterpretq_u16_s8(signs);
		const uint8x8_t  nibbles = vshrn_n_u16(pairs, 4);
		const uint64x1_t bits    = vreinterpret_u64_u8(nibbles);
		const uint64_t   mask    = vget_lane_u64(bits, 0);
		const simd64_t   word    = simd64_splat(mask);
		const simd64_t   cnt     = simd64_x64_cntlz(word);
		return (63 - int32_t(cnt.u64) ) >> 2;
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_neg(simd128_neon_t _a)
	{
		return vnegq_f32(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_abs(simd128_neon_t _a)
	{
		return vabsq_f32(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd_f32_clamp_ni(_a, _min, _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_lerp(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _s)
	{
		return simd_f32_lerp_ni(_a, _b, _s);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_sqrt_nr(simd128_neon_t _a)
	{
		return simd_f32_sqrt_nr_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rsqrt_nr(simd128_neon_t _a)
	{
		return simd_f32_rsqrt_nr_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_rsqrt_carmack(simd128_neon_t _a)
	{
		return simd_f32_rsqrt_carmack_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_div_nr(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_f32_div_nr_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_dot3(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd128_f32_dot3_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_dot(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd128_f32_dot_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cross3(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd128_f32_cross3_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_normalize3(simd128_neon_t _a)
	{
		return simd128_f32_normalize3_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f32_cmpneq(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_f32_cmpneq_ni(_a, _b);
	}

#if BX_ARCH_64BIT

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vaddq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vsubq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_mul(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vmulq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vdivq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vminq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t result = vmaxq_f64(a, b);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_madd(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t c      = vreinterpretq_f64_f32(_c);
		const float64x2_t result = vfmaq_f64(c, a, b);
		return vreinterpretq_f32_f64(result);
#else
		return simd_f64_madd_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_nmsub(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const float64x2_t c      = vreinterpretq_f64_f32(_c);
		const float64x2_t result = vfmsq_f64(c, a, b);
		return vreinterpretq_f32_f64(result);
#else
		return simd_f64_nmsub_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_neg(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vnegq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_abs(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vabsq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd128_f64_min(simd128_f64_max(_a, _min), _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_lerp(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _s)
	{
		return simd_f64_lerp_ni(_a, _b, _s);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_rcp(simd128_neon_t _a)
	{
		return simd_f64_rcp_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sqrt(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vsqrtq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sqrt1(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x1_t lo     = vget_low_f64(a);
		const float64x1_t sqrt   = vsqrt_f64(lo);
		const float64x2_t result = vcombine_f64(sqrt, sqrt);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_rsqrt(simd128_neon_t _a)
	{
		return simd_f64_rsqrt_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_round(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vrndnq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_ceil(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vrndpq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_floor(simd128_neon_t _a)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t result = vrndmq_f64(a);
		return vreinterpretq_f32_f64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const uint64x2_t  result = vceqq_f64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpneq(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_f64_cmpneq_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const uint64x2_t  result = vcltq_f64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmple(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const uint64x2_t  result = vcleq_f64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const uint64x2_t  result = vcgtq_f64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpge(simd128_neon_t _a, simd128_neon_t _b)
	{
		const float64x2_t a      = vreinterpretq_f64_f32(_a);
		const float64x2_t b      = vreinterpretq_f64_f32(_b);
		const uint64x2_t  result = vcgeq_f64(a, b);
		return vreinterpretq_f32_u64(result);
	}

#else

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] + b[0];
		r[1] = a[1] + b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] - b[0];
		r[1] = a[1] - b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_mul(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] * b[0];
		r[1] = a[1] * b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] / b[0];
		r[1] = a[1] / b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] < b[0] ? a[0] : b[0];
		r[1] = a[1] < b[1] ? a[1] : b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] > b[0] ? a[0] : b[0];
		r[1] = a[1] > b[1] ? a[1] : b[1];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_madd(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		double a[2], b[2], c[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		vst1q_f32((float*)c, _c);
		r[0] = __builtin_fma(a[0], b[0], c[0]);
		r[1] = __builtin_fma(a[1], b[1], c[1]);
		return vld1q_f32((const float*)r);
#else
		return simd_f64_madd_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_nmsub(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _c)
	{
#if BX_CONFIG_FMA
		double a[2], b[2], c[2], r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		vst1q_f32((float*)c, _c);
		r[0] = __builtin_fma(-a[0], b[0], c[0]);
		r[1] = __builtin_fma(-a[1], b[1], c[1]);
		return vld1q_f32((const float*)r);
#else
		return simd_f64_nmsub_ni(_a, _b, _c);
#endif // BX_CONFIG_FMA
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_neg(simd128_neon_t _a)
	{
		return simd_f64_neg_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_abs(simd128_neon_t _a)
	{
		return simd_f64_abs_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd128_f64_min(simd128_f64_max(_a, _min), _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_lerp(simd128_neon_t _a, simd128_neon_t _b, simd128_neon_t _s)
	{
		return simd_f64_lerp_ni(_a, _b, _s);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_rcp(simd128_neon_t _a)
	{
		return simd_f64_rcp_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sqrt(simd128_neon_t _a)
	{
		double a[2], r[2];
		vst1q_f32((float*)a, _a);
		__asm__("vsqrt.f64 %P0, %P1" : "=w"(r[0]) : "w"(a[0]) );
		__asm__("vsqrt.f64 %P0, %P1" : "=w"(r[1]) : "w"(a[1]) );
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_sqrt1(simd128_neon_t _a)
	{
		double a[2], r[2];
		vst1q_f32((float*)a, _a);
		__asm__("vsqrt.f64 %P0, %P1" : "=w"(r[0]) : "w"(a[0]) );
		r[1] = r[0];
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_rsqrt(simd128_neon_t _a)
	{
		return simd_f64_rsqrt_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_round(simd128_neon_t _a)
	{
		return simd_f64_round_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_ceil(simd128_neon_t _a)
	{
		return simd_f64_ceil_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_floor(simd128_neon_t _a)
	{
		return simd_f64_floor_ni(_a);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2];
		uint64_t r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] == b[0] ? UINT64_MAX : 0;
		r[1] = a[1] == b[1] ? UINT64_MAX : 0;
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpneq(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_f64_cmpneq_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2];
		uint64_t r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] < b[0] ? UINT64_MAX : 0;
		r[1] = a[1] < b[1] ? UINT64_MAX : 0;
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmple(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2];
		uint64_t r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] <= b[0] ? UINT64_MAX : 0;
		r[1] = a[1] <= b[1] ? UINT64_MAX : 0;
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2];
		uint64_t r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] > b[0] ? UINT64_MAX : 0;
		r[1] = a[1] > b[1] ? UINT64_MAX : 0;
		return vld1q_f32((const float*)r);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_cmpge(simd128_neon_t _a, simd128_neon_t _b)
	{
		double a[2], b[2];
		uint64_t r[2];
		vst1q_f32((float*)a, _a);
		vst1q_f32((float*)b, _b);
		r[0] = a[0] >= b[0] ? UINT64_MAX : 0;
		r[1] = a[1] >= b[1] ? UINT64_MAX : 0;
		return vld1q_f32((const float*)r);
	}

#endif // BX_ARCH_64BIT

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int64x2_t a      = vreinterpretq_s64_f32(_a);
		const int64x2_t b      = vreinterpretq_s64_f32(_b);
		const int64x2_t result = vaddq_s64(a, b);
		return vreinterpretq_f32_s64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const int64x2_t a      = vreinterpretq_s64_f32(_a);
		const int64x2_t b      = vreinterpretq_s64_f32(_b);
		const int64x2_t result = vsubq_s64(a, b);
		return vreinterpretq_f32_s64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_add(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint64x2_t a      = vreinterpretq_u64_f32(_a);
		const uint64x2_t b      = vreinterpretq_u64_f32(_b);
		const uint64x2_t result = vaddq_u64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_sub(simd128_neon_t _a, simd128_neon_t _b)
	{
		const uint64x2_t a      = vreinterpretq_u64_f32(_a);
		const uint64x2_t b      = vreinterpretq_u64_f32(_b);
		const uint64x2_t result = vsubq_u64(a, b);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_splat(uint64_t _a)
	{
		const uint64x2_t tmp = vdupq_n_u64(_a);
		return vreinterpretq_f32_u64(tmp);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_sll(simd128_neon_t _a, int _count)
	{
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const int64x2_t  shift  = vdupq_n_s64(_count);
		const uint64x2_t result = vshlq_u64(aa, shift);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_srl(simd128_neon_t _a, int _count)
	{
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const int64x2_t  shift  = vdupq_n_s64(-_count);
		const uint64x2_t result = vshlq_u64(aa, shift);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_neg(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const int64x2_t aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t result = vnegq_s64(aa);
		return vreinterpretq_f32_s64(result);
#else
		return simd_i64_neg_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const uint64x2_t bb     = vreinterpretq_u64_f32(_b);
		const uint64x2_t result = vcltq_u64(aa, bb);
		return vreinterpretq_f32_u64(result);
#else
		return simd_u64_cmplt_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const uint64x2_t bb     = vreinterpretq_u64_f32(_b);
		const uint64x2_t result = vcgtq_u64(aa, bb);
		return vreinterpretq_f32_u64(result);
#else
		return simd_u64_cmpgt_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u64_min_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_sra(simd128_neon_t _a, int _count)
	{
		const int64x2_t aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t shift  = vdupq_n_s64(-_count);
		const int64x2_t result = vshlq_s64(aa, shift);
		return vreinterpretq_f32_s64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_sll(simd128_neon_t _a, simd128_neon_t _count)
	{
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const int64x2_t  count  = vreinterpretq_s64_f32(_count);
		const uint64x2_t result = vshlq_u64(aa, count);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_srl(simd128_neon_t _a, simd128_neon_t _count)
	{
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const int64x2_t  count  = vreinterpretq_s64_f32(_count);
		const int64x2_t  zero   = vdupq_n_s64(0);
		const int64x2_t  cneg   = vsubq_s64(zero, count);
		const uint64x2_t result = vshlq_u64(aa, cneg);
		return vreinterpretq_f32_u64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_x64_sra(simd128_neon_t _a, simd128_neon_t _count)
	{
		const int64x2_t aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t count  = vreinterpretq_s64_f32(_count);
		const int64x2_t zero   = vdupq_n_s64(0);
		const int64x2_t cneg   = vsubq_s64(zero, count);
		const int64x2_t result = vshlq_s64(aa, cneg);
		return vreinterpretq_f32_s64(result);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_abs(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const int64x2_t aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t result = vabsq_s64(aa);
		return vreinterpretq_f32_s64(result);
#else
		return simd_i64_abs_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_cmpeq(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const uint64x2_t aa     = vreinterpretq_u64_f32(_a);
		const uint64x2_t bb     = vreinterpretq_u64_f32(_b);
		const uint64x2_t result = vceqq_u64(aa, bb);
		return vreinterpretq_f32_u64(result);
#else
		return simd_i64_cmpeq_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_cmplt(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const int64x2_t  aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t  bb     = vreinterpretq_s64_f32(_b);
		const uint64x2_t result = vcltq_s64(aa, bb);
		return vreinterpretq_f32_u64(result);
#else
		return simd_i64_cmplt_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_cmpgt(simd128_neon_t _a, simd128_neon_t _b)
	{
#if BX_ARCH_64BIT
		const int64x2_t  aa     = vreinterpretq_s64_f32(_a);
		const int64x2_t  bb     = vreinterpretq_s64_f32(_b);
		const uint64x2_t result = vcgtq_s64(aa, bb);
		return vreinterpretq_f32_u64(result);
#else
		return simd_i64_cmpgt_ni(_a, _b);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_itof(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const int64x2_t   aa     = vreinterpretq_s64_f32(_a);
		const float64x2_t result = vcvtq_f64_s64(aa);
		return vreinterpretq_f32_f64(result);
#else
		return simd_i64_itof_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_ftoi_trunc(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const float64x2_t aa     = vreinterpretq_f64_f32(_a);
		const int64x2_t   result = vcvtq_s64_f64(aa);
		return vreinterpretq_f32_s64(result);
#else
		return simd_f64_ftoi_trunc_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_f64_ftoi_round(simd128_neon_t _a)
	{
#if BX_ARCH_64BIT
		const float64x2_t aa     = vreinterpretq_f64_f32(_a);
		const int64x2_t   result = vcvtnq_s64_f64(aa);
		return vreinterpretq_f32_s64(result);
#else
		return simd_f64_ftoi_round_ni(_a);
#endif // BX_ARCH_64BIT
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_mul(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u64_mul_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_min(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i64_min_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i64_max_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd_i64_clamp_ni(_a, _min, _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_max(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u64_max_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_clamp(simd128_neon_t _a, simd128_neon_t _min, simd128_neon_t _max)
	{
		return simd_u64_clamp_ni(_a, _min, _max);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i64_div_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_i64_mod(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_i64_mod_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_div(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u64_div_ni(_a, _b);
	}

	template<>
	BX_SIMD_FORCE_INLINE simd128_neon_t simd128_u64_mod(simd128_neon_t _a, simd128_neon_t _b)
	{
		return simd_u64_mod_ni(_a, _b);
	}

} // namespace bx
