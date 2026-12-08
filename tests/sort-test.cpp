/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/bx.h>
#include <bx/math.h>
#include <bx/sort.h>
#include <bx/string.h>
#include <bx/rng.h>

TEST_CASE("quickSort", "[sort]")
{
	const char* str[] =
	{
		"jabuka",
		"kruska",
		"malina",
		"jagoda",
	};

	REQUIRE(!bx::isSorted(str, BX_COUNTOF(str) ) );

	bx::quickSort(str, BX_COUNTOF(str) );

	REQUIRE(0 == bx::strCmp(str[0], "jabuka") );
	REQUIRE(0 == bx::strCmp(str[1], "jagoda") );
	REQUIRE(0 == bx::strCmp(str[2], "kruska") );
	REQUIRE(0 == bx::strCmp(str[3], "malina") );

	REQUIRE(bx::isSorted(str, BX_COUNTOF(str) ) );

	int8_t byte[128];
	bx::RngMwc rng;
	for (uint32_t ii = 0; ii < BX_COUNTOF(byte); ++ii)
	{
		byte[ii] = rng.gen()&0xff;
	}

	REQUIRE(!bx::isSorted(byte, BX_COUNTOF(byte) ) );

	bx::quickSort(byte, BX_COUNTOF(byte) );

	for (uint32_t ii = 1; ii < BX_COUNTOF(byte); ++ii)
	{
		REQUIRE(byte[ii-1] <= byte[ii]);
	}

	REQUIRE(bx::isSorted(byte, BX_COUNTOF(byte) ) );
}

namespace
{
	constexpr uint32_t kNumSortValues = 1<<16;

	uint32_t s_numCompares;

	int32_t compareCounted(const void* _lhs, const void* _rhs)
	{
		++s_numCompares;
		return bx::compareAscending<uint32_t>(_lhs, _rhs);
	}

	void fillSortValues(uint32_t* _values, uint32_t _num, uint32_t _pattern)
	{
		bx::RngMwc rng;

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			switch (_pattern)
			{
			case 0:  _values[ii] = ii;                                     break;
			case 1:  _values[ii] = _num - ii;                              break;
			case 2:  _values[ii] = 7;                                      break;
			case 3:  _values[ii] = ii < _num/2 ? ii : _num - ii;           break;
			case 4:  _values[ii] = rng.gen() % 16;                         break;
			default: _values[ii] = rng.gen();                              break;
			}
		}
	}

} // namespace

TEST_CASE("quickSort sorted, reversed, equal, organ pipe, few distinct and random: n log n compares, no deep recursion", "[sort]")
{
	static uint32_t s_values[kNumSortValues];

	const char* patterns[] = { "sorted", "reversed", "equal", "organ pipe", "few distinct", "random" };

	for (uint32_t pattern = 0; pattern < BX_COUNTOF(patterns); ++pattern)
	{
		fillSortValues(s_values, kNumSortValues, pattern);

		s_numCompares = 0;
		bx::quickSort(s_values, kNumSortValues, sizeof(uint32_t), compareCounted);

		INFO(patterns[pattern] << ": " << s_numCompares << " compares");
		REQUIRE(bx::isSorted(s_values, kNumSortValues) );
		CHECK(s_numCompares < 4*kNumSortValues*bx::floorLog2(kNumSortValues) );
	}
}

TEST_CASE("quickSort-bench", "[.][!benchmark]")
{
	static uint32_t s_source[kNumSortValues];
	static uint32_t s_values[kNumSortValues];

	const char* patterns[] = { "sorted", "reversed", "equal", "organ pipe", "few distinct", "random" };

	for (uint32_t pattern = 0; pattern < BX_COUNTOF(patterns); ++pattern)
	{
		fillSortValues(s_source, kNumSortValues, pattern);

		BENCHMARK(patterns[pattern])
		{
			bx::memCopy(s_values, s_source, sizeof(s_values) );
			bx::quickSort(s_values, kNumSortValues);
			return s_values[kNumSortValues/2];
		};
	}
}

namespace
{
	struct KeyedRow
	{
		uint32_t key;
		uint32_t value;
	};

	constexpr KeyedRow s_dense[] =
	{
		{ 0, 10 },
		{ 1, 11 },
		{ 2, 12 },
		{ 3, 13 },
	};

	constexpr KeyedRow s_repeated[] =
	{
		{ 0, 10 },
		{ 1, 11 },
		{ 1, 12 },
		{ 3, 13 },
	};

	constexpr bool keyLess(const KeyedRow& _lhs, const KeyedRow& _rhs)
	{
		return _lhs.key < _rhs.key;
	}

