/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/simd_t.h>

TEST_CASE("uint32_part", "[simd_t]")
{
	REQUIRE(UINT32_C(0x55555555) == bx::simd32_x32_part1by1(bx::simd32_splat(uint32_t(UINT16_MAX))).u32 );
	REQUIRE(UINT32_C(0x09249249) == bx::simd32_x32_part1by2(bx::simd32_splat(uint32_t(0x3ff))).u32 );
}

TEST_CASE("uint32_splat", "[simd_t]")
{
	REQUIRE(UINT32_C(0x01010101) == bx::simd32_splat(uint8_t(0x01)).u32 );
	REQUIRE(UINT32_C(0x55555555) == bx::simd32_splat(uint8_t(0x55)).u32 );
	REQUIRE(UINT32_C(0x13891389) == bx::simd32_splat(uint16_t(0x1389)).u32 );
}

TEST_CASE("uint64_splat", "[simd_t]")
{
	REQUIRE(UINT64_C(0x0101010101010101) == bx::simd64_splat(uint8_t(0x01)).u64 );
	REQUIRE(UINT64_C(0x5555555555555555) == bx::simd64_splat(uint8_t(0x55)).u64 );
	REQUIRE(UINT32_C(0x1389138913891389) == bx::simd64_splat(uint16_t(0x1389)).u64 );
	REQUIRE(UINT32_C(0x1506138915061389) == bx::simd64_splat(uint32_t(0x15061389)).u64 );
}

TEST_CASE("uint32_gcd", "[simd_t]")
{
	REQUIRE(1 == bx::simd32_u32_gcd(bx::simd32_splat(uint32_t(13)), bx::simd32_splat(uint32_t(89))).u32 );
	REQUIRE(3 == bx::simd32_u32_gcd(bx::simd32_splat(uint32_t( 3)), bx::simd32_splat(uint32_t( 9))).u32 );
	REQUIRE(8 == bx::simd32_u32_gcd(bx::simd32_splat(uint32_t( 8)), bx::simd32_splat(uint32_t(64))).u32 );
	REQUIRE(9 == bx::simd32_u32_gcd(bx::simd32_splat(uint32_t(18)), bx::simd32_splat(uint32_t(81))).u32 );
}

TEST_CASE("uint32_lcm", "[simd_t]")
{
	REQUIRE(1157 == bx::simd32_u32_lcm(bx::simd32_splat(uint32_t(13)), bx::simd32_splat(uint32_t(89))).u32 );
	REQUIRE(   9 == bx::simd32_u32_lcm(bx::simd32_splat(uint32_t( 3)), bx::simd32_splat(uint32_t( 9))).u32 );
	REQUIRE(  48 == bx::simd32_u32_lcm(bx::simd32_splat(uint32_t( 6)), bx::simd32_splat(uint32_t(16))).u32 );
	REQUIRE(  80 == bx::simd32_u32_lcm(bx::simd32_splat(uint32_t(16)), bx::simd32_splat(uint32_t(20))).u32 );
}

TEST_CASE("toHalf/fromHalf", "[simd_t]")
{
	for (uint32_t ii = 0; ii < 0x7c00; ++ii)
	{
		const uint16_t orig = uint16_t(ii);
		const float    htf = bx::fromHalf<float>(orig);
		const uint16_t hff = bx::toHalf(htf);
		REQUIRE(orig == hff);
	}

	for (uint32_t ii = 0x8000; ii < 0xfc00; ++ii)
	{
		const uint16_t orig = uint16_t(ii);
		const float    htf = bx::fromHalf<float>(orig);
		const uint16_t hff = bx::toHalf(htf);
		REQUIRE(orig == hff);
	}

	for (uint32_t ii = 0; ii < 0x10000; ++ii)
	{
		const uint16_t orig = uint16_t(ii);
		REQUIRE(bx::toHalf(bx::fromHalf<float>(orig) ) == bx::toHalf(bx::fromHalf<double>(orig) ) );
	}
}

TEST_CASE("toHalf rounding", "[simd_t]")
{
	struct { uint32_t bits; uint16_t half; } const rows[] =
	{
		{ 0x3f801000, 0x3c00 },
		{ 0x3f803000, 0x3c02 },
		{ 0x3f801001, 0x3c01 },
		{ 0x477fe000, 0x7bff },
		{ 0x477ff000, 0x7c00 },
		{ 0x47900000, 0x7c00 },
		{ 0xc7900000, 0xfc00 },
		{ 0x7f800000, 0x7c00 },
		{ 0x33000000, 0x0000 },
		{ 0x33000001, 0x0001 },
		{ 0x33c00000, 0x0002 },
		{ 0x387ff000, 0x0400 },
		{ 0x03d00000, 0x0000 },
		{ 0x7f800001, 0x7e00 },
		{ 0xffc00000, 0xfe00 },
	};

	for (const auto& row : rows)
	{
		REQUIRE(row.half == bx::toHalf(bx::bitCast<float>(row.bits) ) );
		REQUIRE(row.half == uint16_t(bx::simd_f16_fromf32(bx::simd32_splat(row.bits) ).u32) );
		REQUIRE(row.half == bx::toHalf(double(bx::bitCast<float>(row.bits) ) ) );
	}
}

