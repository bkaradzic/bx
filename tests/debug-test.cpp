/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/debug.h>
#include <bx/error.h>
#include <bx/file.h>
#include <bx/os.h>
#include <bx/process.h>
#include <bx/readerwriter.h>
#include <bx/string.h>
#include <bx/thread.h>

#include <stdio.h> // fflush

static bool isAddr2LineAvailable()
{
	if constexpr (BX_ENABLED(BX_CRT_MINGW) )
	{
		const char* argv[] = { "addr2line", "--version", NULL };

		bx::Process process;
		return process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutNull | bx::ProcessFlags::StderrNull)
			&& 0 == process.wait()
			;
	}
	else
	{
		return true;
	}
}

struct ResolveFrames
{
	uint32_t numCalls = 0;
	uint32_t numHere  = 0;
	bool     inOrder  = true;
	bool     fullPath = true;
};

static void resolveFrame(void* _userData, uint32_t _index, const bx::StringView& _filePath, uint32_t _line, const bx::StringView& _function)
{
	BX_UNUSED(_function);

	ResolveFrames& frames = *(ResolveFrames*)_userData;
	frames.inOrder &= _index == frames.numCalls;
	++frames.numCalls;

	if (!bx::strFind(_filePath, "debug-test.cpp").isEmpty() )
	{
		++frames.numHere;
		frames.fullPath &= 0 < _line
			&& !bx::strFind(_filePath, "tests/").isEmpty()
			&&  bx::strFind(_filePath, "/../").isEmpty()
			;
	}
}

static BX_NO_INLINE uint32_t resolveCapture(uintptr_t* _outStack, uint32_t _max)
{
	return bx::getCallStackExact(0, _max, _outStack);
}

TEST_CASE("resolveCallstack", "[debug]")
{
	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = resolveCapture(stack, BX_COUNTOF(stack) );

	ResolveFrames frames;
	const uint32_t numResolved = bx::resolveCallstack(stack, num, resolveFrame, &frames);

	REQUIRE(num == frames.numCalls);
	REQUIRE(frames.inOrder);

	if (BX_ENABLED(BX_CONFIG_DEBUG && (BX_PLATFORM_LINUX || BX_PLATFORM_OSX || BX_PLATFORM_WINDOWS) )
	&&  isAddr2LineAvailable() )
	{
		REQUIRE(0 < num);
		REQUIRE(0 < numResolved);
		REQUIRE(0 < frames.numHere);
		REQUIRE(frames.fullPath);
	}

	ResolveFrames none;
	REQUIRE(0 == bx::resolveCallstack(stack, 0, resolveFrame, &none) );
	REQUIRE(0 == none.numCalls);
}

static BX_NO_INLINE uintptr_t getCalleeStackAddress()
{
	return BX_STACK_FRAME_ADDRESS();
}

TEST_CASE("BX_STACK_FRAME_ADDRESS", "[debug]")
{
	if constexpr (BX_ENABLED(BX_PLATFORM_EMSCRIPTEN) )
	{
		SKIP("Not supported by wasm.");
	}

	const uintptr_t local = uintptr_t(&local);
	const uintptr_t addr  = BX_STACK_FRAME_ADDRESS();

	// Stack grows down on all supported platforms, callee frame is below caller's.
	REQUIRE(getCalleeStackAddress() < addr);

	// AddressSanitizer keeps locals on its fake stack.
	if (!BX_SANITIZER_ADDRESS)
	{
		REQUIRE( (addr > local ? addr - local : local - addr) < 64<<10);
	}
}

TEST_CASE("getCallStackFast", "[debug]")
{
	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = bx::getCallStackFast(0, BX_COUNTOF(stack), stack);

	if constexpr (!BX_ENABLED(BX_PLATFORM_EMSCRIPTEN || BX_PLATFORM_LINUX) )
	{
		REQUIRE(0 < num);
	}
}