	constexpr bool keyLessEqual(const KeyedRow& _lhs, const KeyedRow& _rhs)
	{
		return _lhs.key <= _rhs.key;
	}

} // namespace

TEST_CASE("isSorted with a less function", "[sort]")
{
	STATIC_REQUIRE( bx::isSorted(s_dense,    BX_COUNTOF(s_dense),    keyLess) );
	STATIC_REQUIRE( bx::isSorted(s_repeated, BX_COUNTOF(s_repeated), keyLess) );
	STATIC_REQUIRE( bx::isSorted(s_dense,    BX_COUNTOF(s_dense),    keyLessEqual) );
	STATIC_REQUIRE(!bx::isSorted(s_repeated, BX_COUNTOF(s_repeated), keyLessEqual) );
	STATIC_REQUIRE( bx::isSorted(s_dense, 0, keyLess) );
	STATIC_REQUIRE( bx::isSorted(s_dense, 1, keyLess) );

	int32_t data[] = { 3, 1, 2 };
	const uint32_t num = BX_COUNTOF(data);

	REQUIRE(!bx::isSorted(data, num, [](const int32_t& _lhs, const int32_t& _rhs) { return _lhs < _rhs; }) );

	bx::quickSort(data, num);

	REQUIRE( bx::isSorted(data, num, [](const int32_t& _lhs, const int32_t& _rhs) { return _lhs < _rhs; }) );
	REQUIRE( bx::isSorted(data, num, bx::compareAscending<int32_t>) );
	REQUIRE(!bx::isSorted(data, num, bx::compareDescending<int32_t>) );
}

