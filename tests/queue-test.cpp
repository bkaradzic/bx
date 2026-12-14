/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include "counting-allocator.h"
#include <bx/spscqueue.h>
#include <bx/mpscqueue.h>

void* bitsToPtr(uintptr_t _ui)
{
	union { uintptr_t ui; void* ptr; } cast = { _ui };
	return cast.ptr;
}

uintptr_t ptrToBits(void* _ptr)
{
	union { void* ptr; uintptr_t ui; } cast = { _ptr };
	return cast.ui;
}

TEST_CASE("SpSc", "")
{
	bx::SpScUnboundedQueue queue(bx::getDefaultAllocatorBlk()->getHandle() );
	queue.push(bitsToPtr(0xdeadbeef) );
	REQUIRE(0xdeadbeef == ptrToBits(queue.pop() ) );
}

TEST_CASE("SpSc order", "")
{
	bx::SpScUnboundedQueue queue(bx::getDefaultAllocatorBlk()->getHandle() );
	REQUIRE(0 == ptrToBits(queue.peek() ) );
	REQUIRE(0 == ptrToBits(queue.pop() ) );

	for (uintptr_t round = 0; round < 3; ++round)
	{
		for (uintptr_t ii = 1; ii <= 100; ++ii)
		{
			queue.push(bitsToPtr(round * 1000 + ii) );
		}

		for (uintptr_t ii = 1; ii <= 100; ++ii)
		{
			REQUIRE(round * 1000 + ii == ptrToBits(queue.peek() ) );
			REQUIRE(round * 1000 + ii == ptrToBits(queue.pop() ) );
		}

		REQUIRE(0 == ptrToBits(queue.pop() ) );
	}
}

TEST_CASE("MpSc", "")
{
	bx::MpScUnboundedQueueT<void> queue(bx::getDefaultAllocatorBlk()->getHandle() );
	queue.push(bitsToPtr(0xdeadbeef) );
	REQUIRE(0xdeadbeef == ptrToBits(queue.pop() ) );
}

TEST_CASE("Queue destroyed before default allocator exists", "")
{
	bx::AllocatorBlkI* allocator = bx::getDefaultAllocatorBlk();
	bx::setDefaultAllocatorBlk(NULL);

	{
		bx::SpScUnboundedQueue spsc(bx::AllocatorHandle{ bx::kAllocatorHandleDefault });
		bx::MpScUnboundedQueueT<void> mpsc(bx::AllocatorHandle{ bx::kAllocatorHandleDefault });
	}

	const bool created = NULL != bx::internal::s_allocators[bx::kAllocatorHandleDefault];
	bx::setDefaultAllocatorBlk(allocator);
	REQUIRE(!created);
}

TEST_CASE("Queue allocates nothing until push", "")
{
	CountingAllocator allocator;

	{
		bx::SpScUnboundedQueue spsc(allocator.getHandle() );
		bx::MpScUnboundedQueueT<void> mpsc(allocator.getHandle() );
		REQUIRE(0 == allocator.getNumLive() );

		for (uintptr_t ii = 1; ii <= 3; ++ii)
		{
			spsc.push(bitsToPtr(ii) );
			mpsc.push(bitsToPtr(ii) );
		}

		REQUIRE(0 < allocator.getNumLive() );
		REQUIRE(1 == ptrToBits(spsc.pop() ) );
		REQUIRE(1 == ptrToBits(mpsc.pop() ) );
	}

	REQUIRE(0 == allocator.getNumLive() );
}