TEST_CASE("setCallStackBounds", "[debug]")
{
	if constexpr (BX_ENABLED(BX_PLATFORM_OSX && BX_ARCH_64BIT) )
	{
		uintptr_t stack[bx::kMaxCallStackFrames];
		const uint32_t num = bx::getCallStackFast(0, BX_COUNTOF(stack), stack);
		REQUIRE(0 < num);

		static uint8_t s_other[256];
		bx::setCallStackBounds(uintptr_t(s_other), uintptr_t(s_other) + sizeof(s_other) );
		REQUIRE(0 == bx::getCallStackFast(0, BX_COUNTOF(stack), stack) );

		const uintptr_t here = uintptr_t(BX_STACK_FRAME_ADDRESS() );
		bx::setCallStackBounds(here - (16<<10), here + (16<<10) );
		const uint32_t numInBounds = bx::getCallStackFast(0, BX_COUNTOF(stack), stack);
		REQUIRE(0 < numInBounds);
		REQUIRE(num >= numInBounds);

		bx::setCallStackBounds(0, 0);
		REQUIRE(num == bx::getCallStackFast(0, BX_COUNTOF(stack), stack) );
	}
}

TEST_CASE("getCallStackExact", "[debug]")
{
	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = bx::getCallStackExact(0, BX_COUNTOF(stack), stack);

	if constexpr (BX_ENABLED(BX_PLATFORM_ANDROID || BX_PLATFORM_WINDOWS) )
	{
		REQUIRE(0 < num);
	}
}

#if BX_PLATFORM_WINDOWS
#	if BX_COMPILER_MSVC
extern "C" void* _ReturnAddress();
#		pragma intrinsic(_ReturnAddress)
#		define TEST_RETURN_ADDRESS() uintptr_t(_ReturnAddress() )
#	else
#		define TEST_RETURN_ADDRESS() uintptr_t(__builtin_return_address(0) )
#	endif // BX_COMPILER_MSVC

using GetCallStackFn = uint32_t (*)(uint32_t _skip, uint32_t _max, uintptr_t* _outStack);

static volatile uint32_t s_callStackZero = 0;

static BX_NO_INLINE uint32_t getCallStackNested(GetCallStackFn _fn, uint32_t _skip, uint32_t _max, uintptr_t* _outStack, uintptr_t& _outReturnAddress)
{
	_outReturnAddress = TEST_RETURN_ADDRESS();
	return _fn(_skip, _max, _outStack) + s_callStackZero;
}

static void testCallStackSkip(GetCallStackFn _fn)
{
	uintptr_t stack[bx::kMaxCallStackFrames];
	uintptr_t returnAddress;

	REQUIRE(1 < getCallStackNested(_fn, 0, BX_COUNTOF(stack), stack, returnAddress) );
	REQUIRE(returnAddress == stack[1]);

	REQUIRE(0 < getCallStackNested(_fn, 1, BX_COUNTOF(stack), stack, returnAddress) );
	REQUIRE(returnAddress == stack[0]);
}

TEST_CASE("getCallStackFast starts at its caller", "[debug]")
{
	testCallStackSkip(bx::getCallStackFast);
}

TEST_CASE("getCallStackExact starts at its caller", "[debug]")
{
	testCallStackSkip(bx::getCallStackExact);
}
#endif // BX_PLATFORM_WINDOWS

#if (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
struct BadFramePointer
{
	const uintptr_t* frame;
	uintptr_t threadFrame;
	uint32_t num;
	uintptr_t stack[bx::kMaxCallStackFrames];
};

static BX_NO_INLINE void getCallStackFastBadFramePointer(BadFramePointer& _bfp)
{
	volatile uintptr_t* frame = (volatile uintptr_t*)__builtin_frame_address(0);
	const uintptr_t saved = frame[0];
	frame[0] = uintptr_t(_bfp.frame);
	_bfp.threadFrame = uintptr_t(frame);
	_bfp.num = bx::getCallStackFast(0, BX_COUNTOF(_bfp.stack), _bfp.stack);
	frame[0] = saved;
}

static int32_t badFramePointerThread(bx::Thread* _thread, void* _userData)
{
	BX_UNUSED(_thread);
	getCallStackFastBadFramePointer(*(BadFramePointer*)_userData);
	return 0;
}

