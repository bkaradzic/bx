/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_SIMD_T_H_HEADER_GUARD
#	error "Must be included from bx/simd_t.h!"
#endif // BX_SIMD_T_H_HEADER_GUARD

namespace bx
{
	// These are used when a platform doesn't have a dedicated instruction.

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_x32_shuf_xAzC_ni(Ty _a, Ty _b)
	{
		const Ty xAyB   = simd128_x32_shuf_xAyB(_a, _b);
		const Ty zCwD   = simd128_x32_shuf_zCwD(_a, _b);
		const Ty result = simd128_x32_shuf_xyAB(xAyB, zCwD);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_x32_shuf_yBwD_ni(Ty _a, Ty _b)
	{
		const Ty xAyB   = simd128_x32_shuf_xAyB(_a, _b);
		const Ty zCwD   = simd128_x32_shuf_zCwD(_a, _b);
		const Ty result = simd128_x32_shuf_zwCD(xAyB, zCwD);
		return result;
	}

	// Without an fma instruction these round twice: the fastest fallback.
	// simd32_f32_madd_ref is the exact software fma when that is what is needed.
	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_madd_ni(Ty _a, Ty _b, Ty _c)
	{
		const Ty prod   = simd_f32_mul(_a, _b);
		const Ty result = simd_f32_add(prod, _c);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_nmsub_ni(Ty _a, Ty _b, Ty _c)
	{
		const Ty prod   = simd_f32_mul(_a, _b);
		const Ty result = simd_f32_sub(_c, prod);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_msub_ni(Ty _a, Ty _b, Ty _c)
	{
		const Ty prod   = simd_f32_mul(_a, _b);
		const Ty result = simd_f32_sub(prod, _c);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE int simd_x32_signbitsmask_ni(Ty _a)
	{
		const Ty tmp0   = simd_x32_srl(_a, 31);

		int32_t  lane[4];
		simd_st(&lane, tmp0);

		return (lane[0] & 1) | ((lane[1] & 1) << 1) | ((lane[2] & 1) << 2) | ((lane[3] & 1) << 3);
	}

	template<typename Ty>
	BX_SIMD_INLINE int simd_x8_signbitsmask_ni(Ty _a)
	{
		float tmp[4];
		simd_st(tmp, _a);
		const uint8_t* bytes = reinterpret_cast<const uint8_t*>(tmp);
		int result = 0;
		for (int ii = 0; ii < 16; ++ii)
		{
			result |= ((bytes[ii] >> 7) << ii);
		}
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE bool simd_x8_signbits_any_ni(Ty _a)
	{
		const int mask = simd_x8_signbitsmask(_a);
		return 0 != mask;
	}

	template<typename Ty>
	BX_SIMD_INLINE int32_t simd_x8_signbits_first_ni(Ty _a)
	{
		const int      mask = simd_x8_signbitsmask(_a);
		const uint32_t none = 32 == sizeof(Ty) ? 0u : 1u << (sizeof(Ty) & 31);
		const simd32_t bits = simd32_splat(uint32_t(mask) | none);
		const simd32_t cnt  = simd32_x32_cnttz(bits);
		return int32_t(cnt.u32);
	}

	template<typename Ty>
	BX_SIMD_INLINE int32_t simd_x8_signbits_last_ni(Ty _a)
	{
		const int      mask = simd_x8_signbitsmask(_a);
		const simd32_t bits = simd32_splat(uint32_t(mask) );
		const simd32_t cnt  = simd32_x32_cntlz(bits);
		return 31 - int32_t(cnt.u32);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_div_nr_ni(Ty _a, Ty _b)
	{
		const Ty oneish  = simd_splat<Ty>(uint32_t(0x3f800001));
		const Ty est     = simd_f32_rcp_est(_b);
		const Ty iter0   = simd_f32_mul(_a, est);
		const Ty tmp1    = simd_f32_nmsub(_b, est, oneish);
		const Ty result  = simd_f32_madd(tmp1, iter0, iter0);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_rcp_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(1.0f);
		const Ty result = simd_f32_div(one, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_neg_ni(Ty _a)
	{
		const Ty zero   = simd_zero<Ty>();
		const Ty result = simd_f32_sub(zero, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_abs_ni(Ty _a)
	{
		const Ty sign   = simd_splat<Ty>(-0.0f);
		const Ty result = simd_andc(_a, sign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_abs_ni(Ty _a)
	{
		const Ty sign   = simd_splat<Ty>(-0.0);
		const Ty result = simd_andc(_a, sign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_andc_ni(Ty _a, Ty _b)
	{
		const Ty nb     = simd_not(_b);
		const Ty result = simd_and(_a, nb);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cmplt_ni(Ty _a, Ty _b)
	{
		const Ty flip   = simd_splat<Ty>(uint32_t(INT32_MIN));
		const Ty af     = simd_xor(_a, flip);
		const Ty bf     = simd_xor(_b, flip);
		const Ty result = simd_i32_cmplt(af, bf);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cmpgt_ni(Ty _a, Ty _b)
	{
		const Ty flip   = simd_splat<Ty>(uint32_t(INT32_MIN));
		const Ty af     = simd_xor(_a, flip);
		const Ty bf     = simd_xor(_b, flip);
		const Ty result = simd_i32_cmpgt(af, bf);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cmplt_ni(Ty _a, Ty _b)
	{
		const Ty diff    = simd_u64_sub(_a, _b);
		const Ty ab_xor  = simd_xor(_a, _b);
		const Ty b_only  = simd_andc(_b, _a);
		const Ty d_same  = simd_andc(diff, ab_xor);
		const Ty borrow  = simd_or(b_only, d_same);
		const Ty msb     = simd_x64_srl(borrow, 63);
		const Ty zero    = simd_zero<Ty>();
		const Ty result  = simd_u64_sub(zero, msb);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cmpgt_ni(Ty _a, Ty _b)
	{
		const Ty result = simd_u64_cmplt(_b, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_madd_ni(Ty _a, Ty _b, Ty _c)
	{
		const Ty mul    = simd_f64_mul(_a, _b);
		const Ty result = simd_f64_add(mul, _c);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_nmsub_ni(Ty _a, Ty _b, Ty _c)
	{
		const Ty mul    = simd_f64_mul(_a, _b);
		const Ty result = simd_f64_sub(_c, mul);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_neg_ni(Ty _a)
	{
		const Ty zero   = simd_zero<Ty>();
		const Ty result = simd_f64_sub(zero, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_lerp_ni(Ty _a, Ty _b, Ty _s)
	{
		const Ty ba     = simd_f64_sub(_b, _a);
		const Ty result = simd_f64_madd(_s, ba, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_rcp_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(1.0);
		const Ty result = simd_f64_div(one, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_rsqrt_ni(Ty _a)
	{
		const Ty sqr    = simd_f64_sqrt(_a);
		const Ty result = simd_f64_rcp(sqr);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_round_ni(Ty _a)
	{
		const Ty signMask = simd_splat<Ty>(-0.0);
		const Ty magic    = simd_splat<Ty>(4503599627370496.0);
		const Ty sign     = simd_and(_a, signMask);
		const Ty absA     = simd_f64_abs(_a);
		const Ty raised   = simd_f64_add(absA, magic);
		const Ty rounded  = simd_f64_sub(raised, magic);
		const Ty withSign = simd_or(rounded, sign);
		const Ty integral = simd_f64_cmple(magic, absA);
		const Ty result   = simd_selb(integral, _a, withSign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_floor_ni(Ty _a)
	{
		const Ty one     = simd_splat<Ty>(1.0);
		const Ty rounded = simd_f64_round_ni(_a);
		const Ty above   = simd_f64_cmpgt(rounded, _a);
		const Ty adjust  = simd_and(above, one);
		const Ty result  = simd_f64_sub(rounded, adjust);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_ceil_ni(Ty _a)
	{
		const Ty na     = simd_f64_neg(_a);
		const Ty floorA = simd_f64_floor_ni(na);
		const Ty result = simd_f64_neg(floorA);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_mul_residual_ni(Ty _c, Ty _a, Ty _b)
	{
		const Ty split    = simd_splat<Ty>(134217729.0);
		const Ty prod     = compilerHideValue(simd_f64_mul(_a, _b) );
		const Ty aSplit   = compilerHideValue(simd_f64_mul(split, _a) );
		const Ty aDiff    = simd_f64_sub(aSplit, _a);
		const Ty aHi      = simd_f64_sub(aSplit, aDiff);
		const Ty aLo      = simd_f64_sub(_a, aHi);
		const Ty bSplit   = compilerHideValue(simd_f64_mul(split, _b) );
		const Ty bDiff    = simd_f64_sub(bSplit, _b);
		const Ty bHi      = simd_f64_sub(bSplit, bDiff);
		const Ty bLo      = simd_f64_sub(_b, bHi);
		const Ty hiHi     = simd_f64_mul(aHi, bHi);
		const Ty hiLo     = simd_f64_mul(aHi, bLo);
		const Ty loHi     = simd_f64_mul(aLo, bHi);
		const Ty loLo     = simd_f64_mul(aLo, bLo);
		const Ty err0     = simd_f64_sub(hiHi, prod);
		const Ty err1     = simd_f64_add(err0, hiLo);
		const Ty err2     = simd_f64_add(err1, loHi);
		const Ty err      = simd_f64_add(err2, loLo);
		const Ty diff     = simd_f64_sub(_c, prod);
		const Ty result   = simd_f64_sub(diff, err);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_sqrt_ni(Ty _a)
	{
		const Ty zero      = simd_zero<Ty>();
		const Ty one       = simd_splat<Ty>(1.0);
		const Ty half      = simd_splat<Ty>(0.5);
		const Ty threeHalf = simd_splat<Ty>(1.5);
		const Ty inf       = simd_splat<Ty>(kDoubleInfinity);
		const Ty nan       = simd_splat<Ty>(bitCast<double>(kDoubleExponentMask | kDoubleMantissaMask) );
		const Ty tiny      = simd_splat<Ty>(0x1p-512);
		const Ty huge      = simd_splat<Ty>(0x1p512);
		const Ty unscaleLo = simd_splat<Ty>(0x1p-256);
		const Ty unscaleHi = simd_splat<Ty>(0x1p256);
		const Ty ulpScale  = simd_splat<Ty>(0x1p-52);
		const Ty predScale = simd_splat<Ty>(1.0 - 0x1p-53);
		const Ty seedBase  = simd_splat<Ty>(bitCast<double>(kDoubleRsqrtSeed) );

		const Ty positive  = simd_f64_cmplt(zero, _a);
		const Ty finite    = simd_f64_cmplt(_a, inf);
		const Ty valid     = simd_and(positive, finite);
		const Ty xx        = simd_selb(valid, _a, one);

		const Ty isTiny    = simd_f64_cmplt(xx, tiny);
		const Ty isHuge    = simd_f64_cmplt(huge, xx);
		const Ty scaleHi   = simd_selb(isHuge, tiny, one);
		const Ty scale     = simd_selb(isTiny, huge, scaleHi);
		const Ty unscaleH  = simd_selb(isHuge, unscaleHi, one);
		const Ty unscale   = simd_selb(isTiny, unscaleLo, unscaleH);
		const Ty xs        = simd_f64_mul(xx, scale);

		const Ty xsHalf    = simd_x32_srl(xs, 1);
		Ty rsq             = simd_u32_sub(seedBase, xsHalf);

		for (uint32_t ii = 0; ii < 4; ++ii)
		{
			const Ty xr     = simd_f64_mul(xs, rsq);
			const Ty xrr    = simd_f64_mul(xr, rsq);
			const Ty halved = simd_f64_mul(half, xrr);
			const Ty corr   = simd_f64_sub(threeHalf, halved);
			rsq             = simd_f64_mul(rsq, corr);
		}

		const Ty approx    = simd_f64_mul(xs, rsq);
		const Ty quot      = simd_f64_div(xs, approx);
		const Ty sum       = simd_f64_add(approx, quot);
		const Ty root      = simd_f64_mul(half, sum);

		const Ty expBits   = simd_and(root, inf);
		const Ty ulp       = simd_f64_mul(expBits, ulpScale);
		const Ty succ      = simd_f64_add(root, ulp);
		const Ty pred      = simd_f64_mul(root, predScale);
		const Ty resUp     = simd_f64_mul_residual_ni(xs, root, succ);
		const Ty resDown   = simd_f64_mul_residual_ni(xs, root, pred);
		const Ty up        = simd_f64_cmplt(zero, resUp);
		const Ty down      = simd_f64_cmple(resDown, zero);
		const Ty rootUp    = simd_selb(up, succ, root);
		const Ty rounded   = simd_selb(down, pred, rootUp);
		const Ty unscaled  = simd_f64_mul(rounded, unscale);

		const Ty negative  = simd_f64_cmplt(_a, zero);
		const Ty special   = simd_selb(negative, nan, _a);
		const Ty result    = simd_selb(valid, unscaled, special);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty tmp0   = simd_f64_cmpeq(_a, _b);
		const Ty result = simd_not(tmp0);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_min_ni(Ty _a, Ty _b)
	{
		const Ty mask   = simd_f32_cmplt(_a, _b);
		const Ty result = simd_selb(mask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_max_ni(Ty _a, Ty _b)
	{
		const Ty mask   = simd_f32_cmpgt(_a, _b);
		const Ty result = simd_selb(mask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_clamp_ni(Ty _a, Ty _min, Ty _max)
	{
		const Ty tmp    = simd_f32_min(_a, _max);
		const Ty result = simd_f32_max(tmp, _min);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_lerp_ni(Ty _a, Ty _b, Ty _s)
	{
		const Ty ba     = simd_f32_sub(_b, _a);
		const Ty result = simd_f32_madd(_s, ba, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sqrt_nr_ni(Ty _a)
	{
		const Ty half   = simd_splat<Ty>(0.5f);
		const Ty one    = simd_splat<Ty>(1.0f);
		const Ty tmp0   = simd_f32_rsqrt_est(_a);
		const Ty tmp1   = simd_f32_mul(tmp0, _a);
		const Ty tmp2   = simd_f32_mul(tmp1, half);
		const Ty tmp3   = simd_f32_nmsub(tmp0, tmp1, one);
		const Ty result = simd_f32_madd(tmp3, tmp2, tmp1);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sqrt_nr1_ni(Ty _a)
	{
		const Ty half = simd_splat<Ty>(0.5f);

		Ty result = _a;
		for (uint32_t ii = 0; ii < 11; ++ii)
		{
			const Ty tmp1 = simd_f32_div(_a, result);
			const Ty tmp2 = simd_f32_add(tmp1, result);
			result        = simd_f32_mul(tmp2, half);
		}

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_rsqrt_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(1.0f);
		const Ty sqr    = simd_f32_sqrt(_a);
		const Ty result = simd_f32_div(one, sqr);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_rsqrt_nr_ni(Ty _a)
	{
		const Ty rsqrt           = simd_f32_rsqrt_est(_a);
		const Ty iter0           = simd_f32_mul(_a, rsqrt);
		const Ty iter1           = simd_f32_mul(iter0, rsqrt);
		const Ty half            = simd_splat<Ty>(0.5f);
		const Ty half_rsqrt      = simd_f32_mul(half, rsqrt);
		const Ty three           = simd_splat<Ty>(3.0f);
		const Ty three_sub_iter1 = simd_f32_sub(three, iter1);
		const Ty result          = simd_f32_mul(half_rsqrt, three_sub_iter1);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_rsqrt_carmack_ni(Ty _a)
	{
		const Ty half    = simd_splat<Ty>(0.5f);
		const Ty ah      = simd_f32_mul(half, _a);
		const Ty ashift  = simd_x32_sra(_a, 1);
		const Ty magic   = simd_splat<Ty>(uint32_t(0x5f3759df));
		const Ty msuba   = simd_i32_sub(magic, ashift);
		const Ty msubasq = simd_f32_mul(msuba, msuba);
		const Ty tmp0    = simd_splat<Ty>(1.5f);
		const Ty tmp1    = simd_f32_mul(ah, msubasq);
		const Ty tmp2    = simd_f32_sub(tmp0, tmp1);
		const Ty result  = simd_f32_mul(msuba, tmp2);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty tmp0   = simd_f32_cmpeq(_a, _b);
		const Ty result = simd_not(tmp0);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_min_ni(Ty _a, Ty _b)
	{
		const Ty mask   = simd_i32_cmplt(_a, _b);
		const Ty result = simd_selb(mask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_max_ni(Ty _a, Ty _b)
	{
		const Ty mask   = simd_i32_cmpgt(_a, _b);
		const Ty result = simd_selb(mask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_neg_ni(Ty _a)
	{
		const Ty zero   = simd_zero<Ty>();
		const Ty result = simd_i32_sub(zero, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_abs_ni(Ty _a)
	{
		const Ty neg    = simd_i32_neg(_a);
		const Ty result = simd_i32_max(_a, neg);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_selb_ni(Ty _mask, Ty _a, Ty _b)
	{
		const Ty sel_a  = simd_and(_a, _mask);
		const Ty sel_b  = simd_andc(_b, _mask);
		const Ty result = simd_or(sel_a, sel_b);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_sels_ni(Ty _test, Ty _a, Ty _b)
	{
		const Ty mask   = simd_x32_sra(_test, 31);
		const Ty result = simd_selb(mask, _a, _b);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_not_ni(Ty _a)
	{
		const Ty mffff  = simd_splat<Ty>(UINT32_MAX);
		const Ty result = simd_xor(_a, mffff);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_orc_ni(Ty _a, Ty _b)
	{
		const Ty nb     = simd_not(_b);
		const Ty result = simd_or(_a, nb);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_orx_ni(Ty _a)
	{
		const Ty zwxy   = simd128_x32_swiz_zwxy(_a);
		const Ty tmp0   = simd_or(_a, zwxy);
		const Ty tmp1   = simd128_x32_swiz_yyyy(tmp0);
		const Ty tmp2   = simd_or(tmp0, tmp1);
		const Ty mf000  = simd128_ld<Ty>(UINT32_MAX, 0u, 0u, 0u);
		const Ty result = simd_and(tmp2, mf000);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_f32_dot3_ni(Ty _a, Ty _b)
	{
		const Ty xyzw   = simd_f32_mul(_a, _b);
		const Ty xxxx   = simd128_x32_swiz_xxxx(xyzw);
		const Ty yyyy   = simd128_x32_swiz_yyyy(xyzw);
		const Ty zzzz   = simd128_x32_swiz_zzzz(xyzw);
		const Ty tmp1   = simd_f32_add(xxxx, yyyy);
		const Ty result = simd_f32_add(tmp1, zzzz);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_f32_dot_ni(Ty _a, Ty _b)
	{
		const Ty xyzw   = simd_f32_mul(_a, _b);
		const Ty zwxy   = simd128_x32_swiz_zwxy(xyzw);
		const Ty tmp0   = simd_f32_add(xyzw, zwxy);
		const Ty yxwz   = simd128_x32_swiz_yxwz(tmp0);
		const Ty result = simd_f32_add(tmp0, yxwz);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_f32_cross3_ni(Ty _a, Ty _b)
	{
		// a.yzx * b.zxy - a.zxy * b.yzx
		const Ty a_yzxw = simd128_x32_swiz_yzxw(_a);
		const Ty b_zxyw = simd128_x32_swiz_zxyw(_b);
		const Ty a_zxyw = simd128_x32_swiz_zxyw(_a);
		const Ty b_yzxw = simd128_x32_swiz_yzxw(_b);
		const Ty tmp0   = simd_f32_mul(a_yzxw, b_zxyw);
		const Ty tmp1   = simd_f32_mul(a_zxyw, b_yzxw);
		const Ty result = simd_f32_sub(tmp0, tmp1);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd128_f32_normalize3_ni(Ty _a)
	{
		const Ty dot    = simd128_f32_dot3(_a, _a);
		const Ty invLen = simd_f32_rsqrt(dot);
		const Ty result = simd_f32_mul(_a, invLen);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_ceil_ni(Ty _a)
	{
		const Ty tmp       = simd_f32_ftoi_trunc(_a);
		const Ty tmp0      = simd_i32_itof(tmp);
		const Ty mask      = simd_f32_cmplt(tmp0, _a);
		const Ty one       = simd_splat<Ty>(1.0f);
		const Ty tmp1      = simd_and(one, mask);
		const Ty up        = simd_f32_add(tmp0, tmp1);
		const Ty absmask   = simd_splat<Ty>(uint32_t(~kFloatSignMask) );
		const Ty bigLimit  = simd_splat<Ty>(uint32_t(0x4affffff) );
		const Ty magnitude = simd_and(_a, absmask);
		const Ty bigMask   = simd_u32_cmpgt(magnitude, bigLimit);
		const Ty rounded   = simd_selb(bigMask, _a, up);
		// float->int->float drops the sign of zero; ceil(-0.5) is -0.0.
		const Ty signmask  = simd_splat<Ty>(kFloatSignMask);
		const Ty sign      = simd_and(_a, signmask);
		const Ty result    = simd_or(rounded, sign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_floor_ni(Ty _a)
	{
		const Ty tmp       = simd_f32_ftoi_trunc(_a);
		const Ty tmp0      = simd_i32_itof(tmp);
		const Ty mask      = simd_f32_cmpgt(tmp0, _a);
		const Ty one       = simd_splat<Ty>(1.0f);
		const Ty tmp1      = simd_and(one, mask);
		const Ty down      = simd_f32_sub(tmp0, tmp1);
		const Ty absmask   = simd_splat<Ty>(uint32_t(~kFloatSignMask) );
		const Ty bigLimit  = simd_splat<Ty>(uint32_t(0x4affffff) );
		const Ty magnitude = simd_and(_a, absmask);
		const Ty bigMask   = simd_u32_cmpgt(magnitude, bigLimit);
		const Ty rounded   = simd_selb(bigMask, _a, down);
		const Ty signmask  = simd_splat<Ty>(kFloatSignMask);
		const Ty sign      = simd_and(_a, signmask);
		const Ty result    = simd_or(rounded, sign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_round_ni(Ty _a)
	{
		const Ty half     = simd_splat<Ty>(0.5f);
		const Ty one      = simd_splat<Ty>(1.0f);
		const Ty ione     = simd_splat<Ty>(uint32_t(1) );
		const Ty signmask = simd_splat<Ty>(kFloatSignMask);
		const Ty fl       = simd_f32_floor(_a);
		const Ty fr       = simd_f32_sub(_a, fl);
		const Ty gtMask   = simd_f32_cmpgt(fr, half);
		const Ty eqMask   = simd_f32_cmpeq(fr, half);
		const Ty ifl      = simd_f32_ftoi_trunc(fl);
		const Ty lsb      = simd_and(ifl, ione);
		const Ty oddMask  = simd_i32_cmpeq(lsb, ione);
		const Ty tieUp    = simd_and(eqMask, oddMask);
		const Ty upMask   = simd_or(gtMask, tieUp);
		const Ty up       = simd_and(upMask, one);
		const Ty rd       = simd_f32_add(fl, up);
		const Ty asign    = simd_and(_a, signmask);
		const Ty result   = simd_or(rd, asign); // rd is 0 or has _a's sign
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_ldexp_ni(Ty _a, Ty _b)
	{
		constexpr int32_t kMinStep = 1 - int32_t(kFloatExponentBias);
		constexpr int32_t kMaxStep =     int32_t(kFloatExponentBias);
		constexpr int32_t kLimit   = 2*int32_t(kFloatExponentBias) + int32_t(kFloatMantissaNumBits) + 2;

		const Ty minStep  = simd_splat<Ty>(uint32_t(kMinStep) );
		const Ty maxStep  = simd_splat<Ty>(uint32_t(kMaxStep) );
		const Ty limitHi  = simd_splat<Ty>(uint32_t(kLimit) );
		const Ty limitLo  = simd_splat<Ty>(uint32_t(-kLimit) );
		const Ty bias     = simd_splat<Ty>(uint32_t(kFloatExponentBias) );

		const Ty totalLo  = simd_i32_max(_b, limitLo);
		const Ty total    = simd_i32_min(totalLo, limitHi);

		const Ty step0Lo  = simd_i32_max(total, minStep);
		const Ty step0    = simd_i32_min(step0Lo, maxStep);
		const Ty rest0    = simd_i32_sub(total, step0);

		const Ty step1Lo  = simd_i32_max(rest0, minStep);
		const Ty step1    = simd_i32_min(step1Lo, maxStep);
		const Ty rest1    = simd_i32_sub(rest0, step1);

		const Ty step2Lo  = simd_i32_max(rest1, minStep);
		const Ty step2    = simd_i32_min(step2Lo, maxStep);

		const Ty exp0     = simd_i32_add(step0, bias);
		const Ty exp1     = simd_i32_add(step1, bias);
		const Ty exp2     = simd_i32_add(step2, bias);

		const Ty scale0   = simd_x32_sll(exp0, kFloatExponentBitShift);
		const Ty scale1   = simd_x32_sll(exp1, kFloatExponentBitShift);
		const Ty scale2   = simd_x32_sll(exp2, kFloatExponentBitShift);

		const Ty tmp0     = simd_f32_mul(_a, scale0);
		const Ty tmp1     = simd_f32_mul(tmp0, scale1);
		const Ty result   = simd_f32_mul(tmp1, scale2);

		return result;
	}

BX_FP_PRECISE_BEGIN()

	/// cos(_a) for _bias 0, sin(_a) for _bias 3, matching bx::sinCosPiHalf.
	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sincos_pi_half_ni(Ty _a, uint32_t _bias)
	{
		const Ty two_over_pi = simd_splat<Ty>(2.0f * kInvPi);
		const Ty pi_half     = simd_splat<Ty>(kPiHalf);
		const Ty scaled      = simd_f32_mul(_a, two_over_pi);
		const Ty real        = simd_f32_floor(scaled);
		const Ty tmp_rp      = compilerHideValue(simd_f32_mul(real, pi_half) );
		const Ty xx          = simd_f32_sub(_a, tmp_rp);
		const Ty ireal       = simd_f32_ftoi_trunc(real);
		const Ty ibias       = simd_splat<Ty>(_bias);
		const Ty ibiased     = simd_i32_add(ireal, ibias);
		const Ty three       = simd_splat<Ty>(uint32_t(3) );
		const Ty ibits       = simd_and(ibiased, three);
		const Ty ione        = simd_splat<Ty>(uint32_t(1) );
		const Ty izero       = simd_zero<Ty>();
		const Ty bit0        = simd_and(ibits, ione);
		const Ty evenMask    = simd_i32_cmpeq(bit0, izero);
		const Ty sinC2       = simd_splat<Ty>(-0.16666667163372039794921875f);
		const Ty sinC4       = simd_splat<Ty>( 8.333347737789154052734375e-3f);
		const Ty sinC6       = simd_splat<Ty>(-1.9842604524455964565277099609375e-4f);
		const Ty sinC8       = simd_splat<Ty>( 2.760012648650445044040679931640625e-6f);
		const Ty sinC10      = simd_splat<Ty>(-2.50293279435709337121807038784027099609375e-8f);
		const Ty cosC2       = simd_splat<Ty>(-0.5f);
		const Ty cosC4       = simd_splat<Ty>( 4.166664183139801025390625e-2f);
		const Ty cosC6       = simd_splat<Ty>(-1.388833043165504932403564453125e-3f);
		const Ty cosC8       = simd_splat<Ty>( 2.47562347794882953166961669921875e-5f);
		const Ty cosC10      = simd_splat<Ty>(-2.59630184018533327616751194000244140625e-7f);
		const Ty one         = simd_splat<Ty>(1.0f);
		const Ty c0          = simd_selb(evenMask, one, xx);
		const Ty c2          = simd_selb(evenMask, cosC2,  sinC2);
		const Ty c4          = simd_selb(evenMask, cosC4,  sinC4);
		const Ty c6          = simd_selb(evenMask, cosC6,  sinC6);
		const Ty c8          = simd_selb(evenMask, cosC8,  sinC8);
		const Ty c10         = simd_selb(evenMask, cosC10, sinC10);
		const Ty xsq         = simd_f32_mul(xx, xx);
		const Ty tmp0        = simd_f32_madd(c10,  xsq, c8);
		const Ty tmp1        = simd_f32_madd(tmp0, xsq, c6);
		const Ty tmp2        = simd_f32_madd(tmp1, xsq, c4);
		const Ty tmp3        = simd_f32_madd(tmp2, xsq, c2);
		const Ty tmp4        = simd_f32_madd(tmp3, xsq, one);
		const Ty poly        = simd_f32_mul(tmp4, c0);
		const Ty ibits1      = simd_x32_srl(ibits, 1);
		const Ty bit1        = simd_and(ibits1, ione);
		const Ty negmask     = simd_xor(bit0, bit1);
		const Ty negbits     = simd_x32_sll(negmask, 31);
		const Ty result      = simd_xor(poly, negbits);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_cos_ni(Ty _a)
	{
		return simd_f32_sincos_pi_half_ni(_a, 0);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sin_ni(Ty _a)
	{
		return simd_f32_sincos_pi_half_ni(_a, 3);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_trunc_ni(Ty _a)
	{
		const Ty zero    = simd_zero<Ty>();
		const Ty negMask = simd_f32_cmplt(_a, zero);
		const Ty up      = simd_f32_ceil(_a);
		const Ty down    = simd_f32_floor(_a);
		const Ty result  = simd_selb(negMask, up, down);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_fract_ni(Ty _a)
	{
		const Ty whole  = simd_f32_trunc(_a);
		const Ty result = simd_f32_sub(_a, whole);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sign_ni(Ty _a)
	{
		const Ty zero    = simd_zero<Ty>();
		const Ty one     = simd_splat<Ty>(1.0f);
		const Ty posMask = simd_f32_cmpgt(_a, zero);
		const Ty negMask = simd_f32_cmplt(_a, zero);
		const Ty pos     = simd_and(posMask, one);
		const Ty neg     = simd_and(negMask, one);
		const Ty result  = simd_f32_sub(pos, neg);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_step_ni(Ty _edge, Ty _a)
	{
		const Ty one    = simd_splat<Ty>(1.0f);
		const Ty ltMask = simd_f32_cmplt(_a, _edge);
		const Ty result = simd_andc(one, ltMask);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_smoothstep_ni(Ty _a)
	{
		const Ty two    = simd_splat<Ty>(2.0f);
		const Ty three  = simd_splat<Ty>(3.0f);
		const Ty sq     = simd_f32_mul(_a, _a);
		const Ty twoA   = simd_f32_mul(two, _a);
		const Ty tmp0   = simd_f32_sub(three, twoA);
		const Ty result = simd_f32_mul(sq, tmp0);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_mod_ni(Ty _a, Ty _b)
	{
		const Ty quotient = simd_f32_div(_a, _b);
		const Ty whole    = simd_f32_floor(quotient);
		const Ty result   = simd_f32_nmsub(_b, whole, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_tan_ni(Ty _a)
	{
		const Ty sine   = simd_f32_sin(_a);
		const Ty cosine = simd_f32_cos(_a);
		const Ty result = simd_f32_div(sine, cosine);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_acos_ni(Ty _a)
	{
		const Ty acosC0  = simd_splat<Ty>( 1.5707288f);
		const Ty acosC1  = simd_splat<Ty>(-0.2121144f);
		const Ty acosC2  = simd_splat<Ty>( 0.0742610f);
		const Ty acosC3  = simd_splat<Ty>(-0.0187293f);
		const Ty zero    = simd_zero<Ty>();
		const Ty one     = simd_splat<Ty>(1.0f);
		const Ty two     = simd_splat<Ty>(2.0f);
		const Ty pi      = simd_splat<Ty>(kPi);
		const Ty absa    = simd_f32_abs(_a);
		const Ty tmp0    = simd_f32_madd(acosC3, absa, acosC2);
		const Ty tmp1    = simd_f32_madd(tmp0,   absa, acosC1);
		const Ty tmp2    = simd_f32_madd(tmp1,   absa, acosC0);
		const Ty rest    = simd_f32_sub(one, absa);
		const Ty root    = simd_f32_sqrt(rest);
		const Ty tmp3    = compilerHideValue(simd_f32_mul(tmp2, root) );
		const Ty negMask = simd_f32_cmplt(_a, zero);
		const Ty negate  = simd_and(negMask, one);
		const Ty twoNeg  = simd_f32_mul(two, negate);
		const Ty tmp3n   = simd_f32_mul(twoNeg, tmp3);
		const Ty tmp4    = simd_f32_sub(tmp3, tmp3n);
		const Ty negPi   = simd_f32_mul(negate, pi);
		const Ty result  = simd_f32_add(negPi, tmp4);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_asin_ni(Ty _a)
	{
		const Ty pi_half = simd_splat<Ty>(kPiHalf);
		const Ty ac      = simd_f32_acos(_a);
		const Ty result  = simd_f32_sub(pi_half, ac);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_atan2_ni(Ty _y, Ty _x)
	{
		const Ty atan2C0   = simd_splat<Ty>(-0.013480470f);
		const Ty atan2C1   = simd_splat<Ty>( 0.057477314f);
		const Ty atan2C2   = simd_splat<Ty>(-0.121239071f);
		const Ty atan2C3   = simd_splat<Ty>( 0.195635925f);
		const Ty atan2C4   = simd_splat<Ty>(-0.332994597f);
		const Ty atan2C5   = simd_splat<Ty>( 0.999995630f);
		const Ty zero      = simd_zero<Ty>();
		const Ty signmask  = simd_splat<Ty>(kFloatSignMask);
		const Ty pi        = simd_splat<Ty>(kPi);
		const Ty pi_half   = simd_splat<Ty>(kPiHalf);
		const Ty ax        = simd_f32_abs(_x);
		const Ty ay        = simd_f32_abs(_y);
		const Ty maxaxy    = simd_f32_max(ax, ay);
		const Ty minaxy    = simd_f32_min(ax, ay);
		const Ty zeroMask  = simd_f32_cmpeq(maxaxy, zero);
		const Ty ysign     = simd_and(_y, signmask);
		const Ty mxy       = simd_f32_div(minaxy, maxaxy);
		const Ty mxysq     = simd_f32_mul(mxy, mxy);
		const Ty tmp0      = simd_f32_madd(atan2C0, mxysq, atan2C1);
		const Ty tmp1      = simd_f32_madd(tmp0,    mxysq, atan2C2);
		const Ty tmp2      = simd_f32_madd(tmp1,    mxysq, atan2C3);
		const Ty tmp3      = simd_f32_madd(tmp2,    mxysq, atan2C4);
		const Ty tmp4      = simd_f32_madd(tmp3,    mxysq, atan2C5);
		const Ty tmp5      = compilerHideValue(simd_f32_mul(tmp4, mxy) );
		const Ty gtMask    = simd_f32_cmpgt(ay, ax);
		const Ty fromHalf  = simd_f32_sub(pi_half, tmp5);
		const Ty tmp6      = simd_selb(gtMask, fromHalf, tmp5);
		const Ty xNegMask  = simd_f32_cmplt(_x, zero);
		const Ty fromPi    = simd_f32_sub(pi, tmp6);
		const Ty tmp7      = simd_selb(xNegMask, fromPi, tmp6);
		const Ty signed_   = simd_or(tmp7, ysign);
		const Ty result    = simd_selb(zeroMask, ysign, signed_);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_atan_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(1.0f);
		const Ty result = simd_f32_atan2(_a, one);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_sinh_ni(Ty _a)
	{
		const Ty half      = simd_splat<Ty>(0.5f);
		const Ty one       = simd_splat<Ty>(1.0f);
		const Ty tiny      = simd_splat<Ty>(0.0625f);
		const Ty big       = simd_splat<Ty>(9.0f);
		const Ty noFit     = simd_splat<Ty>(88.0f);
		const Ty kC3       = simd_splat<Ty>(1.0f/6.0f);
		const Ty kC5       = simd_splat<Ty>(1.0f/120.0f);
		const Ty kC7       = simd_splat<Ty>(1.0f/5040.0f);
		const Ty signmask  = simd_splat<Ty>(uint32_t(kFloatSignMask) );

		const Ty absA      = simd_f32_abs(_a);
		const Ty nabsA     = simd_f32_neg(absA);

		const Ty zz        = simd_f32_mul(absA, absA);
		const Ty inn0      = simd_f32_madd(zz, kC7, kC5);
		const Ty inn1      = simd_f32_madd(zz, inn0, kC3);
		const Ty poly      = simd_f32_madd(zz, inn1, one);
		const Ty magSmall  = simd_f32_mul(absA, poly);

		const Ty ep        = simd_f32_exp(absA);
		const Ty en        = simd_f32_exp(nabsA);
		const Ty diff      = simd_f32_sub(ep, en);
		const Ty magMid    = simd_f32_mul(half, diff);

		const Ty magBig    = simd_f32_mul(half, ep);

		constexpr int32_t  kShift = 235;
		constexpr uint32_t kBits  = uint32_t(int32_t(kFloatExponentBias) + kShift/2) << kFloatExponentBitShift;

		const Ty kKLn2     = simd_splat<Ty>(1.62889587431602213e+02f);
		const Ty kScale    = simd_splat<Ty>(kBits);
		const Ty reduced   = simd_f32_sub(absA, kKLn2);
		const Ty ee        = simd_f32_exp(reduced);
		const Ty once      = simd_f32_mul(ee, kScale);
		const Ty magNoFit  = simd_f32_mul(once, kScale);

		const Ty tinyMask  = simd_f32_cmplt(absA, tiny);
		const Ty bigMask   = simd_f32_cmplt(absA, big);
		const Ty noFitMask = simd_f32_cmplt(absA, noFit);
		const Ty mag0      = simd_selb(noFitMask, magBig, magNoFit);
		const Ty mag1      = simd_selb(bigMask, magMid, mag0);
		const Ty magnitude = simd_selb(tinyMask, magSmall, mag1);

		const Ty sign      = simd_and(_a, signmask);
		const Ty result    = simd_or(magnitude, sign);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_cosh_ni(Ty _a)
	{
		const Ty half   = simd_splat<Ty>(0.5f);
		const Ty na     = simd_f32_neg(_a);
		const Ty ea     = simd_f32_exp(_a);
		const Ty ena    = simd_f32_exp(na);
		const Ty sum    = simd_f32_add(ea, ena);
		const Ty result = simd_f32_mul(half, sum);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_tanh_ni(Ty _a)
	{
		const Ty one       = simd_splat<Ty>(1.0f);
		const Ty two       = simd_splat<Ty>(2.0f);
		const Ty tiny      = simd_splat<Ty>(0.0625f);
		const Ty large     = simd_splat<Ty>(10.0f);
		const Ty kC3       = simd_splat<Ty>( -1.0f/3.0f);
		const Ty kC5       = simd_splat<Ty>(  2.0f/15.0f);
		const Ty kC7       = simd_splat<Ty>(-17.0f/315.0f);
		const Ty signmask  = simd_splat<Ty>(uint32_t(kFloatSignMask) );

		const Ty absA      = simd_f32_abs(_a);
		const Ty zz        = simd_f32_mul(absA, absA);
		const Ty inn0      = simd_f32_madd(zz, kC7, kC5);
		const Ty inn1      = simd_f32_madd(zz, inn0, kC3);
		const Ty poly      = simd_f32_madd(zz, inn1, one);
		const Ty magSmall  = simd_f32_mul(absA, poly);

		const Ty twoA      = simd_f32_mul(two, absA);
		const Ty ee        = simd_f32_exp(twoA);
		const Ty num       = simd_f32_sub(ee, one);
		const Ty den       = simd_f32_add(ee, one);
		const Ty magMid    = simd_f32_div(num, den);

		const Ty tinyMask  = simd_f32_cmplt(absA, tiny);
		const Ty largeMask = simd_f32_cmplt(absA, large);
		const Ty mag0      = simd_selb(largeMask, magMid, one);
		const Ty magnitude = simd_selb(tinyMask, magSmall, mag0);

		const Ty sign      = simd_and(_a, signmask);
		const Ty signed0   = simd_or(magnitude, sign);

		const Ty self_eq   = simd_f32_cmpeq(_a, _a);
		const Ty nan_mask  = simd_not(self_eq);
		const Ty result    = simd_selb(nan_mask, _a, signed0);

		return result;
	}
	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_log_ni(Ty _a)
	{
		const Ty zero       = simd_zero<Ty>();
		const Ty one        = simd_splat<Ty>(1.0f);
		const Ty nanmask    = simd_f32_cmpneq(_a, _a);
		const Ty negmask    = simd_f32_cmplt(_a, zero);
		const Ty zeromask   = simd_f32_cmpeq(_a, zero);
		const Ty pos_inf    = simd_splat<Ty>(uint32_t(kFloatExponentMask) );
		const Ty infmask    = simd_f32_cmpeq(_a, pos_inf);
		const Ty nan_val    = simd_splat<Ty>(uint32_t(kFloatSignMask | kFloatExponentMask | kFloatMantissaMask) );
		const Ty neg_inf    = simd_splat<Ty>(uint32_t(kFloatSignMask | kFloatExponentMask) );
		const Ty expmask_c  = simd_splat<Ty>(kFloatExponentMask);
		const Ty mantmask_c = simd_splat<Ty>(kFloatMantissaMask);
		const Ty exp_half   = simd_splat<Ty>(uint32_t(0x3f000000) );
		const Ty bias_126   = simd_splat<Ty>(uint32_t(kFloatExponentBias - 1) );

		constexpr int32_t  kSubnormalShift = int32_t(kFloatMantissaNumBits) + 2;
		constexpr uint32_t kSubnormalExp   = uint32_t(int32_t(kFloatExponentBias) + kSubnormalShift);
		constexpr uint32_t kSubnormalBits  = kSubnormalExp << kFloatExponentBitShift;

		const Ty smallest   = simd_splat<Ty>(uint32_t(uint32_t(1) << kFloatExponentBitShift) );
		const Ty magnitude  = simd_and(_a, simd_splat<Ty>(uint32_t(~kFloatSignMask) ) );
		const Ty submask    = simd_i32_cmplt(magnitude, smallest);
		const Ty subscale   = simd_splat<Ty>(kSubnormalBits);
		const Ty subscaled  = simd_f32_mul(_a, subscale);
		const Ty value      = simd_selb(submask, subscaled, _a);
		const Ty subshift   = simd_splat<Ty>(uint32_t(kSubnormalShift) );
		const Ty subadj     = simd_and(submask, subshift);

		const Ty aexp       = simd_and(value, expmask_c);
		const Ty rawexp     = simd_x32_srl(aexp, kFloatExponentBitShift);
		const Ty exp_n      = simd_i32_sub(rawexp, bias_126);
		const Ty exp_i0     = simd_i32_sub(exp_n, subadj);
		const Ty mant       = simd_and(value, mantmask_c);
		const Ty ff0        = simd_or(mant, exp_half);
		const Ty sqrt2_half = simd_splat<Ty>(7.07106781186547524401e-01f);
		const Ty adj_mask   = simd_f32_cmplt(ff0, sqrt2_half);
		const Ty two        = simd_splat<Ty>(2.0f);
		const Ty ff_dbl     = simd_f32_add(ff0, ff0);
		const Ty ff1        = simd_selb(adj_mask, ff_dbl, ff0);
		const Ty ione       = simd_splat<Ty>(uint32_t(1) );
		const Ty adj_one    = simd_and(adj_mask, ione);
		const Ty exp_i      = simd_i32_sub(exp_i0, adj_one);
		const Ty kC0        = simd_splat<Ty>(6.666666666666735130e-01f);
		const Ty kC1        = simd_splat<Ty>(3.999999999940941908e-01f);
		const Ty kC2        = simd_splat<Ty>(2.857142874366239149e-01f);
		const Ty kC3        = simd_splat<Ty>(2.222219843214978396e-01f);
		const Ty kC4        = simd_splat<Ty>(1.818357216161805012e-01f);
		const Ty kC5        = simd_splat<Ty>(1.531383769920937332e-01f);
		const Ty kC6        = simd_splat<Ty>(1.479819860511658591e-01f);
		const Ty log2lo     = simd_splat<Ty>(kFloatLn2Lo);
		const Ty lognat2    = simd_splat<Ty>(kFloatLn2Hi);
		const Ty half       = simd_splat<Ty>(0.5f);
		const Ty ff         = simd_f32_sub(ff1, one);
		const Ty kk         = simd_i32_itof(exp_i);
		const Ty hi         = simd_f32_mul(kk, lognat2);
		const Ty lo         = compilerHideValue(simd_f32_mul(kk, log2lo) );
		const Ty tpf        = simd_f32_add(two, ff);
		const Ty ss         = simd_f32_div(ff, tpf);
		const Ty s2         = simd_f32_mul(ss, ss);
		const Ty s4         = simd_f32_mul(s2, s2);
		const Ty pe0        = simd_f32_madd(kC6, s4, kC4);
		const Ty pe1        = simd_f32_madd(pe0, s4, kC2);
		const Ty pe2        = simd_f32_madd(pe1, s4, kC0);
		const Ty t1         = compilerHideValue(simd_f32_mul(s2, pe2) );
		const Ty po0        = simd_f32_madd(kC5, s4, kC3);
		const Ty po1        = simd_f32_madd(po0, s4, kC1);
		const Ty t2         = compilerHideValue(simd_f32_mul(s4, po1) );
		const Ty t12        = simd_f32_add(t1, t2);
		const Ty ffsq       = simd_f32_mul(ff, ff);
		const Ty hfsq       = simd_f32_mul(half, ffsq);
		const Ty ht12       = simd_f32_add(hfsq, t12);
		const Ty ss_ht      = compilerHideValue(simd_f32_mul(ss, ht12) );
		const Ty shtlo      = simd_f32_add(ss_ht, lo);
		const Ty inner      = simd_f32_sub(hfsq, shtlo);
		const Ty inff       = simd_f32_sub(inner, ff);
		const Ty raw        = simd_f32_sub(hi, inff);
		const Ty rz         = simd_selb(zeromask, neg_inf, raw);
		const Ty ri         = simd_selb(infmask, _a, rz);
		const Ty rn         = simd_selb(negmask, nan_val, ri);
		const Ty result     = simd_selb(nanmask, _a, rn);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_exp_ni(Ty _a)
	{
		const Ty aa          = compilerHideValue(_a);
		const Ty zero        = simd_zero<Ty>();
		const Ty one         = simd_splat<Ty>(1.0f);
		const Ty two         = simd_splat<Ty>(2.0f);
		const Ty inf         = simd_splat<Ty>(uint32_t(kFloatExponentMask) );
		const Ty near_zero   = simd_splat<Ty>(kNearZero);
		const Ty absa        = simd_f32_abs(_a);
		const Ty near_mask   = simd_f32_cmple(absa, near_zero);
		const Ty near_result = simd_f32_add(_a, one);
		const Ty overflow    = simd_splat<Ty>(  88.7228394f);
		const Ty underflow   = simd_splat<Ty>(-103.972084f);
		const Ty over_mask    = simd_f32_cmpgt(_a, overflow);
		const Ty under_mask   = simd_f32_cmplt(_a, underflow);
		const Ty self_eq      = simd_f32_cmpeq(_a, _a);
		const Ty nan_mask     = simd_not(self_eq);
		const Ty kC0         = simd_splat<Ty>( 1.66666666666666019037e-01f);
		const Ty kC1         = simd_splat<Ty>(-2.77777777770155933842e-03f);
		const Ty kC2         = simd_splat<Ty>( 6.61375632143793436117e-05f);
		const Ty kC3         = simd_splat<Ty>(-1.65339022054652515390e-06f);
		const Ty kC4         = simd_splat<Ty>( 4.13813679705723846039e-08f);
		const Ty ln2Hi       = simd_splat<Ty>(6.9314575195e-01f);
		const Ty ln2Lo       = simd_splat<Ty>(1.4286067653e-06f);
		const Ty invlognat2  = simd_splat<Ty>(kInvLogNat2);
		const Ty amul        = simd_f32_mul(_a, invlognat2);
		const Ty kk          = simd_f32_round(amul);
		const Ty kkln        = simd_f32_mul(kk, ln2Hi);
		const Ty hi          = simd_f32_sub(aa, kkln);
		const Ty lo          = compilerHideValue(simd_f32_mul(kk, ln2Lo) );
		const Ty hml         = simd_f32_sub(hi, lo);
		const Ty hmlsq       = simd_f32_mul(hml, hml);
		const Ty tmp0        = simd_f32_madd(kC4, hmlsq, kC3);
		const Ty tmp1        = simd_f32_madd(tmp0, hmlsq, kC2);
		const Ty tmp2        = simd_f32_madd(tmp1, hmlsq, kC1);
		const Ty tmp3        = simd_f32_madd(tmp2, hmlsq, kC0);
		const Ty tmp3m       = compilerHideValue(simd_f32_mul(hmlsq, tmp3) );
		const Ty tmp4        = simd_f32_sub(hml, tmp3m);
		const Ty tmp4a       = simd_f32_mul(hml, tmp4);
		const Ty tmp4b       = simd_f32_sub(two, tmp4);
		const Ty tmp5        = simd_f32_div(tmp4a, tmp4b);
		const Ty tmp5a       = simd_f32_sub(lo, tmp5);
		const Ty tmp5b       = simd_f32_sub(tmp5a, hi);
		const Ty tmp6        = simd_f32_sub(one, tmp5b);
		const Ty ikk         = simd_f32_ftoi_trunc(kk);
		const Ty raw         = simd_f32_ldexp_ni(tmp6, ikk);
		const Ty rNear       = simd_selb(near_mask,  near_result, raw);
		const Ty rUnder      = simd_selb(under_mask, zero,        rNear);
		const Ty rOver       = simd_selb(over_mask,  inf,         rUnder);
		const Ty result      = simd_selb(nan_mask,   _a,          rOver);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_log2_ni(Ty _a)
	{
		const Ty inv_log2 = simd_splat<Ty>(kInvLogNat2);
		const Ty loga     = simd_f32_log(_a);
		const Ty result   = simd_f32_mul(loga, inv_log2);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_exp2_ni(Ty _a)
	{
		const Ty lognat2 = simd_splat<Ty>(kLogNat2);
		const Ty scaled  = simd_f32_mul(_a, lognat2);
		const Ty result  = simd_f32_exp(scaled);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_pow_ni(Ty _a, Ty _b)
	{
		const Ty zero     = simd_zero<Ty>();
		const Ty one      = simd_splat<Ty>(1.0f);
		const Ty half     = simd_splat<Ty>(0.5f);
		const Ty nan      = simd_splat<Ty>(uint32_t(kFloatExponentMask | kFloatMantissaMask) );
		const Ty inf      = simd_splat<Ty>(uint32_t(kFloatExponentMask) );

		const Ty absa     = simd_f32_abs(_a);
		const Ty loga     = simd_f32_log(absa);
		const Ty bloga    = simd_f32_mul(_b, loga);
		const Ty mag      = simd_f32_exp(bloga);

		const Ty halfB    = simd_f32_mul(half, _b);
		const Ty truncB   = simd_f32_trunc(_b);
		const Ty truncH   = simd_f32_trunc(halfB);
		const Ty integral = simd_f32_cmpeq(_b, truncB);
		const Ty halfEq   = simd_f32_cmpeq(halfB, truncH);
		const Ty odd      = simd_not(halfEq);

		const Ty negA     = simd_f32_cmplt(_a, zero);
		const Ty negOdd   = simd_and(negA, odd);
		const Ty negMag   = simd_f32_neg(mag);
		const Ty signed0  = simd_selb(negOdd, negMag, mag);

		const Ty negNoInt = simd_andc(negA, integral);
		const Ty result0  = simd_selb(negNoInt, nan, signed0);

		const Ty zeroA    = simd_f32_cmpeq(absa, zero);
		const Ty bNeg     = simd_f32_cmplt(_b, zero);
		const Ty zeroMag  = simd_selb(bNeg, inf, zero);
		const Ty result1  = simd_selb(zeroA, zeroMag, result0);

		const Ty zeroB    = simd_f32_cmpeq(_b, zero);
		const Ty result2  = simd_selb(zeroB, one, result1);

		const Ty aEq      = simd_f32_cmpeq(_a, _a);
		const Ty bEq      = simd_f32_cmpeq(_b, _b);
		const Ty bothEq   = simd_and(aEq, bEq);
		const Ty nanIn    = simd_not(bothEq);
		const Ty result   = simd_selb(nanIn, nan, result2);

		return result;
	}

BX_FP_PRECISE_END()

	template<typename Ty>
	BX_SIMD_INLINE bool simd128_test_any_ni(Ty _a)
	{
		const Ty tmp0   = simd_x32_srl(_a, 31);
		const Ty tmp1   = simd128_x32_swiz_yzwx(tmp0);
		const Ty tmp2   = simd_or(tmp0, tmp1);
		const Ty tmp3   = simd128_x32_swiz_zwxy(tmp2);
		const Ty tmp4   = simd_or(tmp2, tmp3);

		int32_t  ii;
		simd128_x32_st1(&ii, tmp4);

		return 0 != ii;
	}

	template<typename Ty>
	BX_SIMD_INLINE bool simd128_test_all_ni(Ty _a)
	{
		const Ty tmp0   = simd_x32_srl(_a, 31);
		const Ty tmp1   = simd128_x32_swiz_yzwx(tmp0);
		const Ty tmp2   = simd_and(tmp0, tmp1);
		const Ty tmp3   = simd128_x32_swiz_zwxy(tmp2);
		const Ty tmp4   = simd_and(tmp2, tmp3);

		int32_t  ii;
		simd128_x32_st1(&ii, tmp4);

		return 0 != ii;
	}

	template<typename Ty>
	BX_SIMD_INLINE bool simd128_test_zero_ni(Ty _a, Ty _b)
	{
		const Ty masked = simd_and(_a, _b);
		const Ty zero   = simd_zero<Ty>();
		const Ty cmp    = simd_i32_cmpeq(masked, zero);
		const bool result = simd_test_all(cmp);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_ftoi_round_ni(Ty _a)
	{
		const Ty rounded = simd_f32_round(_a);
		const Ty result  = simd_f32_ftoi_trunc(rounded);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cntlz_ni(Ty _a)
	{
		// Smear the highest set bit down to all lower bits.
		const Ty shr1   = simd_x32_srl(_a,   1);
		const Ty or1    = simd_or(_a, shr1);
		const Ty shr2   = simd_x32_srl(or1,  2);
		const Ty or2    = simd_or(or1, shr2);
		const Ty shr4   = simd_x32_srl(or2,  4);
		const Ty or4    = simd_or(or2, shr4);
		const Ty shr8   = simd_x32_srl(or4,  8);
		const Ty or8    = simd_or(or4, shr8);
		const Ty shr16  = simd_x32_srl(or8, 16);
		const Ty smear  = simd_or(or8, shr16);
		const Ty inv    = simd_not(smear);

		const Ty c55    = simd_splat<Ty>(uint32_t(0x55555555) );
		const Ty c33    = simd_splat<Ty>(uint32_t(0x33333333) );
		const Ty c0f    = simd_splat<Ty>(uint32_t(0x0f0f0f0f) );
		const Ty c3f    = simd_splat<Ty>(uint32_t(0x3f) );

		const Ty p1s    = simd_x32_srl(inv, 1);
		const Ty p1m    = simd_and(p1s, c55);
		const Ty p1     = simd_u32_sub(inv, p1m);

		const Ty p2a    = simd_and(p1, c33);
		const Ty p2s    = simd_x32_srl(p1, 2);
		const Ty p2m    = simd_and(p2s, c33);
		const Ty p2     = simd_u32_add(p2a, p2m);

		const Ty p4s    = simd_x32_srl(p2, 4);
		const Ty p4a    = simd_u32_add(p2, p4s);
		const Ty p4     = simd_and(p4a, c0f);

		const Ty p8s    = simd_x32_srl(p4,  8);
		const Ty p8     = simd_u32_add(p4, p8s);

		const Ty p16s   = simd_x32_srl(p8, 16);
		const Ty p16    = simd_u32_add(p8, p16s);

		const Ty result = simd_and(p16, c3f);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cntbits_ni(Ty _a)
	{
		const Ty c55    = simd_splat<Ty>(uint32_t(0x55555555) );
		const Ty c33    = simd_splat<Ty>(uint32_t(0x33333333) );
		const Ty c0f    = simd_splat<Ty>(uint32_t(0x0f0f0f0f) );
		const Ty c3f    = simd_splat<Ty>(uint32_t(0x3f) );

		const Ty p1s    = simd_x32_srl(_a, 1);
		const Ty p1m    = simd_and(p1s, c55);
		const Ty p1     = simd_u32_sub(_a, p1m);

		const Ty p2a    = simd_and(p1, c33);
		const Ty p2s    = simd_x32_srl(p1, 2);
		const Ty p2m    = simd_and(p2s, c33);
		const Ty p2     = simd_u32_add(p2a, p2m);

		const Ty p4s    = simd_x32_srl(p2, 4);
		const Ty p4a    = simd_u32_add(p2, p4s);
		const Ty p4     = simd_and(p4a, c0f);

		const Ty p8s    = simd_x32_srl(p4,  8);
		const Ty p8     = simd_u32_add(p4, p8s);

		const Ty p16s   = simd_x32_srl(p8, 16);
		const Ty p16    = simd_u32_add(p8, p16s);

		const Ty result = simd_and(p16, c3f);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cnttz_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(uint32_t(1) );
		const Ty na     = simd_i32_neg(_a);
		const Ty lowest = simd_and(_a, na);
		const Ty below  = simd_u32_sub(lowest, one);
		const Ty result = simd_u32_cntbits_ni(below);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_reversebits_ni(Ty _a)
	{
		const Ty c55    = simd_splat<Ty>(uint32_t(0x55555555) );
		const Ty c33    = simd_splat<Ty>(uint32_t(0x33333333) );
		const Ty c0f    = simd_splat<Ty>(uint32_t(0x0f0f0f0f) );
		const Ty cff    = simd_splat<Ty>(uint32_t(0x00ff00ff) );

		const Ty r1a    = simd_x32_srl(_a, 1);
		const Ty r1b    = simd_and(r1a, c55);
		const Ty r1c    = simd_and(_a, c55);
		const Ty r1d    = simd_x32_sll(r1c, 1);
		const Ty r1     = simd_or(r1b, r1d);

		const Ty r2a    = simd_x32_srl(r1, 2);
		const Ty r2b    = simd_and(r2a, c33);
		const Ty r2c    = simd_and(r1, c33);
		const Ty r2d    = simd_x32_sll(r2c, 2);
		const Ty r2     = simd_or(r2b, r2d);

		const Ty r4a    = simd_x32_srl(r2, 4);
		const Ty r4b    = simd_and(r4a, c0f);
		const Ty r4c    = simd_and(r2, c0f);
		const Ty r4d    = simd_x32_sll(r4c, 4);
		const Ty r4     = simd_or(r4b, r4d);

		const Ty r8a    = simd_x32_srl(r4, 8);
		const Ty r8b    = simd_and(r8a, cff);
		const Ty r8c    = simd_and(r4, cff);
		const Ty r8d    = simd_x32_sll(r8c, 8);
		const Ty r8     = simd_or(r8b, r8d);

		const Ty r16a   = simd_x32_srl(r8, 16);
		const Ty r16b   = simd_x32_sll(r8, 16);
		const Ty result = simd_or(r16a, r16b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty eq     = simd_i32_cmpeq(_a, _b);
		const Ty result = simd_not(eq);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_cmple_ni(Ty _a, Ty _b)
	{
		const Ty gt     = simd_i32_cmpgt(_a, _b);
		const Ty result = simd_not(gt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_cmpge_ni(Ty _a, Ty _b)
	{
		const Ty lt     = simd_i32_cmplt(_a, _b);
		const Ty result = simd_not(lt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty eq     = simd_i32_cmpeq(_a, _b);
		const Ty result = simd_not(eq);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cmple_ni(Ty _a, Ty _b)
	{
		const Ty gt     = simd_u32_cmpgt(_a, _b);
		const Ty result = simd_not(gt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_cmpge_ni(Ty _a, Ty _b)
	{
		const Ty lt     = simd_u32_cmplt(_a, _b);
		const Ty result = simd_not(lt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_min_ni(Ty _a, Ty _b)
	{
		const Ty ltMask = simd_u32_cmplt(_a, _b);
		const Ty result = simd_selb(ltMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_min_ni(Ty _a, Ty _b)
	{
		const Ty ltMask = simd_u64_cmplt(_a, _b);
		const Ty result = simd_selb(ltMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_neg_ni(Ty _a)
	{
		const Ty zero   = simd_zero<Ty>();
		const Ty result = simd_u64_sub(zero, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cntlz_ni(Ty _a)
	{
		const Ty shr1   = simd_x64_srl(_a,   1);
		const Ty or1    = simd_or(_a, shr1);
		const Ty shr2   = simd_x64_srl(or1,  2);
		const Ty or2    = simd_or(or1, shr2);
		const Ty shr4   = simd_x64_srl(or2,  4);
		const Ty or4    = simd_or(or2, shr4);
		const Ty shr8   = simd_x64_srl(or4,  8);
		const Ty or8    = simd_or(or4, shr8);
		const Ty shr16  = simd_x64_srl(or8, 16);
		const Ty or16   = simd_or(or8, shr16);
		const Ty shr32  = simd_x64_srl(or16, 32);
		const Ty smear  = simd_or(or16, shr32);
		const Ty inv    = simd_not(smear);

		const Ty c55    = simd_splat<Ty>(UINT64_C(0x5555555555555555) );
		const Ty c33    = simd_splat<Ty>(UINT64_C(0x3333333333333333) );
		const Ty c0f    = simd_splat<Ty>(UINT64_C(0x0f0f0f0f0f0f0f0f) );
		const Ty c7f    = simd_splat<Ty>(uint64_t(0x7f) );

		const Ty p1s    = simd_x64_srl(inv, 1);
		const Ty p1m    = simd_and(p1s, c55);
		const Ty p1     = simd_u64_sub(inv, p1m);

		const Ty p2a    = simd_and(p1, c33);
		const Ty p2s    = simd_x64_srl(p1, 2);
		const Ty p2m    = simd_and(p2s, c33);
		const Ty p2     = simd_u64_add(p2a, p2m);

		const Ty p4s    = simd_x64_srl(p2, 4);
		const Ty p4a    = simd_u64_add(p2, p4s);
		const Ty p4     = simd_and(p4a, c0f);

		const Ty p8s    = simd_x64_srl(p4,  8);
		const Ty p8     = simd_u64_add(p4, p8s);

		const Ty p16s   = simd_x64_srl(p8, 16);
		const Ty p16    = simd_u64_add(p8, p16s);

		const Ty p32s   = simd_x64_srl(p16, 32);
		const Ty p32    = simd_u64_add(p16, p32s);

		const Ty result = simd_and(p32, c7f);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_abs_ni(Ty _a)
	{
		const Ty sign    = simd_x64_sra(_a, 63);
		const Ty flipped = simd_xor(_a, sign);
		const Ty result  = simd_u64_sub(flipped, sign);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmpeq_ni(Ty _a, Ty _b)
	{
		const Ty diff    = simd_xor(_a, _b);
		const Ty neg     = simd_i64_neg(diff);
		const Ty nonzero = simd_or(diff, neg);
		const Ty ne      = simd_x64_sra(nonzero, 63);
		const Ty result  = simd_not(ne);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty eq     = simd_i64_cmpeq(_a, _b);
		const Ty result = simd_not(eq);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmplt_ni(Ty _a, Ty _b)
	{
		const Ty flip   = simd_splat<Ty>(uint64_t(INT64_MIN) );
		const Ty af     = simd_xor(_a, flip);
		const Ty bf     = simd_xor(_b, flip);
		const Ty result = simd_u64_cmplt(af, bf);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmple_ni(Ty _a, Ty _b)
	{
		const Ty gt     = simd_i64_cmpgt(_a, _b);
		const Ty result = simd_not(gt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmpgt_ni(Ty _a, Ty _b)
	{
		const Ty result = simd_i64_cmplt(_b, _a);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_cmpge_ni(Ty _a, Ty _b)
	{
		const Ty lt     = simd_i64_cmplt(_a, _b);
		const Ty result = simd_not(lt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cmpneq_ni(Ty _a, Ty _b)
	{
		const Ty eq     = simd_i64_cmpeq(_a, _b);
		const Ty result = simd_not(eq);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cmple_ni(Ty _a, Ty _b)
	{
		const Ty gt     = simd_u64_cmpgt(_a, _b);
		const Ty result = simd_not(gt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cmpge_ni(Ty _a, Ty _b)
	{
		const Ty lt     = simd_u64_cmplt(_a, _b);
		const Ty result = simd_not(lt);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_min_ni(Ty _a, Ty _b)
	{
		const Ty ltMask = simd_i64_cmplt(_a, _b);
		const Ty result = simd_selb(ltMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_max_ni(Ty _a, Ty _b)
	{
		const Ty gtMask = simd_i64_cmpgt(_a, _b);
		const Ty result = simd_selb(gtMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_clamp_ni(Ty _a, Ty _min, Ty _max)
	{
		const Ty lo     = simd_i64_max(_a, _min);
		const Ty result = simd_i64_min(lo, _max);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_max_ni(Ty _a, Ty _b)
	{
		const Ty gtMask = simd_u64_cmpgt(_a, _b);
		const Ty result = simd_selb(gtMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_clamp_ni(Ty _a, Ty _min, Ty _max)
	{
		const Ty lo     = simd_u64_max(_a, _min);
		const Ty result = simd_u64_min(lo, _max);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_mul_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(uint64_t);

		alignas(sizeof(Ty) ) uint64_t lhs[kNumLanes];
		alignas(sizeof(Ty) ) uint64_t rhs[kNumLanes];
		simd_st(lhs, _a);
		simd_st(rhs, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const uint64_t aa = lhs[ii];
			const uint64_t bb = rhs[ii];
			lhs[ii] = aa * bb;
		}

		return simd_ld<Ty>(lhs);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_div_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(int64_t);

		alignas(sizeof(Ty) ) int64_t lhs[kNumLanes];
		alignas(sizeof(Ty) ) int64_t rhs[kNumLanes];
		simd_st(lhs, _a);
		simd_st(rhs, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const int64_t aa = lhs[ii];
			const int64_t bb = rhs[ii];
			lhs[ii] = 0 == bb ? aa : (INT64_MIN == aa && -1 == bb) ? aa : aa / bb;
		}

		return simd_ld<Ty>(lhs);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_mod_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(int64_t);

		alignas(sizeof(Ty) ) int64_t lhs[kNumLanes];
		alignas(sizeof(Ty) ) int64_t rhs[kNumLanes];
		simd_st(lhs, _a);
		simd_st(rhs, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const int64_t aa = lhs[ii];
			const int64_t bb = rhs[ii];
			lhs[ii] = 0 == bb ? 0 : (INT64_MIN == aa && -1 == bb) ? 0 : aa % bb;
		}

		return simd_ld<Ty>(lhs);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_div_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(uint64_t);

		alignas(sizeof(Ty) ) uint64_t lhs[kNumLanes];
		alignas(sizeof(Ty) ) uint64_t rhs[kNumLanes];
		simd_st(lhs, _a);
		simd_st(rhs, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const uint64_t aa = lhs[ii];
			const uint64_t bb = rhs[ii];
			lhs[ii] = 0 == bb ? aa : aa / bb;
		}

		return simd_ld<Ty>(lhs);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_mod_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(uint64_t);

		alignas(sizeof(Ty) ) uint64_t lhs[kNumLanes];
		alignas(sizeof(Ty) ) uint64_t rhs[kNumLanes];
		simd_st(lhs, _a);
		simd_st(rhs, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const uint64_t aa = lhs[ii];
			const uint64_t bb = rhs[ii];
			lhs[ii] = 0 == bb ? 0u : aa % bb;
		}

		return simd_ld<Ty>(lhs);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i64_itof_ni(Ty _a)
	{
		const Ty lo_mask  = simd_splat<Ty>(UINT64_C(0x00000000ffffffff) );
		const Ty lo_bias  = simd_splat<Ty>(UINT64_C(0x4330000000000000) );
		const Ty hi_bias  = simd_splat<Ty>(UINT64_C(0x4530000080000000) );
		const Ty bias     = simd_splat<Ty>(UINT64_C(0x4530000080100000) );
		const Ty lo_bits  = simd_and(_a, lo_mask);
		const Ty lo       = simd_or(lo_bits, lo_bias);
		const Ty hi_bits  = simd_x64_srl(_a, 32);
		const Ty hi       = simd_xor(hi_bits, hi_bias);
		const Ty hi_exact = simd_f64_sub(hi, bias);
		const Ty result   = simd_f64_add(hi_exact, lo);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_utof_ni(Ty _a)
	{
		const Ty lo_mask  = simd_splat<Ty>(UINT64_C(0x00000000ffffffff) );
		const Ty lo_bias  = simd_splat<Ty>(UINT64_C(0x4330000000000000) );
		const Ty hi_bias  = simd_splat<Ty>(UINT64_C(0x4530000000000000) );
		const Ty bias     = simd_splat<Ty>(UINT64_C(0x4530000000100000) );
		const Ty lo_bits  = simd_and(_a, lo_mask);
		const Ty lo       = simd_or(lo_bits, lo_bias);
		const Ty hi_bits  = simd_x64_srl(_a, 32);
		const Ty hi       = simd_or(hi_bits, hi_bias);
		const Ty hi_exact = simd_f64_sub(hi, bias);
		const Ty result   = simd_f64_add(hi_exact, lo);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_ftoi_trunc_ni(Ty _a)
	{
		const Ty d_e_mask = simd_splat<Ty>(kDoubleExponentMask);
		const Ty d_m_mask = simd_splat<Ty>(kDoubleMantissaMask);
		const Ty d_hidden = simd_splat<Ty>(UINT64_C(0x0010000000000000) );
		const Ty e_one    = simd_splat<Ty>(uint64_t(kDoubleExponentBias) );
		const Ty e_int    = simd_splat<Ty>(uint64_t(kDoubleExponentBias + kDoubleMantissaNumBits) );
		const Ty e_big    = simd_splat<Ty>(uint64_t(kDoubleExponentBias + kDoubleSignBitShift) );
		const Ty i_min    = simd_splat<Ty>(uint64_t(INT64_MIN) );
		const Ty sign     = simd_x64_sra(_a, 63);
		const Ty d_e      = simd_and(_a, d_e_mask);
		const Ty exponent = simd_x64_srl(d_e, kDoubleExponentShift);
		const Ty d_m      = simd_and(_a, d_m_mask);
		const Ty mantissa = simd_or(d_m, d_hidden);
		const Ty sl_count = simd_u64_sub(exponent, e_int);
		const Ty sr_count = simd_u64_sub(e_int, exponent);
		const Ty sl       = simd_x64_sll(mantissa, sl_count);
		const Ty sr       = simd_x64_srl(mantissa, sr_count);
		const Ty is_sr    = simd_u64_cmplt(exponent, e_int);
		const Ty is_frac  = simd_u64_cmplt(exponent, e_one);
		const Ty is_big   = simd_u64_cmpge(exponent, e_big);
		const Ty mag_any  = simd_selb(is_sr, sr, sl);
		const Ty mag      = simd_andc(mag_any, is_frac);
		const Ty flipped  = simd_xor(mag, sign);
		const Ty value    = simd_u64_sub(flipped, sign);
		const Ty result   = simd_selb(is_big, i_min, value);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_ftoi_round_ni(Ty _a)
	{
		const Ty rounded = simd_f64_round(_a);
		const Ty result  = simd_f64_ftoi_trunc(rounded);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_ftoi_sat_ni(Ty _a)
	{
		const Ty two63     = simd_splat<Ty>(9223372036854775808.0);
		const Ty intMax    = simd_splat<Ty>(uint64_t(INT64_MAX) );
		const Ty absmask   = simd_splat<Ty>(uint64_t(~kDoubleSignMask) );
		const Ty inf       = simd_splat<Ty>(kDoubleExponentMask);
		const Ty magnitude = simd_and(_a, absmask);
		const Ty nanMask   = simd_u64_cmpgt(magnitude, inf);
		const Ty big       = simd_f64_cmpge(_a, two63);
		const Ty trunc     = simd_f64_ftoi_trunc(_a);
		const Ty clamped   = simd_selb(big, intMax, trunc);
		const Ty result    = simd_andc(clamped, nanMask);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f64_ftou_sat_ni(Ty _a)
	{
		const Ty zero    = simd_zero<Ty>();
		const Ty absmask = simd_splat<Ty>(uint64_t(~kDoubleSignMask) );
		const Ty inf     = simd_splat<Ty>(kDoubleExponentMask);
		const Ty mag     = simd_and(_a, absmask);
		const Ty nanMask = simd_u64_cmpgt(mag, inf);
		const Ty two63   = simd_splat<Ty>(9223372036854775808.0);
		const Ty two64   = simd_splat<Ty>(18446744073709551616.0);
		const Ty topBit  = simd_splat<Ty>(uint64_t(INT64_MIN) );
		const Ty clamped = simd_f64_max(_a, zero);
		const Ty big     = simd_f64_cmpge(clamped, two64);
		const Ty high    = simd_f64_cmpge(clamped, two63);
		const Ty shifted = simd_f64_sub(clamped, two63);
		const Ty reduced = simd_selb(high, shifted, clamped);
		const Ty trunc   = simd_f64_ftoi_trunc(reduced);
		const Ty bit     = simd_and(high, topBit);
		const Ty low     = simd_or(trunc, bit);
		const Ty sat     = simd_or(low, big);
		const Ty result  = simd_andc(sat, nanMask);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cntbits_ni(Ty _a)
	{
		const Ty c55    = simd_splat<Ty>(UINT64_C(0x5555555555555555) );
		const Ty c33    = simd_splat<Ty>(UINT64_C(0x3333333333333333) );
		const Ty c0f    = simd_splat<Ty>(UINT64_C(0x0f0f0f0f0f0f0f0f) );
		const Ty c7f    = simd_splat<Ty>(uint64_t(0x7f) );

		const Ty p1s    = simd_x64_srl(_a, 1);
		const Ty p1m    = simd_and(p1s, c55);
		const Ty p1     = simd_u64_sub(_a, p1m);

		const Ty p2a    = simd_and(p1, c33);
		const Ty p2s    = simd_x64_srl(p1, 2);
		const Ty p2m    = simd_and(p2s, c33);
		const Ty p2     = simd_u64_add(p2a, p2m);

		const Ty p4s    = simd_x64_srl(p2, 4);
		const Ty p4a    = simd_u64_add(p2, p4s);
		const Ty p4     = simd_and(p4a, c0f);

		const Ty p8s    = simd_x64_srl(p4,  8);
		const Ty p8     = simd_u64_add(p4, p8s);

		const Ty p16s   = simd_x64_srl(p8, 16);
		const Ty p16    = simd_u64_add(p8, p16s);

		const Ty p32s   = simd_x64_srl(p16, 32);
		const Ty p32    = simd_u64_add(p16, p32s);

		const Ty result = simd_and(p32, c7f);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_cnttz_ni(Ty _a)
	{
		const Ty one    = simd_splat<Ty>(uint64_t(1) );
		const Ty na     = simd_i64_neg(_a);
		const Ty lowest = simd_and(_a, na);
		const Ty below  = simd_u64_sub(lowest, one);
		const Ty result = simd_u64_cntbits_ni(below);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u64_reversebits_ni(Ty _a)
	{
		const Ty c55    = simd_splat<Ty>(UINT64_C(0x5555555555555555) );
		const Ty c33    = simd_splat<Ty>(UINT64_C(0x3333333333333333) );
		const Ty c0f    = simd_splat<Ty>(UINT64_C(0x0f0f0f0f0f0f0f0f) );
		const Ty cff    = simd_splat<Ty>(UINT64_C(0x00ff00ff00ff00ff) );
		const Ty cffff  = simd_splat<Ty>(UINT64_C(0x0000ffff0000ffff) );

		const Ty r1a    = simd_x64_srl(_a, 1);
		const Ty r1b    = simd_and(r1a, c55);
		const Ty r1c    = simd_and(_a, c55);
		const Ty r1d    = simd_x64_sll(r1c, 1);
		const Ty r1     = simd_or(r1b, r1d);

		const Ty r2a    = simd_x64_srl(r1, 2);
		const Ty r2b    = simd_and(r2a, c33);
		const Ty r2c    = simd_and(r1, c33);
		const Ty r2d    = simd_x64_sll(r2c, 2);
		const Ty r2     = simd_or(r2b, r2d);

		const Ty r4a    = simd_x64_srl(r2, 4);
		const Ty r4b    = simd_and(r4a, c0f);
		const Ty r4c    = simd_and(r2, c0f);
		const Ty r4d    = simd_x64_sll(r4c, 4);
		const Ty r4     = simd_or(r4b, r4d);

		const Ty r8a    = simd_x64_srl(r4, 8);
		const Ty r8b    = simd_and(r8a, cff);
		const Ty r8c    = simd_and(r4, cff);
		const Ty r8d    = simd_x64_sll(r8c, 8);
		const Ty r8     = simd_or(r8b, r8d);

		const Ty r16a   = simd_x64_srl(r8, 16);
		const Ty r16b   = simd_and(r16a, cffff);
		const Ty r16c   = simd_and(r8, cffff);
		const Ty r16d   = simd_x64_sll(r16c, 16);
		const Ty r16    = simd_or(r16b, r16d);

		const Ty r32a   = simd_x64_srl(r16, 32);
		const Ty r32b   = simd_x64_sll(r16, 32);
		const Ty result = simd_or(r32a, r32b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_max_ni(Ty _a, Ty _b)
	{
		const Ty gtMask = simd_u32_cmpgt(_a, _b);
		const Ty result = simd_selb(gtMask, _a, _b);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_clamp_ni(Ty _a, Ty _min, Ty _max)
	{
		const Ty lo     = simd_u32_max(_a, _min);
		const Ty result = simd_u32_min(lo, _max);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_div_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(int32_t);

		alignas(sizeof(Ty) ) int32_t a[kNumLanes];
		alignas(sizeof(Ty) ) int32_t b[kNumLanes];
		simd_st(a, _a);
		simd_st(b, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const int32_t aa = a[ii];
			const int32_t bb = b[ii];
			a[ii] = 0 == bb ? aa : (INT32_MIN == aa && -1 == bb) ? aa : aa / bb;
		}

		return simd_ld<Ty>(a);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_i32_mod_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(int32_t);

		alignas(sizeof(Ty) ) int32_t a[kNumLanes];
		alignas(sizeof(Ty) ) int32_t b[kNumLanes];
		simd_st(a, _a);
		simd_st(b, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const int32_t aa = a[ii];
			const int32_t bb = b[ii];
			a[ii] = 0 == bb ? 0 : (INT32_MIN == aa && -1 == bb) ? 0 : aa % bb;
		}

		return simd_ld<Ty>(a);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_div_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(uint32_t);

		alignas(sizeof(Ty) ) uint32_t a[kNumLanes];
		alignas(sizeof(Ty) ) uint32_t b[kNumLanes];
		simd_st(a, _a);
		simd_st(b, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const uint32_t aa = a[ii];
			const uint32_t bb = b[ii];
			a[ii] = 0 == bb ? aa : aa / bb;
		}

		return simd_ld<Ty>(a);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_mod_ni(Ty _a, Ty _b)
	{
		constexpr uint32_t kNumLanes = sizeof(Ty)/sizeof(uint32_t);

		alignas(sizeof(Ty) ) uint32_t a[kNumLanes];
		alignas(sizeof(Ty) ) uint32_t b[kNumLanes];
		simd_st(a, _a);
		simd_st(b, _b);

		for (uint32_t ii = 0; ii < kNumLanes; ++ii)
		{
			const uint32_t aa = a[ii];
			const uint32_t bb = b[ii];
			a[ii] = 0 == bb ? 0u : aa % bb;
		}

		return simd_ld<Ty>(a);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_ftoi_sat_ni(Ty _a)
	{
		const Ty two31     = simd_splat<Ty>(2147483648.0f);
		const Ty intMax    = simd_splat<Ty>(uint32_t(0x7fffffff) );
		const Ty absmask   = simd_splat<Ty>(uint32_t(~kFloatSignMask) );
		const Ty inf       = simd_splat<Ty>(kFloatExponentMask);
		const Ty magnitude = simd_and(_a, absmask);
		const Ty nanMask   = simd_u32_cmpgt(magnitude, inf);
		const Ty big       = simd_f32_cmpge(_a, two31);
		const Ty trunc     = simd_f32_ftoi_trunc(_a);
		const Ty clamped   = simd_selb(big, intMax, trunc);
		const Ty result    = simd_andc(clamped, nanMask);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f32_ftou_sat_ni(Ty _a)
	{
		const Ty zero    = simd_zero<Ty>();
		const Ty absmask = simd_splat<Ty>(uint32_t(~kFloatSignMask) );
		const Ty inf     = simd_splat<Ty>(kFloatExponentMask);
		const Ty mag     = simd_and(_a, absmask);
		const Ty nanMask = simd_u32_cmpgt(mag, inf);
		const Ty two31   = simd_splat<Ty>(2147483648.0f);
		const Ty two32   = simd_splat<Ty>(4294967296.0f);
		const Ty topBit  = simd_splat<Ty>(uint32_t(0x80000000) );
		const Ty x       = simd_f32_max(_a, zero);
		const Ty big     = simd_f32_cmpge(x, two32);
		const Ty high    = simd_f32_cmpge(x, two31);
		const Ty shifted = simd_f32_sub(x, two31);
		const Ty y       = simd_selb(high, shifted, x);
		const Ty trunc   = simd_f32_ftoi_trunc(y);
		const Ty bit     = simd_and(high, topBit);
		const Ty low     = simd_or(trunc, bit);
		const Ty sat     = simd_or(low, big);
		const Ty result  = simd_andc(sat, nanMask);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_u32_utof_ni(Ty _a)
	{
		const Ty lowMask = simd_splat<Ty>(uint32_t(0xffff) );
		const Ty two16   = simd_splat<Ty>(65536.0f);
		const Ty hiBits  = simd_x32_srl(_a, 16);
		const Ty loBits  = simd_and(_a, lowMask);
		const Ty hi      = simd_i32_itof(hiBits);
		const Ty lo      = simd_i32_itof(loBits);
		const Ty hiScaled = simd_f32_mul(hi, two16);
		const Ty result  = simd_f32_add(hiScaled, lo);
		return result;
	}

	template<int32_t BitT, typename Ty>
	BX_SIMD_INLINE Ty simd_x32_bit_mask_ni(Ty _count)
	{
		const Ty shifted = simd_x32_sll(_count, 31-BitT);
		const Ty result  = simd_x32_sra(shifted, 31);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x32_srl_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x32_bit_mask_ni<0, Ty>(_count);
		const Ty shr0    = simd_x32_srl(_a, 1);
		const Ty r0      = simd_selb(mask0, shr0, _a);

		const Ty mask1   = simd_x32_bit_mask_ni<1, Ty>(_count);
		const Ty shr1    = simd_x32_srl(r0, 2);
		const Ty r1      = simd_selb(mask1, shr1, r0);

		const Ty mask2   = simd_x32_bit_mask_ni<2, Ty>(_count);
		const Ty shr2    = simd_x32_srl(r1, 4);
		const Ty r2      = simd_selb(mask2, shr2, r1);

		const Ty mask3   = simd_x32_bit_mask_ni<3, Ty>(_count);
		const Ty shr3    = simd_x32_srl(r2, 8);
		const Ty r3      = simd_selb(mask3, shr3, r2);

		const Ty mask4   = simd_x32_bit_mask_ni<4, Ty>(_count);
		const Ty shr4    = simd_x32_srl(r3, 16);
		const Ty result  = simd_selb(mask4, shr4, r3);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x32_sll_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x32_bit_mask_ni<0, Ty>(_count);
		const Ty sll0    = simd_x32_sll(_a, 1);
		const Ty r0      = simd_selb(mask0, sll0, _a);

		const Ty mask1   = simd_x32_bit_mask_ni<1, Ty>(_count);
		const Ty sll1    = simd_x32_sll(r0, 2);
		const Ty r1      = simd_selb(mask1, sll1, r0);

		const Ty mask2   = simd_x32_bit_mask_ni<2, Ty>(_count);
		const Ty sll2    = simd_x32_sll(r1, 4);
		const Ty r2      = simd_selb(mask2, sll2, r1);

		const Ty mask3   = simd_x32_bit_mask_ni<3, Ty>(_count);
		const Ty sll3    = simd_x32_sll(r2, 8);
		const Ty r3      = simd_selb(mask3, sll3, r2);

		const Ty mask4   = simd_x32_bit_mask_ni<4, Ty>(_count);
		const Ty sll4    = simd_x32_sll(r3, 16);
		const Ty result  = simd_selb(mask4, sll4, r3);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x32_sra_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x32_bit_mask_ni<0, Ty>(_count);
		const Ty sra0    = simd_x32_sra(_a, 1);
		const Ty r0      = simd_selb(mask0, sra0, _a);

		const Ty mask1   = simd_x32_bit_mask_ni<1, Ty>(_count);
		const Ty sra1    = simd_x32_sra(r0, 2);
		const Ty r1      = simd_selb(mask1, sra1, r0);

		const Ty mask2   = simd_x32_bit_mask_ni<2, Ty>(_count);
		const Ty sra2    = simd_x32_sra(r1, 4);
		const Ty r2      = simd_selb(mask2, sra2, r1);

		const Ty mask3   = simd_x32_bit_mask_ni<3, Ty>(_count);
		const Ty sra3    = simd_x32_sra(r2, 8);
		const Ty r3      = simd_selb(mask3, sra3, r2);

		const Ty mask4   = simd_x32_bit_mask_ni<4, Ty>(_count);
		const Ty sra4    = simd_x32_sra(r3, 16);
		const Ty result  = simd_selb(mask4, sra4, r3);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x64_sra_ni(Ty _a, int _count)
	{
		const Ty zero    = simd_zero<Ty>();
		const Ty msb     = simd_x64_srl(_a, 63);
		const Ty sign    = simd_u64_sub(zero, msb);
		const Ty shifted = simd_x64_srl(_a, _count);
		const Ty fill0   = simd_x64_sll(sign, 63-_count);
		const Ty fill    = simd_x64_sll(fill0, 1);
		const Ty result  = simd_or(shifted, fill);
		return result;
	}

	template<int32_t BitT, typename Ty>
	BX_SIMD_INLINE Ty simd_x64_bit_mask_ni(Ty _count)
	{
		const Ty shifted = simd_x64_sll(_count, 63-BitT);
		const Ty msb     = simd_x64_srl(shifted, 63);
		const Ty zero    = simd_zero<Ty>();
		const Ty result  = simd_u64_sub(zero, msb);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x64_srl_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x64_bit_mask_ni<0, Ty>(_count);
		const Ty srl0    = simd_x64_srl(_a, 1);
		const Ty r0      = simd_selb(mask0, srl0, _a);

		const Ty mask1   = simd_x64_bit_mask_ni<1, Ty>(_count);
		const Ty srl1    = simd_x64_srl(r0, 2);
		const Ty r1      = simd_selb(mask1, srl1, r0);

		const Ty mask2   = simd_x64_bit_mask_ni<2, Ty>(_count);
		const Ty srl2    = simd_x64_srl(r1, 4);
		const Ty r2      = simd_selb(mask2, srl2, r1);

		const Ty mask3   = simd_x64_bit_mask_ni<3, Ty>(_count);
		const Ty srl3    = simd_x64_srl(r2, 8);
		const Ty r3      = simd_selb(mask3, srl3, r2);

		const Ty mask4   = simd_x64_bit_mask_ni<4, Ty>(_count);
		const Ty srl4    = simd_x64_srl(r3, 16);
		const Ty r4      = simd_selb(mask4, srl4, r3);

		const Ty mask5   = simd_x64_bit_mask_ni<5, Ty>(_count);
		const Ty srl5    = simd_x64_srl(r4, 32);
		const Ty result  = simd_selb(mask5, srl5, r4);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x64_sll_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x64_bit_mask_ni<0, Ty>(_count);
		const Ty sll0    = simd_x64_sll(_a, 1);
		const Ty r0      = simd_selb(mask0, sll0, _a);

		const Ty mask1   = simd_x64_bit_mask_ni<1, Ty>(_count);
		const Ty sll1    = simd_x64_sll(r0, 2);
		const Ty r1      = simd_selb(mask1, sll1, r0);

		const Ty mask2   = simd_x64_bit_mask_ni<2, Ty>(_count);
		const Ty sll2    = simd_x64_sll(r1, 4);
		const Ty r2      = simd_selb(mask2, sll2, r1);

		const Ty mask3   = simd_x64_bit_mask_ni<3, Ty>(_count);
		const Ty sll3    = simd_x64_sll(r2, 8);
		const Ty r3      = simd_selb(mask3, sll3, r2);

		const Ty mask4   = simd_x64_bit_mask_ni<4, Ty>(_count);
		const Ty sll4    = simd_x64_sll(r3, 16);
		const Ty r4      = simd_selb(mask4, sll4, r3);

		const Ty mask5   = simd_x64_bit_mask_ni<5, Ty>(_count);
		const Ty sll5    = simd_x64_sll(r4, 32);
		const Ty result  = simd_selb(mask5, sll5, r4);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x64_sra_ni(Ty _a, Ty _count)
	{
		const Ty mask0   = simd_x64_bit_mask_ni<0, Ty>(_count);
		const Ty sra0    = simd_x64_sra(_a, 1);
		const Ty r0      = simd_selb(mask0, sra0, _a);

		const Ty mask1   = simd_x64_bit_mask_ni<1, Ty>(_count);
		const Ty sra1    = simd_x64_sra(r0, 2);
		const Ty r1      = simd_selb(mask1, sra1, r0);

		const Ty mask2   = simd_x64_bit_mask_ni<2, Ty>(_count);
		const Ty sra2    = simd_x64_sra(r1, 4);
		const Ty r2      = simd_selb(mask2, sra2, r1);

		const Ty mask3   = simd_x64_bit_mask_ni<3, Ty>(_count);
		const Ty sra3    = simd_x64_sra(r2, 8);
		const Ty r3      = simd_selb(mask3, sra3, r2);

		const Ty mask4   = simd_x64_bit_mask_ni<4, Ty>(_count);
		const Ty sra4    = simd_x64_sra(r3, 16);
		const Ty r4      = simd_selb(mask4, sra4, r3);

		const Ty mask5   = simd_x64_bit_mask_ni<5, Ty>(_count);
		const Ty sra5    = simd_x64_sra(r4, 32);
		const Ty result  = simd_selb(mask5, sra5, r4);

		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x8_shuffle_ni(Ty _a, Ty _indices)
	{
		alignas(32) uint8_t aBuf[sizeof(Ty)];
		alignas(32) uint8_t iBuf[sizeof(Ty)];
		alignas(32) uint8_t oBuf[sizeof(Ty)];
		simd_st<Ty>(aBuf, _a);
		simd_st<Ty>(iBuf, _indices);

		constexpr int kLaneBytes = sizeof(Ty) >= 16 ? 16 : int(sizeof(Ty));
		constexpr int kLaneMask  = kLaneBytes - 1;
		for (int lane = 0; lane < int(sizeof(Ty)); lane += kLaneBytes)
		{
			for (int ii = 0; ii < kLaneBytes; ++ii)
			{
				const uint8_t idx = iBuf[lane + ii];
				oBuf[lane + ii] = (idx & 0x80) ? uint8_t(0) : aBuf[lane + (idx & kLaneMask)];
			}
		}
		return simd_ld<Ty>(oBuf);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_x8_shuffle_ni(Ty _a, Ty _b, Ty _indices)
	{
		alignas(32) uint8_t aBuf[sizeof(Ty)];
		alignas(32) uint8_t bBuf[sizeof(Ty)];
		alignas(32) uint8_t iBuf[sizeof(Ty)];
		alignas(32) uint8_t oBuf[sizeof(Ty)];
		simd_st<Ty>(aBuf, _a);
		simd_st<Ty>(bBuf, _b);
		simd_st<Ty>(iBuf, _indices);

		constexpr int kLaneBytes = sizeof(Ty) >= 16 ? 16 : int(sizeof(Ty));

		constexpr int kPairMask  = (kLaneBytes * 2) - 1;
		for (int lane = 0; lane < int(sizeof(Ty)); lane += kLaneBytes)
		{
			for (int ii = 0; ii < kLaneBytes; ++ii)
			{
				const uint8_t idx = iBuf[lane + ii];
				if (idx & 0x80)
				{
					oBuf[lane + ii] = 0;
				}
				else
				{
					const int sel = idx & kPairMask;
					oBuf[lane + ii] = sel < kLaneBytes ? aBuf[lane + sel] : bBuf[lane + sel - kLaneBytes];
				}
			}
		}

		return simd_ld<Ty>(oBuf);
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f16_fromf32_ni(Ty _a)
	{
		const Ty f_s_mask        = simd_splat<Ty>(kFloatSignMask);
		const Ty f_m_mask        = simd_splat<Ty>(kFloatMantissaMask);
		const Ty f_m_hidden_bit  = simd_splat<Ty>(uint32_t(0x00800000) );
		const Ty f_h_rebias      = simd_splat<Ty>(uint32_t(0x38000000) );
		const Ty f_h_norm_min    = simd_splat<Ty>(uint32_t(0x38800000) );
		const Ty f_h_inf_max     = simd_splat<Ty>(uint32_t(0x477fffff) );
		const Ty f_inf           = simd_splat<Ty>(kFloatExponentMask);
		const Ty h_round_bias    = simd_splat<Ty>(uint32_t(0x00000fff) );
		const Ty h_inf           = simd_splat<Ty>(uint32_t(kHalfExponentMask) );
		const Ty h_qnan          = simd_splat<Ty>(uint32_t(0x00007e00) );
		const Ty h_denorm_e      = simd_splat<Ty>(uint32_t(126) );
		const Ty h_denorm_sa_max = simd_splat<Ty>(uint32_t(25) );
		const Ty one             = simd_splat<Ty>(uint32_t(1) );

		const Ty f_abs           = simd_andc(_a, f_s_mask);
		const Ty h_s             = simd_x32_srl(simd_and(_a, f_s_mask), 16);
		const Ty f_m             = simd_and(f_abs, f_m_mask);
		const Ty f_e             = simd_x32_srl(f_abs, kFloatExponentBitShift);

		const Ty f_rebiased      = simd_u32_sub(f_abs, f_h_rebias);
		const Ty h_m_odd         = simd_and(simd_x32_srl(f_abs, 13), one);
		const Ty f_rounded       = simd_u32_add(f_rebiased, simd_u32_add(h_round_bias, h_m_odd) );
		const Ty h_norm          = simd_x32_srl(f_rounded, 13);

		const Ty f_sig           = simd_or(f_m, f_m_hidden_bit);
		const Ty h_denorm_sa     = simd_u32_min(simd_u32_sub(h_denorm_e, f_e), h_denorm_sa_max);
		const Ty h_denorm_half   = simd_u32_sub(simd_x32_srl(simd_x32_sll(one, h_denorm_sa), 1), one);
		const Ty h_denorm_odd    = simd_and(simd_x32_srl(f_sig, h_denorm_sa), one);
		const Ty f_denorm        = simd_u32_add(f_sig, simd_u32_add(h_denorm_half, h_denorm_odd) );
		const Ty h_denorm        = simd_x32_srl(f_denorm, h_denorm_sa);

		const Ty h_nan           = simd_or(h_qnan, simd_x32_srl(f_m, 13) );

		const Ty is_denorm       = simd_u32_cmplt(f_abs, f_h_norm_min);
		const Ty is_inf          = simd_u32_cmpgt(f_abs, f_h_inf_max);
		const Ty is_nan          = simd_u32_cmpgt(f_abs, f_inf);

		const Ty h_em_denorm     = simd_selb(is_denorm, h_denorm, h_norm);
		const Ty h_em_inf        = simd_selb(is_inf,    h_inf,    h_em_denorm);
		const Ty h_em            = simd_selb(is_nan,    h_nan,    h_em_inf);

		const Ty result          = simd_or(h_s, h_em);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f16_fromf64_ni(Ty _a)
	{
		const Ty d_s_mask        = simd_splat<Ty>(kDoubleSignMask);
		const Ty d_m_mask        = simd_splat<Ty>(kDoubleMantissaMask);
		const Ty d_m_hidden_bit  = simd_splat<Ty>(UINT64_C(0x0010000000000000) );
		const Ty d_h_rebias      = simd_splat<Ty>(UINT64_C(0x3f00000000000000) );
		const Ty d_h_norm_min    = simd_splat<Ty>(UINT64_C(0x3f10000000000000) );
		const Ty d_h_inf_max     = simd_splat<Ty>(UINT64_C(0x40effdffffffffff) );
		const Ty d_inf           = simd_splat<Ty>(kDoubleExponentMask);
		const Ty h_round_bias    = simd_splat<Ty>(UINT64_C(0x000001ffffffffff) );
		const Ty h_inf           = simd_splat<Ty>(uint64_t(kHalfExponentMask) );
		const Ty h_qnan          = simd_splat<Ty>(UINT64_C(0x0000000000007e00) );
		const Ty h_denorm_e      = simd_splat<Ty>(uint64_t(1051) );
		const Ty h_denorm_sa_max = simd_splat<Ty>(uint64_t(54) );
		const Ty one             = simd_splat<Ty>(uint64_t(1) );

		const Ty d_abs           = simd_andc(_a, d_s_mask);
		const Ty h_s             = simd_x64_srl(simd_and(_a, d_s_mask), 48);
		const Ty d_m             = simd_and(d_abs, d_m_mask);
		const Ty d_e             = simd_x64_srl(d_abs, kDoubleExponentShift);

		const Ty d_rebiased      = simd_u64_sub(d_abs, d_h_rebias);
		const Ty h_m_odd         = simd_and(simd_x64_srl(d_abs, 42), one);
		const Ty d_rounded       = simd_u64_add(d_rebiased, simd_u64_add(h_round_bias, h_m_odd) );
		const Ty h_norm          = simd_x64_srl(d_rounded, 42);

		const Ty d_sig           = simd_or(d_m, d_m_hidden_bit);
		const Ty h_denorm_sa     = simd_u64_min(simd_u64_sub(h_denorm_e, d_e), h_denorm_sa_max);
		const Ty h_denorm_half   = simd_u64_sub(simd_x64_srl(simd_x64_sll(one, h_denorm_sa), 1), one);
		const Ty h_denorm_odd    = simd_and(simd_x64_srl(d_sig, h_denorm_sa), one);
		const Ty d_denorm        = simd_u64_add(d_sig, simd_u64_add(h_denorm_half, h_denorm_odd) );
		const Ty h_denorm        = simd_x64_srl(d_denorm, h_denorm_sa);

		const Ty h_nan           = simd_or(h_qnan, simd_x64_srl(d_m, 42) );

		const Ty is_denorm       = simd_u64_cmplt(d_abs, d_h_norm_min);
		const Ty is_inf          = simd_u64_cmpgt(d_abs, d_h_inf_max);
		const Ty is_nan          = simd_u64_cmpgt(d_abs, d_inf);

		const Ty h_em_denorm     = simd_selb(is_denorm, h_denorm, h_norm);
		const Ty h_em_inf        = simd_selb(is_inf,    h_inf,    h_em_denorm);
		const Ty h_em            = simd_selb(is_nan,    h_nan,    h_em_inf);

		const Ty result          = simd_or(h_s, h_em);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f16_tof64_ni(Ty _a)
	{
		const Ty h_e_mask             = simd_splat<Ty>(uint64_t(kHalfExponentMask) );
		const Ty h_m_mask             = simd_splat<Ty>(uint64_t(kHalfMantissaMask) );
		const Ty h_s_mask             = simd_splat<Ty>(uint64_t(kHalfSignMask) );
		const Ty h_d_bias_offset      = simd_splat<Ty>(UINT64_C(0x00000000000fc000) );
		const Ty d_e_mask             = simd_splat<Ty>(kDoubleExponentMask);
		const Ty d_m_mask             = simd_splat<Ty>(kDoubleMantissaMask);
		const Ty h_d_e_denorm_bias    = simd_splat<Ty>(UINT64_C(0x000000000000041b) );
		const Ty h_d_m_denorm_sa_bias = simd_splat<Ty>(UINT64_C(0x000000000000000b) );
		const Ty h_e_mask_minus_one   = simd_splat<Ty>(UINT64_C(0x0000000000007bff) );
		const Ty one                  = simd_splat<Ty>(uint64_t(1) );

		const Ty h_e                  = simd_and(_a, h_e_mask);
		const Ty h_m                  = simd_and(_a, h_m_mask);
		const Ty h_s                  = simd_and(_a, h_s_mask);
		const Ty h_e_d_bias           = simd_u64_add(h_e, h_d_bias_offset);
		const Ty h_m_nlz              = simd_u64_cntlz_ni(h_m);
		const Ty d_s                  = simd_x64_sll(h_s, 48);
		const Ty d_e                  = simd_x64_sll(h_e_d_bias, 42);
		const Ty d_m                  = simd_x64_sll(h_m, 42);
		const Ty d_em                 = simd_or(d_e, d_m);
		const Ty h_d_m_sa             = simd_u64_sub(h_m_nlz, h_d_m_denorm_sa_bias);
		const Ty d_e_denorm_unpacked  = simd_u64_sub(h_d_e_denorm_bias, h_d_m_sa);
		const Ty h_d_m                = simd_x64_sll_ni(h_m, h_d_m_sa);
		const Ty d_m_denorm           = simd_and(h_d_m, d_m_mask);
		const Ty d_e_denorm           = simd_x64_sll(d_e_denorm_unpacked, kDoubleExponentShift);
		const Ty d_em_denorm          = simd_or(d_e_denorm, d_m_denorm);
		const Ty d_em_nan             = simd_or(d_e_mask, d_m);
		const Ty is_e_eqz_msb         = simd_u64_sub(h_e, one);
		const Ty is_m_nez_msb         = simd_i64_neg(h_m);
		const Ty is_e_flagged_msb     = simd_u64_sub(h_e_mask_minus_one, h_e);
		const Ty is_zero_msb          = simd_andc(is_e_eqz_msb, is_m_nez_msb);
		const Ty is_inf_msb           = simd_andc(is_e_flagged_msb, is_m_nez_msb);
		const Ty is_denorm_msb        = simd_and(is_m_nez_msb, is_e_eqz_msb);
		const Ty is_nan_msb           = simd_and(is_e_flagged_msb, is_m_nez_msb);
		const Ty is_zero              = simd_x64_sra(is_zero_msb, 63);
		const Ty is_denorm            = simd_x64_sra(is_denorm_msb, 63);
		const Ty is_inf               = simd_x64_sra(is_inf_msb, 63);
		const Ty is_nan               = simd_x64_sra(is_nan_msb, 63);
		const Ty d_zero_result        = simd_andc(d_em, is_zero);

		const Ty d_denorm_result      = simd_selb(is_denorm, d_em_denorm, d_zero_result);
		const Ty d_inf_result         = simd_selb(is_inf, d_e_mask, d_denorm_result);
		const Ty d_nan_result         = simd_selb(is_nan, d_em_nan, d_inf_result);

		const Ty result               = simd_or(d_s, d_nan_result);
		return result;
	}

	template<typename Ty>
	BX_SIMD_INLINE Ty simd_f16_tof32_ni(Ty _a)
	{
		const Ty h_e_mask             = simd_splat<Ty>(uint32_t(kHalfExponentMask) );
		const Ty h_m_mask             = simd_splat<Ty>(uint32_t(kHalfMantissaMask) );
		const Ty h_s_mask             = simd_splat<Ty>(uint32_t(kHalfSignMask) );
		const Ty h_f_bias_offset      = simd_splat<Ty>(uint32_t(0x0001c000) );
		const Ty f_e_mask             = simd_splat<Ty>(kFloatExponentMask);
		const Ty f_m_mask             = simd_splat<Ty>(kFloatMantissaMask);
		const Ty h_f_e_denorm_bias    = simd_splat<Ty>(uint32_t(0x0000007e) );
		const Ty h_f_m_denorm_sa_bias = simd_splat<Ty>(uint32_t(0x00000008) );
		const Ty h_e_mask_minus_one   = simd_splat<Ty>(uint32_t(0x00007bff) );
		const Ty one                  = simd_splat<Ty>(uint32_t(1) );

		const Ty h_e                  = simd_and(_a, h_e_mask); //
		const Ty h_m                  = simd_and(_a, h_m_mask);
		const Ty h_s                  = simd_and(_a, h_s_mask);
		const Ty h_e_f_bias           = simd_u32_add(h_e, h_f_bias_offset);
		const Ty h_m_nlz              = simd_u32_cntlz_ni(h_m);
		const Ty f_s                  = simd_x32_sll(h_s, 16);
		const Ty f_e                  = simd_x32_sll(h_e_f_bias, 13);
		const Ty f_m                  = simd_x32_sll(h_m, 13);
		const Ty f_em                 = simd_or(f_e, f_m);
		const Ty h_f_m_sa             = simd_u32_sub(h_m_nlz, h_f_m_denorm_sa_bias);
		const Ty f_e_denorm_unpacked  = simd_u32_sub(h_f_e_denorm_bias, h_f_m_sa);
		const Ty h_f_m                = simd_x32_sll_ni(h_m, h_f_m_sa);
		const Ty f_m_denorm           = simd_and(h_f_m, f_m_mask);
		const Ty f_e_denorm           = simd_x32_sll(f_e_denorm_unpacked, kFloatExponentBitShift);
		const Ty f_em_denorm          = simd_or(f_e_denorm, f_m_denorm);
		const Ty f_em_nan             = simd_or(f_e_mask, f_m);
		const Ty is_e_eqz_msb         = simd_u32_sub(h_e, one);
		const Ty is_m_nez_msb         = simd_i32_neg(h_m);
		const Ty is_e_flagged_msb     = simd_u32_sub(h_e_mask_minus_one, h_e);
		const Ty is_zero_msb          = simd_andc(is_e_eqz_msb, is_m_nez_msb);
		const Ty is_inf_msb           = simd_andc(is_e_flagged_msb, is_m_nez_msb);
		const Ty is_denorm_msb        = simd_and(is_m_nez_msb, is_e_eqz_msb);
		const Ty is_nan_msb           = simd_and(is_e_flagged_msb, is_m_nez_msb);
		const Ty is_zero              = simd_x32_sra(is_zero_msb, 31);
		const Ty f_zero_result        = simd_andc(f_em, is_zero);

		const Ty f_denorm_result      = simd_sels(is_denorm_msb, f_em_denorm, f_zero_result); //
		const Ty f_inf_result         = simd_sels(is_inf_msb, f_e_mask, f_denorm_result);
		const Ty f_nan_result         = simd_sels(is_nan_msb, f_em_nan, f_inf_result);

		const Ty result               = simd_or(f_s, f_nan_result);
		return result;
	}

} // namespace bx
