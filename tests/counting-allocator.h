/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_TEST_COUNTING_ALLOCATOR_H_HEADER_GUARD
#define BX_TEST_COUNTING_ALLOCATOR_H_HEADER_GUARD

#include <bx/allocators.h>

// For AllocatorI wrap it in bx::IntrusiveBlkAllocatorT.
struct CountingAllocator : public bx::AllocatorBlkI
{
	bx::Blk reallocImpl(bx::Blk&& _blk, size_t _size, size_t _alignment) override
	{
		const bx::AllocatorOp::Enum op = bx::getAllocatorOp(_blk, _size, _alignment);

		if (bx::AllocatorOp::Allocate == op)
		{
			++m_numAllocs;
		}
		else if (bx::AllocatorOp::Free == op)
		{
			++m_numFrees;
		}

		return m_crt.realloc(bx::move(_blk), _size, _alignment);
	}

	bool owns(const bx::Blk& _blk) override
	{
		return m_crt.owns(_blk);
	}

	bool isCpuAccessible() const override
	{
		return true;
	}

	int32_t getNumLive() const
	{
		return int32_t(m_numAllocs - m_numFrees);
	}

	uint32_t         m_numAllocs = 0;
	uint32_t         m_numFrees  = 0;
	bx::CrtAllocator m_crt;
};

#endif // BX_TEST_COUNTING_ALLOCATOR_H_HEADER_GUARD