TEST_CASE("getCallStackFast bad frame pointer", "[debug]")
{
	SECTION("Other thread's stack")
	{
		const uintptr_t marker = 0xbadc0de0;
		const uintptr_t frame[2] = { 0, marker };

		BadFramePointer bfp = {};
		bfp.frame = frame;

		bx::Thread thread;
		REQUIRE(thread.init(badFramePointerThread, &bfp) );
		thread.shutdown();

		if (uintptr_t(frame) <= bfp.threadFrame)
		{
			SKIP("Thread's stack is above the main thread's.");
		}

		for (uint32_t ii = 0; ii < bfp.num; ++ii)
		{
			REQUIRE(marker != bfp.stack[ii]);
		}
	}

	SECTION("End of the address space")
	{
		BadFramePointer bfp = {};
		bfp.frame = (const uintptr_t*)(UINTPTR_MAX - sizeof(uintptr_t) + 1);

		bx::Thread thread;
		REQUIRE(thread.init(badFramePointerThread, &bfp) );
		thread.shutdown();

		REQUIRE(bfp.num <= BX_COUNTOF(bfp.stack) );
	}
}
#endif // (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT

static int32_t errorContextText(const bx::Error& _error, char* _out, int32_t _max)
{
	bx::StaticMemoryBlockWriter writer(_out, uint32_t(_max - 1) );
	bx::Error err;
	const int32_t len = bx::write(&writer, _error, true, &err);
	_out[bx::min(int32_t(writer.seek() ), _max - 1)] = '\0';
	return len;
}

TEST_CASE("ErrorContext", "[debug]")
{
	char text[8<<10];

	bx::Error none;
	REQUIRE(0 == none.getContext() );
	REQUIRE(0 == errorContextText(none, text, BX_COUNTOF(text) ) );

	bx::Error err;
	BX_ERROR_CONTEXT_BEGIN(&err, bx::kErrorReaderWriterOpen, "Test.", 64);
		BX_ERROR_CONTEXT_WRITE("first line %d\n", 1);
		BX_ERROR_CONTEXT_WRITE("second line %s\n", "two");
	BX_ERROR_CONTEXT_END();

	REQUIRE(err == bx::kErrorReaderWriterOpen);
	REQUIRE(0 != err.getContext() );
	const bx::StringView lines("first line 1\nsecond line two\n");
	REQUIRE(lines.getLength() < errorContextText(err, text, BX_COUNTOF(text) ) );
	REQUIRE(bx::strFind(text, lines).getPtr() == text);

	{
		bx::SizerWriter sizer;
		bx::Error sizerErr;
		REQUIRE(lines.getLength() == bx::write(&sizer, err, false, &sizerErr) );
	}

	const uint32_t first = err.getContext();
	BX_ERROR_CONTEXT_BEGIN(&err, bx::kErrorReaderWriterRead, "Later.", 64);
		BX_ERROR_CONTEXT_WRITE("later\n");
	BX_ERROR_CONTEXT_END();
	REQUIRE(err == bx::kErrorReaderWriterOpen);
	REQUIRE(first == err.getContext() );

	err.reset();
	REQUIRE(0 == err.getContext() );

	BX_ERROR_SET(&err, bx::kErrorReaderWriterOpen, "Test.");
	BX_ERROR_CONTEXT_BEGIN(&err, bx::kErrorReaderWriterRead, "Later.", 64);
		BX_ERROR_CONTEXT_WRITE("dropped\n");
	BX_ERROR_CONTEXT_END();
	REQUIRE(0 == err.getContext() );

	BX_ERROR_CONTEXT_BEGIN(NULL, bx::kErrorReaderWriterOpen, "Test.", 64);
		BX_ERROR_CONTEXT_WRITE("dropped\n");
	BX_ERROR_CONTEXT_END();
}

TEST_CASE("ErrorContext truncates at the size reserved", "[debug]")
{
	char text[8<<10];
	char line[1<<10];
	bx::memSet(line, 'x', sizeof(line) - 1);
	line[sizeof(line) - 1] = '\0';

	bx::Error err;
	BX_ERROR_CONTEXT_BEGIN(&err, bx::kErrorReaderWriterOpen, "Test.", 16);
		BX_ERROR_CONTEXT_WRITE("%s", line);
		BX_ERROR_CONTEXT_WRITE("%s", line);
	BX_ERROR_CONTEXT_END();

	REQUIRE(0 < errorContextText(err, text, BX_COUNTOF(text) ) );

	int32_t xs = 0;
	while ('x' == text[xs])
	{
		++xs;
	}

	REQUIRE(16 <= xs);
	REQUIRE(xs < int32_t(sizeof(line) ) );
}