TEST_CASE("binarySearch", "[sort]")
{
	const char* str[] =
	{
		"jabuka",
		"kruska",
		"malina",
		"jagoda",
	};

	REQUIRE(!bx::isSorted(str, BX_COUNTOF(str) ) );

	bx::quickSort(str, BX_COUNTOF(str) );
	REQUIRE(bx::isSorted(str, BX_COUNTOF(str) ) );

	auto bsearchStrCmpFn = [](const void* _lhs, const void* _rhs)
	{
		const char* lhs = (const char*)_lhs;
		const char* rhs = *(const char**)_rhs;
		return bx::strCmp(lhs, rhs);
	};

	REQUIRE(~4 == bx::binarySearch("sljiva", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 0 == bx::binarySearch("jabuka", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 1 == bx::binarySearch("jagoda", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 2 == bx::binarySearch("kruska", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 3 == bx::binarySearch("malina", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE(~3 == bx::binarySearch("kupina", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );

	REQUIRE( 0 == bx::lowerBound("jabuka", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 1 == bx::upperBound("jabuka", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );

	REQUIRE( 1 == bx::lowerBound("jagoda", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 2 == bx::upperBound("jagoda", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );

	REQUIRE( 2 == bx::lowerBound("kruska", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 3 == bx::upperBound("kruska", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );

	REQUIRE( 3 == bx::lowerBound("malina", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
	REQUIRE( 4 == bx::upperBound("malina", str, BX_COUNTOF(str), sizeof(str[0]), bsearchStrCmpFn) );
}

TEST_CASE("unique", "[sort]")
{
	//                   0    1    2    3    4    5    6    7    8    9   10   11   12   13 | 14
	int32_t test[] = { 100, 101, 101, 101, 103, 104, 105, 105, 105, 106, 106, 107, 108, 109 };
	REQUIRE(bx::isSorted(test, BX_COUNTOF(test) ) );

	REQUIRE(0 == bx::unique(test, 0) );
	REQUIRE(1 == bx::unique(test, 1) );

	REQUIRE(2 == bx::unique(test, 4) );
	bx::quickSort(test, BX_COUNTOF(test) );

	REQUIRE(3 == bx::unique(test, 5) );
	bx::quickSort(test, BX_COUNTOF(test) );

	uint32_t last = bx::unique(test, BX_COUNTOF(test) );
	REQUIRE(9 == last);

	REQUIRE(9 == bx::unique(test, last) );
}

TEST_CASE("lowerBound, upperBound int32_t", "[sort]")
{
	//                         0    1    2    3    4    5    6    7    8    9   10   11   12   13 | 14
	const int32_t test[] = { 100, 101, 101, 101, 103, 104, 105, 105, 105, 106, 106, 107, 108, 109 };
	REQUIRE(bx::isSorted(test, BX_COUNTOF(test) ) );

	const uint32_t resultLowerBound[] = { 0, 1, 4, 4, 5, 6,  9, 11, 12, 13 };
	const uint32_t resultUpperBound[] = { 1, 4, 4, 5, 6, 9, 11, 12, 13, 14 };

	STATIC_REQUIRE(10 == BX_COUNTOF(resultLowerBound) );
	STATIC_REQUIRE(10 == BX_COUNTOF(resultUpperBound) );

	for (int32_t key = test[0], keyMax = test[BX_COUNTOF(test)-1], ii = 0; key <= keyMax; ++key, ++ii)
	{
		REQUIRE(resultLowerBound[ii] == bx::lowerBound(key, test, BX_COUNTOF(test) ) );
		REQUIRE(resultUpperBound[ii] == bx::upperBound(key, test, BX_COUNTOF(test) ) );
	}
}

template<typename Ty>
int32_t compareAscendingTest(const Ty& _lhs, const Ty& _rhs)
{
	return bx::compareAscending<Ty>(&_lhs, &_rhs);
}

template<typename Ty>
int32_t compareDescendingTest(const Ty& _lhs, const Ty& _rhs)
{
	return bx::compareDescending<Ty>(&_lhs, &_rhs);
}

template<typename Ty>
void compareTest(const Ty& _min, const Ty& _max)
{
	REQUIRE(_min < _max);

	REQUIRE(-1 == compareAscendingTest<Ty>(bx::min<Ty>(), bx::max<Ty>() ) );
	REQUIRE(-1 == compareAscendingTest<Ty>(Ty(0),         bx::max<Ty>() ) );
	REQUIRE( 0 == compareAscendingTest<Ty>(bx::min<Ty>(), bx::min<Ty>() ) );
	REQUIRE( 0 == compareAscendingTest<Ty>(bx::max<Ty>(), bx::max<Ty>() ) );
	REQUIRE( 1 == compareAscendingTest<Ty>(bx::max<Ty>(), Ty(0)         ) );
	REQUIRE( 1 == compareAscendingTest<Ty>(bx::max<Ty>(), bx::min<Ty>() ) );

	REQUIRE(-1 == compareAscendingTest<Ty>(_min, _max) );
	REQUIRE( 0 == compareAscendingTest<Ty>(_min, _min) );
	REQUIRE( 0 == compareAscendingTest<Ty>(_max, _max) );
	REQUIRE( 1 == compareAscendingTest<Ty>(_max, _min) );

	REQUIRE( 1 == compareDescendingTest<Ty>(_min, _max) );
	REQUIRE( 0 == compareDescendingTest<Ty>(_min, _min) );
	REQUIRE( 0 == compareDescendingTest<Ty>(_max, _max) );
	REQUIRE(-1 == compareDescendingTest<Ty>(_max, _min) );
}

TEST_CASE("ComparisonFn", "[sort]")
{
	compareTest< int8_t>(  -13,   89);
	compareTest<int16_t>(-1389, 1389);
	compareTest<int32_t>(-1389, 1389);
	compareTest<int64_t>(-1389, 1389);

	compareTest< uint8_t>(  13,   89);
	compareTest<uint16_t>(  13, 1389);
	compareTest<uint32_t>(  13, 1389);
	compareTest<uint64_t>(  13, 1389);

	compareTest< float>(-13.89f, 1389.0f);
	compareTest<double>(-13.89f, 1389.0f);
}

#include <bx/allocator.h>
#include <bx/array.h>

namespace
{
	struct Item
	{
		uint32_t key;
		uint32_t seq;
	};

	bool byKey(const Item& _a, const Item& _b)
	{
		return _a.key < _b.key;
	}

	// Minimal contiguous container with `empty`, `size` and `operator[]`.
	struct ItemContainer
	{
		bool empty() const
		{
			return items.isEmpty();
		}

		uint32_t size() const
		{
			return items.getCount();
		}

		Item& operator[](uint32_t _idx)
		{
			return items[_idx];
		}

		void push_back(const Item& _item)
		{
			items.add(_item);
		}

		bx::ArrayT<Item> items;
	};

	// Holds a pointer into itself, so it survives only when moved by assignment.
	struct Named
	{
		Named()
			: key(0)
			, name(text)
		{
			text[0] = '\0';
		}

		Named(const Named& _rhs)
			: key(_rhs.key)
			, name(text)
		{
			bx::memCopy(text, _rhs.text, sizeof(text) );
		}

		Named& operator=(const Named& _rhs)
		{
			key = _rhs.key;
			bx::memCopy(text, _rhs.text, sizeof(text) );
			return *this;
		}

		uint32_t    key;
		char        text[64];
		const char* name;
	};

	void makeItems(ItemContainer& _items, uint32_t _num, uint32_t _numKeys)
	{
		uint32_t rng = 12345;
		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			rng = rng*1664525 + 1013904223;
			const Item item =
			{
				.key = (rng >> 16) % _numKeys,
				.seq = ii,
			};

			_items.push_back(item);
		}
	}

	void checkSortedAndStable(ItemContainer& _items)
	{

		const uint32_t num = _items.size();
		bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), _items, byKey);

		REQUIRE(num == _items.size() );

		for (uint32_t ii = 1; ii < num; ++ii)
		{
			REQUIRE(_items[ii-1].key <= _items[ii].key);

			if (_items[ii-1].key == _items[ii].key)
			{
				REQUIRE(_items[ii-1].seq < _items[ii].seq);
			}
		}
	}

} // namespace

TEST_CASE("insertionSort", "[sort]")
{
	Item items[] =
	{
		{ 3, 0 }, { 1, 1 }, { 3, 2 }, { 0, 3 }, { 1, 4 }, { 3, 5 },
	};

	bx::insertionSort(items, BX_COUNTOF(items), byKey);

	const uint32_t expectedKey[] = { 0, 1, 1, 3, 3, 3 };
	const uint32_t expectedSeq[] = { 3, 1, 4, 0, 2, 5 };
	for (uint32_t ii = 0; ii < BX_COUNTOF(items); ++ii)
	{
		REQUIRE(expectedKey[ii] == items[ii].key);
		REQUIRE(expectedSeq[ii] == items[ii].seq);
	}

	bx::insertionSort(items, 0, byKey);
	bx::insertionSort(items, 1, byKey);
	REQUIRE(0 == items[0].key);
}

TEST_CASE("stableSort is stable across the insertion/merge threshold", "[sort]")
{
	const uint32_t sizes[] = { 0, 1, 2, 3, 31, 32, 33, 63, 64, 65, 127, 128, 129, 1000 };

	for (uint32_t ii = 0; ii < BX_COUNTOF(sizes); ++ii)
	{
		ItemContainer items;
		makeItems(items, sizes[ii], 4);
		checkSortedAndStable(items);
	}
}

TEST_CASE("stableSort handles degenerate orderings", "[sort]")
{

	{
		ItemContainer items;
		for (uint32_t ii = 0; ii < 100; ++ii)
		{
			const Item item = { ii, ii };
			items.push_back(item);
		}

		checkSortedAndStable(items);
		REQUIRE(0  == items[0].key);
		REQUIRE(99 == items[99].key);
	}

	{
		ItemContainer items;
		for (uint32_t ii = 0; ii < 100; ++ii)
		{
			const Item item = { 100-ii, ii };
			items.push_back(item);
		}

		bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), items, byKey);
		for (uint32_t ii = 1; ii < 100; ++ii)
		{
			REQUIRE(items[ii-1].key < items[ii].key);
		}
	}

	{
		ItemContainer items;
		for (uint32_t ii = 0; ii < 100; ++ii)
		{
			const Item item = { 7, ii };
			items.push_back(item);
		}

		bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), items, byKey);
		for (uint32_t ii = 0; ii < 100; ++ii)
		{
			REQUIRE(ii == items[ii].seq);
		}
	}
}

TEST_CASE("stableSort moves elements by assignment", "[sort]")
{
	constexpr uint32_t kNum = 200;
	const bx::StringView prefix("a-long-name-that-holds-a-pointer-into-itself-");


	Named items[kNum];
	for (uint32_t ii = 0; ii < kNum; ++ii)
	{
		items[ii].key = (kNum - ii) % 10;
		bx::snprintf(items[ii].text, sizeof(items[ii].text), "%S%d", &prefix, ii%10);
	}

	bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), items, kNum, [](const Named& _a, const Named& _b) { return _a.key < _b.key; });

	for (uint32_t ii = 1; ii < kNum; ++ii)
	{
		REQUIRE(items[ii-1].key <= items[ii].key);
	}

	for (uint32_t ii = 0; ii < kNum; ++ii)
	{
		REQUIRE(items[ii].name == items[ii].text);
		REQUIRE(prefix.getLength() + 1 == bx::strLen(items[ii].name) );
		REQUIRE(0 == bx::memCmp(items[ii].name, prefix.getPtr(), prefix.getLength() ) );
	}
}

TEST_CASE("stableSort handles empty and single-element containers", "[sort]")
{

	ItemContainer empty;
	bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), empty, byKey);
	REQUIRE(empty.empty() );

	ItemContainer one;
	const Item item = { 42, 0 };
	one.push_back(item);
	bx::stableSort(bx::getDefaultAllocatorBlk()->getHandle(), one, byKey);
	REQUIRE(1  == one.size() );
	REQUIRE(42 == one[0].key);
}
