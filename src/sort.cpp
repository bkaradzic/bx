/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include <bx/sort.h>

namespace bx
{
	namespace
	{
		struct SortRange
		{
			uint8_t* data;
			uint32_t num;
		};

		void* sortMedianOf3(void* _aa, void* _bb, void* _cc, const ComparisonFn _fn)
		{
			if (0 > _fn(_aa, _bb) )
			{
				if (0 > _fn(_bb, _cc) )
				{
					return _bb;
				}

				return 0 > _fn(_aa, _cc) ? _cc : _aa;
			}

			if (0 > _fn(_aa, _cc) )
			{
				return _aa;
			}

			return 0 > _fn(_bb, _cc) ? _cc : _bb;
		}

		void sortSwapRange(uint8_t* _aa, uint8_t* _bb, uint32_t _num, uint32_t _stride)
		{
			for (uint32_t ii = 0; ii < _num; ++ii)
			{
				swap(&_aa[ii*_stride], &_bb[ii*_stride], _stride);
			}
		}

	} // namespace

	void quickSort(void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		constexpr uint32_t kMaxDepth   = 32;
		constexpr uint32_t kNintherMin = 40;
		SortRange stack[kMaxDepth];
		uint32_t depth = 0;

		uint8_t* data = (uint8_t*)_data;
		uint32_t num  = _num;

		for (;;)
		{
			if (2 > num)
			{
				if (0 == depth)
				{
					return;
				}

				--depth;
				data = stack[depth].data;
				num  = stack[depth].num;
				continue;
			}

			uint8_t* first  = data;
			uint8_t* middle = &data[(num/2)*_stride];
			uint8_t* last   = &data[(num-1)*_stride];

			if (kNintherMin < num)
			{
				const uint32_t step = (num/8)*_stride;
				first  = (uint8_t*)sortMedianOf3(first,         first + step,  first + 2*step, _fn);
				middle = (uint8_t*)sortMedianOf3(middle - step, middle,        middle + step,  _fn);
				last   = (uint8_t*)sortMedianOf3(last - 2*step, last - step,   last,           _fn);
			}

			uint8_t* median = (uint8_t*)sortMedianOf3(first, middle, last, _fn);
			swap(data, median, _stride);

			uint32_t pa = 1;
			uint32_t pb = 1;
			uint32_t pc = num - 1;
			uint32_t pd = num - 1;

			for (;;)
			{
				for (; pb <= pc; ++pb)
				{
					const int32_t result = _fn(&data[pb*_stride], data);

					if (0 < result)
					{
						break;
					}

					if (0 == result)
					{
						swap(&data[pa*_stride], &data[pb*_stride], _stride);
						++pa;
					}
				}

				for (; pb <= pc; --pc)
				{
					const int32_t result = _fn(&data[pc*_stride], data);

					if (0 > result)
					{
						break;
					}

					if (0 == result)
					{
						swap(&data[pc*_stride], &data[pd*_stride], _stride);
						--pd;
					}
				}

				if (pb > pc)
				{
					break;
				}

				swap(&data[pb*_stride], &data[pc*_stride], _stride);
				++pb;
				--pc;
			}

			const uint32_t numLower     = pb - pa;
			const uint32_t numUpper     = pd - pc;
			const uint32_t numMoveLower = min(pa, numLower);
			const uint32_t numMoveUpper = min(numUpper, num - pd - 1);

			sortSwapRange(data,              &data[(pb  - numMoveLower)*_stride], numMoveLower, _stride);
			sortSwapRange(&data[pb*_stride], &data[(num - numMoveUpper)*_stride], numMoveUpper, _stride);

			const SortRange lower      = { data,                           numLower };
			const SortRange upper      = { &data[(num - numUpper)*_stride], numUpper };
			const bool      lowerFirst = lower.num < upper.num;
			const SortRange later      = lowerFirst ? upper : lower;
			const SortRange now        = lowerFirst ? lower : upper;

			if (2 <= later.num)
			{
				BX_ASSERT(depth < kMaxDepth, "quickSort: ranges nested deeper than %d.", kMaxDepth);
				stack[depth++] = later;
			}

			data = now.data;
			num  = now.num;
		}
	}

	bool isSorted(const void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		const uint8_t* data = (uint8_t*)_data;

		for (uint32_t ii = 1; ii < _num; ++ii)
		{
			int32_t result = _fn(&data[(ii-1)*_stride], &data[ii*_stride]);

			if (0 < result)
			{
				return false;
			}
		}

		return true;
	}

	uint32_t unique(void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		if (0 == _num)
		{
			return 0;
		}

		uint8_t* data = (uint8_t*)_data;

		uint32_t last = 0;

		for (uint32_t ii = 1; ii < _num; ++ii)
		{
			int32_t result = _fn(&data[last*_stride], &data[ii*_stride]);
			BX_ASSERT(0 >= result, "Performing unique on non-sorted array (ii %d, last %d)!", ii, last);

			if (0 > result)
			{
				last++;
				swap(&data[last*_stride], &data[ii*_stride], _stride);
			}
		}

		return last+1;
	}

	uint32_t lowerBound(const void* _key, const void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		uint32_t offset = 0;
		const uint8_t* data = (uint8_t*)_data;

		for (uint32_t ll = _num; offset < ll;)
		{
			const uint32_t idx = (offset + ll) / 2;

			int32_t result = _fn(_key, &data[idx * _stride]);

			if (result <= 0)
			{
				ll = idx;
			}
			else
			{
				offset = idx + 1;
			}
		}

		return offset;
	}

	uint32_t upperBound(const void* _key, const void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		uint32_t offset = 0;
		const uint8_t* data = (uint8_t*)_data;

		for (uint32_t ll = _num; offset < ll;)
		{
			const uint32_t idx = (offset + ll) / 2;

			int32_t result = _fn(_key, &data[idx * _stride]);

			if (result < 0)
			{
				ll = idx;
			}
			else
			{
				offset = idx + 1;
			}
		}

		return offset;
	}

	int32_t binarySearch(const void* _key, const void* _data, uint32_t _num, uint32_t _stride, const ComparisonFn _fn)
	{
		uint32_t offset = 0;
		const uint8_t* data = (uint8_t*)_data;

		for (uint32_t ll = _num; offset < ll;)
		{
			const uint32_t idx = (offset + ll) / 2;

			int32_t result = _fn(_key, &data[idx * _stride]);

			if (result < 0)
			{
				ll = idx;
			}
			else if (result > 0)
			{
				offset = idx + 1;
			}
			else
			{
				return idx;
			}
		}

		return ~offset;
	}

} // namespace bx