TEST_CASE("ErrorContext says when the ring reused it", "[debug]")
{
	char text[8<<10];

	bx::Error old;
	BX_ERROR_CONTEXT_BEGIN(&old, bx::kErrorReaderWriterOpen, "Test.", 64);
		BX_ERROR_CONTEXT_WRITE("old\n");
	BX_ERROR_CONTEXT_END();

	for (uint32_t ii = 0; ii < 1024; ++ii)
	{
		bx::Error err;
		BX_ERROR_CONTEXT_BEGIN(&err, bx::kErrorReaderWriterOpen, "Test.", 64);
			BX_ERROR_CONTEXT_WRITE("newer %d\n", ii);
		BX_ERROR_CONTEXT_END();
	}

	REQUIRE(0 < errorContextText(old, text, BX_COUNTOF(text) ) );
	REQUIRE(!bx::strFind(text, "overwritten").isEmpty() );
	REQUIRE(bx::strFind(text, "old").isEmpty() );
}

static BX_NO_INLINE void errorContextFrom(bx::Error* _err, uint32_t _skip)
{
	BX_ERROR_CONTEXT_BEGIN(_err, bx::kErrorReaderWriterOpen, "Test.", 64, _skip);
		BX_ERROR_CONTEXT_WRITE("from a helper\n");
	BX_ERROR_CONTEXT_END();
}

TEST_CASE("ErrorContext skips the helper that opens it", "[debug]")
{
	bx::Error helper;
	errorContextFrom(&helper, 0);

	bx::Error caller;
	errorContextFrom(&caller, 1);

	// Linux walks frame pointers, and compilers there omit them when optimizing.
	char text[8<<10];
	REQUIRE(0 < errorContextText(helper, text, BX_COUNTOF(text) ) );

	if (bx::strFind(text, "Callstack (0)").isEmpty() )
	{
		bx::SizerWriter withHelper;
		bx::SizerWriter withoutHelper;
		bx::Error err;
		REQUIRE(bx::write(&withoutHelper, caller, true, &err) < bx::write(&withHelper, helper, true, &err) );
	}
}

#if BX_PLATFORM_WINDOWS
static BX_NO_INLINE uint32_t writeCallstackNamedFunction(uint32_t _value)
{
	return _value + 1;
}

static bool hasCommandLineArg(const char* _arg)
{
	using GetCommandLineAFn = const char* (__stdcall*)();

	return !bx::strFind(bx::dlsym<GetCommandLineAFn>(bx::dlopen("kernel32.dll"), "GetCommandLineA")(), _arg).isEmpty();
}

static int32_t writeCallstackNamedFunctionTo(char* _out, int32_t _max)
{
	const uintptr_t stack[] = { uintptr_t(&writeCallstackNamedFunction) + 1 };

	bx::StaticMemoryBlockWriter writer(_out, _max - 1);
	const int32_t size = bx::writeCallstack(&writer, stack, BX_COUNTOF(stack), bx::ErrorIgnore{});
	_out[bx::clamp(size, 0, _max - 1)] = '\0';

	return size;
}

TEST_CASE("writeCallstack names functions", "[debug]")
{
	if (!isAddr2LineAvailable() )
	{
		SKIP("addr2line is not available.");
	}

	char text[8<<10];
	writeCallstackNamedFunctionTo(text, BX_COUNTOF(text) );

	DBG("%s", text);
	INFO(text);
	REQUIRE(!bx::strFind(text, "writeCallstackNamedFunction").isEmpty() );
}

struct CallstackRenamedChild
{
	CallstackRenamedChild()
	{
		if (!hasCommandLineArg("--callstack-renamed") )
		{
			return;
		}

		const bx::FilePath exe(bx::Dir::Executable);

		bx::FixedString1024 renamed(exe);
		renamed.append(".old");

		if (!bx::move(exe, bx::FilePath(renamed) ) )
		{
			bx::exit(bx::kExitFailure);
		}

		char text[8<<10];
		writeCallstackNamedFunctionTo(text, BX_COUNTOF(text) );
		bx::printf("%s", text);
		fflush(stdout);

		bx::exit(bx::kExitSuccess);
	}
};