TEST_CASE("fromHalf double", "[simd_t]")
{
	for (uint32_t ii = 0; ii < 0x10000; ++ii)
	{
		const uint16_t half = uint16_t(ii);
		const uint64_t sign = uint64_t(half & 0x8000) << 48;
		const uint64_t exponent = (half >> 10) & 0x1f;
		const uint64_t mantissa = half & 0x3ff;

		uint64_t bits = sign;

		if (31 == exponent)
		{
			bits |= bx::kDoubleExponentMask | (mantissa << 42);
		}
		else if (0 != exponent)
		{
			bits |= ( (exponent + 1008) << 52) | (mantissa << 42);
		}
		else if (0 != mantissa)
		{
			const double value = bx::ldexp(double(mantissa), -24);
			bits |= bx::bitCast<uint64_t>(value);
		}

		REQUIRE(bits == bx::bitCast<uint64_t>(bx::fromHalf<double>(half) ) );
	}
}

TEST_CASE("toHalf double rounding", "[simd_t]")
{
	struct { uint64_t bits; uint16_t half; } const rows[] =
	{
		{ UINT64_C(0x3ff0020000000000), 0x3c00 },
		{ UINT64_C(0x3ff0020000010000), 0x3c01 },
		{ UINT64_C(0x3ff0060000000000), 0x3c02 },
		{ UINT64_C(0x40effc0000000000), 0x7bff },
		{ UINT64_C(0x40effdffffffffff), 0x7bff },
		{ UINT64_C(0x40effe0000000000), 0x7c00 },
		{ UINT64_C(0xc0f0000000000000), 0xfc00 },
		{ UINT64_C(0x7ff0000000000000), 0x7c00 },
		{ UINT64_C(0x3e70000000000000), 0x0001 },
		{ UINT64_C(0x3e60000000000000), 0x0000 },
		{ UINT64_C(0x3e60000000000001), 0x0001 },
		{ UINT64_C(0x3e78000000000000), 0x0002 },
		{ UINT64_C(0x3f0ffc0000000000), 0x0400 },
		{ UINT64_C(0x0000000000000001), 0x0000 },
		{ UINT64_C(0x8000000000000000), 0x8000 },
		{ UINT64_C(0x7ff8000000000000), 0x7e00 },
		{ UINT64_C(0x7ff0000000000001), 0x7e00 },
		{ UINT64_C(0x7ff0040000000000), 0x7e01 },
		{ UINT64_C(0xfff8000000000000), 0xfe00 },
	};

	for (const auto& row : rows)
	{
		REQUIRE(row.half == bx::toHalf(bx::bitCast<double>(row.bits) ) );
	}

	for (uint64_t ii = 0; ii < UINT64_C(0x100000000); ii += 0x1001)
	{
		const float value = bx::bitCast<float>(uint32_t(ii) );
		REQUIRE(bx::toHalf(value) == bx::toHalf(double(value) ) );
	}
}

TEST_CASE("uint32_testpow2", "[simd_t]")
{
	uint32_t shift = 0;
	uint32_t nextpow2 = bx::simd32_u32_nextpow2(bx::simd32_splat(uint32_t(1))).u32;

	for (uint32_t ii = 1; ii < 1<<24; ++ii)
	{
		REQUIRE(nextpow2 == bx::simd32_u32_nextpow2(bx::simd32_splat(ii)).u32 );

		if (bx::simd32_u32_testpow2(bx::simd32_splat(ii)).u32 )
		{
			REQUIRE(ii == 1u << shift);
			++shift;

			REQUIRE(ii == nextpow2);
			nextpow2 = bx::simd32_u32_nextpow2(bx::simd32_splat(ii+1)).u32;
		}
	}
}

TEST_CASE("uint32_roX", "[simd_t]")
{
	REQUIRE(bx::simd32_x32_rol(bx::simd32_splat(uint32_t(0x80000000)), 1).u32 == 1);
	REQUIRE(bx::simd32_x32_ror(bx::simd32_splat(uint32_t(1)), 1).u32 == 0x80000000);
}

TEST_CASE("uint64_roX", "[simd_t]")
{
	REQUIRE(bx::simd64_x64_rol(bx::simd64_splat(uint64_t(0x8000000000000000)), 1).u64 == 1);
	REQUIRE(bx::simd64_x64_ror(bx::simd64_splat(uint64_t(1)), 1).u64 == 0x8000000000000000);
}