static CallstackRenamedChild s_callstackRenamedChild;

TEST_CASE("writeCallstack names functions of a renamed executable", "[debug]")
{
	if (!isAddr2LineAvailable() )
	{
		SKIP("addr2line is not available.");
	}

	const bx::FilePath exe(bx::Dir::Executable);

	bx::FilePath dir(bx::Dir::Temp);
	dir.join("bx-callstack-renamed");
	bx::removeAll(dir);
	REQUIRE(bx::makeAll(dir) );

	bx::FilePath copy(dir);
	copy.join(exe.getFileName() );
	REQUIRE(bx::copy(exe, copy) );

	bx::FixedString1024 debugPath(exe);
	debugPath.append(".debug");
	const bx::FilePath debug(debugPath);

	bx::FileInfo fi;
	if (bx::stat(fi, debug) )
	{
		bx::FilePath debugCopy(dir);
		debugCopy.join(debug.getFileName() );
		REQUIRE(bx::copy(debug, debugCopy) );
	}

	bx::ProcessReader reader;
	bx::Error err;
	REQUIRE(reader.open(copy, "--callstack-renamed", &err) );

	char text[8<<10];
	const int32_t size = bx::read(&reader, text, int32_t(BX_COUNTOF(text) ) - 1, bx::ErrorIgnore{});
	reader.close();
	text[bx::max(size, 0)] = '\0';

	bx::removeAll(dir);

	DBG("%s", text);
	INFO(text);
	REQUIRE(bx::kExitSuccess == reader.getExitCode() );
	REQUIRE(!bx::strFind(text, "writeCallstackNamedFunction").isEmpty() );
}

static bool heapCorruptionAssertHandler(const bx::Location& _location, uint32_t _skip, const char* _format, va_list _argList)
{
	bx::printf("%s(%d): ", _location.filePath, _location.line);
	bx::vprintf(_format, _argList);
	bx::printf("\n");

	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = bx::getCallStackExact(2 /* skip self */ + _skip, BX_COUNTOF(stack), stack);
	bx::writeCallstack(bx::getStdOut(), stack, num, bx::ErrorIgnore{});

	fflush(stdout);

	return true;
}

struct HeapCorruptionChild
{
	HeapCorruptionChild()
	{
		using HeapCreateFn     = void* (__stdcall*)(uint32_t _flags, size_t _initialSize, size_t _maximumSize);
		using HeapAllocFn      = void* (__stdcall*)(void* _heap, uint32_t _flags, size_t _size);
		using HeapFreeFn       = int32_t (__stdcall*)(void* _heap, uint32_t _flags, void* _ptr);

		if (!hasCommandLineArg("--heap-corruption") )
		{
			return;
		}

		void* kernel32Dll = bx::dlopen("kernel32.dll");

		bx::installExceptionHandler();
		bx::setAssertHandler(heapCorruptionAssertHandler);

		HeapCreateFn heapCreate = bx::dlsym<HeapCreateFn>(kernel32Dll, "HeapCreate");
		HeapAllocFn  heapAlloc  = bx::dlsym<HeapAllocFn >(kernel32Dll, "HeapAlloc");
		HeapFreeFn   heapFree   = bx::dlsym<HeapFreeFn  >(kernel32Dll, "HeapFree");

		void* heap = heapCreate(0, 0, 0);
		void* ptr  = heapAlloc(heap, 0, 64);
		heapFree(heap, 0, ptr);
		heapFree(heap, 0, ptr);

		bx::exit(bx::kExitSuccess);
	}
};

static HeapCorruptionChild s_heapCorruptionChild;

TEST_CASE("Exception handler reports heap corruption", "[debug]")
{
	const bx::FilePath exe(bx::Dir::Executable);

	bx::ProcessReader reader;
	bx::Error err;
	REQUIRE(reader.open(exe, "--heap-corruption", &err) );

	char text[8<<10];
	const int32_t size = bx::read(&reader, text, int32_t(BX_COUNTOF(text) ) - 1, bx::ErrorIgnore{});
	reader.close();
	text[bx::max(size, 0)] = '\0';

	DBG("%s", text);
	INFO(text);

	if (bx::strFind(text, "Heap corruption.").isEmpty() )
	{
		char reason[128];
		bx::snprintf(reason, sizeof(reason), "Heap corruption didn't reach exception handler, child exit code 0x%08x.", uint32_t(reader.getExitCode() ) );
		SKIP(reason);
	}

	REQUIRE(bx::kExitFailure == reader.getExitCode() );
}

static volatile uintptr_t s_callStackChildReturnAddress = 0;

static volatile uint32_t* volatile s_callStackChildNull = NULL;

static bool callStackChildAssertHandler(const bx::Location& _location, uint32_t _skip, const char* _format, va_list _argList)
{
	BX_UNUSED(_location, _format, _argList);

	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = bx::getCallStackExact(2 /* skip self */ + _skip, BX_COUNTOF(stack), stack);

	int32_t frame = 0;
	while (uint32_t(frame) < num
	&&     s_callStackChildReturnAddress != stack[frame])
	{
		++frame;
	}

	bx::printf("Its caller at frame %d.\n", uint32_t(frame) < num ? frame : -1);
	bx::writeCallstack(bx::getStdOut(), stack, num, bx::ErrorIgnore{});
	fflush(stdout);

	bx::exit(bx::kExitSuccess);
}

static BX_NO_INLINE uint32_t callStackChildAssert()
{
	s_callStackChildReturnAddress = TEST_RETURN_ADDRESS();
	return uint32_t(bx::assertFunction(bx::Location::current(), 0, "Assert.") ) + s_callStackZero;
}

static BX_NO_INLINE uint32_t callStackChildZero()
{
	return s_callStackZero;
}

// MSVC's leaf functions have no unwind info, stack isn't walked past them.
static BX_NO_INLINE uint32_t callStackChildAccessViolation()
{
	s_callStackChildReturnAddress = TEST_RETURN_ADDRESS();
	*s_callStackChildNull = callStackChildZero();
	return s_callStackZero;
}

struct CallStackChild
{
	CallStackChild()
	{
		if (hasCommandLineArg("--callstack-assert") )
		{
			bx::setAssertHandler(callStackChildAssertHandler);
			callStackChildAssert();
			bx::exit(bx::kExitFailure);
		}

		if (hasCommandLineArg("--callstack-access-violation") )
		{
			bx::installExceptionHandler();
			bx::setAssertHandler(callStackChildAssertHandler);
			callStackChildAccessViolation();
			bx::exit(bx::kExitFailure);
		}
	}
};

static CallStackChild s_callStackChild;

static void testCallStackChild(const char* _arg)
{
	const bx::FilePath exe(bx::Dir::Executable);

	bx::ProcessReader reader;
	bx::Error err;
	REQUIRE(reader.open(exe, _arg, &err) );

	char text[8<<10];
	const int32_t size = bx::read(&reader, text, int32_t(BX_COUNTOF(text) ) - 1, bx::ErrorIgnore{});
	reader.close();
	text[bx::max(size, 0)] = '\0';

	DBG("%s", text);
	INFO(text);
	REQUIRE(bx::kExitSuccess == reader.getExitCode() );

	const bx::StringView prefix = "Its caller at frame ";
	const bx::StringView found  = bx::strFind(text, prefix);
	REQUIRE(!found.isEmpty() );

	const bx::StringView rest(found.getTerm() );
	const bx::StringView dot = bx::strFind(rest, '.');

	int32_t frame = INT32_MIN;
	bx::fromString(&frame, bx::StringView(rest.getPtr(), dot.getPtr() ) );
	REQUIRE(1 == frame);
}

TEST_CASE("Assert handler's callstack starts at the assert", "[debug]")
{
	testCallStackChild("--callstack-assert");
}

// x86 and ARM64 Windows don't walk stack past exception dispatcher.
#	if BX_ARCH_64BIT && BX_CPU_X86
TEST_CASE("Exception handler's callstack starts at the fault", "[debug]")
{
	testCallStackChild("--callstack-access-violation");
}
#	endif // BX_ARCH_64BIT && BX_CPU_X86
#endif // BX_PLATFORM_WINDOWS
