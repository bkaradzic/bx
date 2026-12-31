/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include <bx/debug.h>
#include <bx/cpu.h>          // atomicCompareAndSwap
#include <bx/error.h>        // Error
#include <bx/file.h>         // stat
#include <bx/mutex.h>        // Mutex
#include <bx/math.h>         // min, clamp
#include <bx/string.h>       // isPrint
#include <bx/readerwriter.h> // WriterI, ErrorContext
#include <bx/os.h>           // exit
#include <bx/process.h>      // ProcessReader
#include <bx/thread.h>       // readTeb

#include <inttypes.h>        // PRIx*

#if BX_PLATFORM_LINUX || BX_PLATFORM_OSX
#	include <cxxabi.h>   // abi::__cxa_demangle
#	include <execinfo.h> // backtrace
#	include <unwind.h>   // _Unwind_Backtrace
#	include <dlfcn.h>
#	include <pthread.h>  // pthread_getattr_np, pthread_get_stackaddr_np

#	if BX_PLATFORM_LINUX
#		include <elf.h>  // ET_DYN
#		include <link.h> // ElfW
#	endif // BX_PLATFORM_LINUX

#	if BX_PLATFORM_OSX
#		include <sys/sysctl.h> // sysctl
#		include <unistd.h>     // getpid
#	endif // BX_PLATFORM_OSX
#elif BX_PLATFORM_ANDROID
#	include <unwind.h>   // _Unwind_Backtrace
#	include <pthread.h>  // pthread_getattr_np
#endif // BX_PLATFORM_*

#ifndef BX_CONFIG_CALLSTACK_USE_EXECINFO
#	if defined(_EXECINFO_H) || defined(_EXECINFO_H_)
#		define BX_CONFIG_CALLSTACK_USE_EXECINFO 1
#	else
#		define BX_CONFIG_CALLSTACK_USE_EXECINFO 0
#	endif // defined...
#endif // BX_CONFIG_CALLSTACK_USE_EXECINFO

#ifndef BX_CONFIG_CALLSTACK_USE_UNWIND
#	if defined(_UNWIND_H) || defined(__UNWIND_H__) || defined(__CLANG_UNWIND_H)
#		define BX_CONFIG_CALLSTACK_USE_UNWIND 1
#	else
#		define BX_CONFIG_CALLSTACK_USE_UNWIND 0
#	endif // defined...
#endif // BX_CONFIG_CALLSTACK_USE_UNWIND

#ifndef BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE
#	define BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE 0
#elif BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE
#	if !BX_PLATFORM_LINUX || !BX_COMPILER_GCC
#		error "libbackrace is only supported on GCC/Linux."
#	endif // BX_PLATFORM_LINUX && BX_COMPILER_GCC
#endif // BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE

#if BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE
#	include <backtrace.h> // backtrace_syminfo
#endif // BX_CONFIG_CALLSTACK_*

#if BX_COMPILER_MSVC
extern "C" void* _ReturnAddress();
#	pragma intrinsic(_ReturnAddress)
#	define BX_RETURN_ADDRESS() uintptr_t(_ReturnAddress() )
#else
#	define BX_RETURN_ADDRESS() uintptr_t(__builtin_return_address(0) )
#endif // BX_COMPILER_MSVC

#ifndef BX_CONFIG_CALLSTACK_USE_DBGHELP
#	define BX_CONFIG_CALLSTACK_USE_DBGHELP BX_PLATFORM_WINDOWS
#endif // BX_CONFIG_CALLSTACK_USE_DBGHELP

#ifndef BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH
#	define BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH BX_PLATFORM_WINDOWS
#endif // BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH

#ifndef BX_CONFIG_EXCEPTION_HANDLING_USE_POSIX_SIGNALS
#	define BX_CONFIG_EXCEPTION_HANDLING_USE_POSIX_SIGNALS ( (0 \
		| BX_PLATFORM_ANDROID                                  \
		| BX_PLATFORM_IOS                                      \
		| BX_PLATFORM_LINUX                                    \
		| BX_PLATFORM_OSX                                      \
		| BX_PLATFORM_RPI                                      \
		| BX_PLATFORM_VISIONOS                                 \
		) && !BX_CRT_NONE)
#endif // BX_CONFIG_EXCEPTION_HANDLING_USE_POSIX_SIGNALS

#if BX_CONFIG_EXCEPTION_HANDLING_USE_POSIX_SIGNALS
#	include <signal.h>
#endif // BX_CONFIG_EXCEPTION_HANDLING_*

#if BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH
#	include <signal.h> // signal, SIGABRT
#	include <stdlib.h> // _set_abort_behavior, _set_invalid_parameter_handler, _set_purecall_handler
#endif // BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH

#if BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH && BX_CRT_MSVC
#	include <crtdbg.h> // _CrtSetReportMode, _CrtSetReportHook
extern "C" __declspec(dllimport) unsigned int __stdcall SetErrorMode(unsigned int uMode);
#endif // BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH && BX_CRT_MSVC

#if BX_CRT_NONE
#	include <bx/crt0.h>
#elif BX_PLATFORM_ANDROID
#	include <android/log.h>
#elif  BX_PLATFORM_WINDOWS \
	|| BX_PLATFORM_WINRT   \
	|| BX_PLATFORM_XBOXONE
extern "C" __declspec(dllimport) int   __stdcall IsDebuggerPresent();
extern "C" __declspec(dllimport) void  __stdcall OutputDebugStringA(const char* _str);
extern "C" __declspec(dllimport) void* __stdcall GetStdHandle(unsigned long _stdHandle);
extern "C" __declspec(dllimport) int   __stdcall WriteFile(void* _file, const void* _buffer, unsigned long _sizeInBytes, unsigned long* _outNumberOfBytesWritten, struct _OVERLAPPED* _overlapped);
#	if BX_CRT_MINGW
extern "C" __declspec(dllimport) int           __stdcall GetModuleHandleExW(unsigned long _flags, const wchar_t* _moduleName, struct HINSTANCE__** _outModule);
extern "C" __declspec(dllimport) unsigned long __stdcall K32GetMappedFileNameW(void* _process, void* _address, wchar_t* _outFilePath, unsigned long _size);
extern "C" __declspec(dllimport) unsigned long __stdcall QueryDosDeviceW(const wchar_t* _deviceName, wchar_t* _outTargetPath, unsigned long _size);
#	endif // BX_CRT_MINGW
#	if !BX_PLATFORM_WINDOWS
extern "C" __declspec(dllimport) unsigned short __stdcall RtlCaptureStackBackTrace(unsigned long _framesToSkip, unsigned long _framesToCapture, void** _outBacktrace, unsigned long* _outHash);
#	endif // !BX_PLATFORM_WINDOWS
#elif BX_PLATFORM_IOS || BX_PLATFORM_OSX || BX_PLATFORM_VISIONOS
#	if defined(__OBJC__)
#		import <Foundation/NSObjCRuntime.h>
#	else
#		include <CoreFoundation/CFString.h>
extern "C" void NSLog(CFStringRef _format, ...);
#	endif // defined(__OBJC__)
#elif BX_PLATFORM_EMSCRIPTEN
#	include <emscripten/emscripten.h>
#else
#	include <stdio.h> // fputs, fflush
#endif // BX_PLATFORM_WINDOWS

namespace bx
{
	void debugBreak()
	{
#if BX_COMPILER_MSVC
		__debugbreak();
#elif BX_CPU_ARM
		__builtin_trap();
//		asm("bkpt 0");
#elif BX_CPU_RISCV && (BX_COMPILER_GCC || BX_COMPILER_CLANG)
		__asm__ volatile("ebreak");
#elif BX_CPU_X86 && (BX_COMPILER_GCC || BX_COMPILER_CLANG)
		// NaCl doesn't like int 3:
		// NativeClient: NaCl module load failed: Validation failure. File violates Native Client safety rules.
		__asm__ ("int $3");
#elif BX_PLATFORM_EMSCRIPTEN
		emscripten_log(0
			| EM_LOG_CONSOLE
			| EM_LOG_ERROR
			| EM_LOG_C_STACK
			| EM_LOG_JS_STACK
			, "debugBreak!"
			);
		// Doing emscripten_debugger() disables asm.js validation due to an emscripten bug
		//emscripten_debugger();
		EM_ASM({ debugger; });
#elif BX_COMPILER_GCC || BX_COMPILER_CLANG
		__builtin_trap();
#else
#	error "Unknown BX_CPU_? / BX_COMPILER_?"
#endif // BX
	}

	bool isDebuggerPresent()
	{
#if BX_PLATFORM_WINDOWS
		return 0 != ::IsDebuggerPresent();
#elif BX_PLATFORM_OSX
		struct kinfo_proc info;
		size_t size = sizeof(info);
		int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };

		bx::memSet(&info, 0, sizeof(info) );

		if (0 != sysctl(mib, BX_COUNTOF(mib), &info, &size, NULL, 0) )
		{
			return false;
		}

		return 0 != (info.kp_proc.p_flag & P_TRACED);
#else
		return false;
#endif // BX_PLATFORM_*
	}

#if BX_PLATFORM_WINDOWS \
 || BX_PLATFORM_WINRT   \
 || BX_PLATFORM_XBOXONE
	typedef void (*DebugOutputFn)(const char*);

	static void stubDebugOutput(const char* _out);

	static void*  s_debugConsoleHandle = NULL;
	static DebugOutputFn s_debugOutput = stubDebugOutput;

	static void debugOutputDbg(const char* _out)
	{
		OutputDebugStringA(_out);
	}

	static void debugOutputDbgAndConsole(const char* _out)
	{
		OutputDebugStringA(_out);

		unsigned long written;
		WriteFile(s_debugConsoleHandle, _out, (unsigned long)strLen(_out), &written, NULL);
	}

	static void stubDebugOutput(const char* _out)
	{
		void* handle = GetStdHandle(uint32_t(-12) /*STD_ERROR_HANDLE*/);
		s_debugConsoleHandle = (handle == (void*)-1)
			? NULL
			: handle
			;

		s_debugOutput = (NULL != s_debugConsoleHandle)
			? debugOutputDbgAndConsole
			: debugOutputDbg
			;
		s_debugOutput(_out);
	}
#endif // BX_PLATFORM_*

	void debugOutput(const char* _out)
	{
#if BX_CRT_NONE
		crt0::debugOutput(_out);
#elif BX_PLATFORM_ANDROID
#	ifndef BX_ANDROID_LOG_TAG
#		define BX_ANDROID_LOG_TAG ""
#	endif // BX_ANDROID_LOG_TAG
		__android_log_write(ANDROID_LOG_DEBUG, BX_ANDROID_LOG_TAG, _out);
#elif  BX_PLATFORM_WINDOWS \
	|| BX_PLATFORM_WINRT   \
	|| BX_PLATFORM_XBOXONE
		s_debugOutput(_out);
#elif  BX_PLATFORM_IOS \
	|| BX_PLATFORM_OSX   \
	|| BX_PLATFORM_VISIONOS
#	if defined(__OBJC__)
		NSLog(@"%s", _out);
#	else
		NSLog(__CFStringMakeConstantString("%s"), _out);
#	endif // defined(__OBJC__)
#elif BX_PLATFORM_EMSCRIPTEN
		emscripten_log(EM_LOG_CONSOLE, "%s", _out);
#else
		fputs(_out, stdout);
		fflush(stdout);
#endif // BX_PLATFORM_
	}

	void debugOutput(const StringView& _str)
	{
#if BX_CRT_NONE
		crt0::debugOutput(_str);
#else
		const char* data = _str.getPtr();
		int32_t size = _str.getLength();

		char temp[4096];
		while (0 != size)
		{
			uint32_t len = uint32_t(min(sizeof(temp)-1, size) );
			memCopy(temp, data, len);
			temp[len] = '\0';
			data += len;
			size -= len;
			debugOutput(temp);
		}
#endif // BX_CRT_NONE
	}

	void debugPrintfVargs(const char* _format, va_list _argList)
	{
		char temp[8192];
		char* out = temp;
		int32_t len = vsnprintf(out, sizeof(temp), _format, _argList);
		if ( (int32_t)sizeof(temp) < len)
		{
			out = (char*)BX_STACK_ALLOC(len+1);
			len = vsnprintf(out, len, _format, _argList);
		}
		out[len] = '\0';
		debugOutput(out);
	}

	void debugPrintf(const char* _format, ...)
	{
		va_list argList;
		va_start(argList, _format);
		debugPrintfVargs(_format, argList);
		va_end(argList);
	}

#define DBG_ADDRESS "%" PRIxPTR

	void debugPrintfData(const void* _data, uint32_t _size, const char* _format, ...)
	{
#define HEX_DUMP_WIDTH 16
#define HEX_DUMP_SPACE_WIDTH 48
#define HEX_DUMP_FORMAT "%-" BX_STRINGIZE(HEX_DUMP_SPACE_WIDTH) "." BX_STRINGIZE(HEX_DUMP_SPACE_WIDTH) "s"

		va_list argList;
		va_start(argList, _format);
		debugPrintfVargs(_format, argList);
		va_end(argList);

		debugPrintf("\ndata: " DBG_ADDRESS ", size: %d\n", _data, _size);

		if (NULL != _data)
		{
			const uint8_t* data = (const uint8_t*)_data;
			char hex[HEX_DUMP_WIDTH*3+1];
			char ascii[HEX_DUMP_WIDTH+1];
			uint32_t hexPos = 0;
			uint32_t asciiPos = 0;
			for (uint32_t ii = 0; ii < _size; ++ii)
			{
				snprintf(&hex[hexPos], sizeof(hex)-hexPos, "%02x ", data[asciiPos]);
				hexPos += 3;

				ascii[asciiPos] = isPrint(data[asciiPos]) ? data[asciiPos] : '.';
				asciiPos++;

				if (HEX_DUMP_WIDTH == asciiPos)
				{
					ascii[asciiPos] = '\0';
					debugPrintf("\t" DBG_ADDRESS "\t" HEX_DUMP_FORMAT "\t%s\n", data, hex, ascii);
					data += asciiPos;
					hexPos   = 0;
					asciiPos = 0;
				}
			}

			if (0 != asciiPos)
			{
				ascii[asciiPos] = '\0';
				debugPrintf("\t" DBG_ADDRESS "\t" HEX_DUMP_FORMAT "\t%s\n", data, hex, ascii);
			}
		}

#undef HEX_DUMP_WIDTH
#undef HEX_DUMP_SPACE_WIDTH
#undef HEX_DUMP_FORMAT
	}

	class DebugWriter : public WriterI
	{
		virtual int32_t write(const void* _data, int32_t _size, Error* _err) override
		{
			BX_UNUSED(_err);
			debugOutput(StringView( (const char*)_data, _size) );
			return _size;
		}
	};

	WriterI* getDebugOut()
	{
		static DebugWriter s_debugOut;
		return &s_debugOut;
	}

#if BX_CONFIG_CALLSTACK_USE_UNWIND
	struct UnwindCallbackData
	{
		uint32_t   skip;
		uint32_t   max;
		uint32_t   num;
		uintptr_t* outStack;
	};

	static _Unwind_Reason_Code unwindCallback(struct _Unwind_Context* _ctx, void* _arg)
	{
		UnwindCallbackData& ucd = *(UnwindCallbackData*)_arg;

		if (ucd.num < ucd.max)
		{
			if (0 < ucd.skip)
			{
				--ucd.skip;
				return _URC_NO_REASON;
			}

			uintptr_t addr = _Unwind_GetIP(_ctx);
			if (0 == addr)
			{
				return _URC_END_OF_STACK;
			}

			ucd.outStack[ucd.num++] = uintptr_t(addr);
			return _URC_NO_REASON;
		}

		return _URC_END_OF_STACK;
	}
#endif // BX_CONFIG_CALLSTACK_USE_UNWIND

	BX_NO_INLINE uint32_t getCallStackUnwind(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
#if BX_CONFIG_CALLSTACK_USE_UNWIND
		UnwindCallbackData ucd =
		{
			.skip     = _skip + 1,
			.max      = _max,
			.num      = 0,
			.outStack = _outStack,
		};

		_Unwind_Backtrace(unwindCallback, &ucd);

		return ucd.num;
#else
		BX_UNUSED(_skip, _max, _outStack);
		return 0;
#endif // BX_CONFIG_CALLSTACK_USE_UNWIND
	}

	BX_NO_INLINE uint32_t getCallStackExecInfoBacktrace(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
#if BX_CONFIG_CALLSTACK_USE_EXECINFO
		const uint32_t max = _skip+_max+1;
		uintptr_t* tmp = (uintptr_t*)BX_STACK_ALLOC(sizeof(uintptr_t)*max);

		const uint32_t numFull = backtrace( (void**)tmp, max);
		const uint32_t skip    = min(_skip + 1 /* skip self */, numFull);
		const uint32_t num     = numFull - skip;

		memCopy(_outStack, tmp + skip, sizeof(uintptr_t)*num);

		return num;
#else
		BX_UNUSED(_skip, _max, _outStack);
		return 0;
#endif // BX_CONFIG_CALLSTACK_USE_EXECINFO
	}

#if (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
	struct StackBounds
	{
		uintptr_t low;
		uintptr_t high;
	};

	static BX_THREAD_LOCAL StackBounds s_callStackBounds;

	static StackBounds getThreadStackBounds()
	{
		if (0 != s_callStackBounds.high)
		{
			return s_callStackBounds;
		}

		static BX_THREAD_LOCAL StackBounds s_bounds;
		static BX_THREAD_LOCAL bool        s_valid;

		if (!s_valid)
		{
			s_valid = true;

#	if BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX
			pthread_attr_t attr;
			if (0 == pthread_getattr_np(pthread_self(), &attr) )
			{
				void*  addr = NULL;
				size_t size = 0;
				if (0 == pthread_attr_getstack(&attr, &addr, &size) )
				{
					s_bounds.low  = uintptr_t(addr);
					s_bounds.high = uintptr_t(addr) + size;
				}

				pthread_attr_destroy(&attr);
			}
#	else
			const pthread_t self = pthread_self();
			s_bounds.high = uintptr_t(pthread_get_stackaddr_np(self) );
			s_bounds.low  = s_bounds.high - pthread_get_stacksize_np(self);
#	endif // BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX
		}

		return s_bounds;
	}
#endif // (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT

	void setCallStackBounds(uintptr_t _low, uintptr_t _high)
	{
#if (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
		s_callStackBounds.low  = _low;
		s_callStackBounds.high = _high;
#else
		BX_UNUSED(_low, _high);
#endif // (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
	}

	inline const uintptr_t* nextStackFrame(const uintptr_t* _stackFrame, uintptr_t _stackHigh)
	{
		const uintptr_t* newStackFrame = (const uintptr_t*)*_stackFrame;

		if (newStackFrame <= _stackFrame)
		{
			return NULL;
		}

		if (uintptr_t(newStackFrame) & (sizeof(uintptr_t) - 1) )
		{
			return NULL;
		}

		if (uintptr_t(newStackFrame) > _stackHigh - 2*sizeof(uintptr_t) )
		{
			return NULL;
		}

		return newStackFrame;
	}

	BX_NO_INLINE uint32_t getCallStackSystemVAbi(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
#if (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
		const StackBounds bounds = getThreadStackBounds();
		const uintptr_t* stackFrame = (const uintptr_t*)BX_STACK_FRAME_ADDRESS();

		if (uintptr_t(stackFrame) < bounds.low
		||  uintptr_t(stackFrame + 2) > bounds.high)
		{
			return 0;
		}

		uint32_t num = 0;

		while (NULL != stackFrame
		&&      num < _max)
		{
			if (uintptr_t(0) == stackFrame[1])
			{
				break;
			}

			if (0 < _skip) [[unlikely]]
			{
				--_skip;
			}
			else
			{
				_outStack[num++] = stackFrame[1];
			}

			stackFrame = nextStackFrame(stackFrame, bounds.high);
		}

		return num;
#else
		BX_UNUSED(_skip, _max, _outStack);
		return 0;
#endif // (BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX) && BX_ARCH_64BIT
	}

	BX_NO_INLINE uint32_t getCallStackGccBuiltin(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
#if BX_COMPILER_GCC || BX_COMPILER_CLANG
		BX_PRAGMA_DIAGNOSTIC_PUSH();
		BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wframe-address");

		uint32_t num = 0;

#define RETURN_ADDRESS(_x)                                 \
		if (num < _max)                                    \
		{                                                  \
			if (0 < _skip)                                 \
			{                                              \
				--_skip;                                   \
			}                                              \
			else                                           \
			{                                              \
				if (NULL == __builtin_frame_address(_x) )  \
				{                                          \
					return num;                            \
				}                                          \
				                                           \
				void* addr = __builtin_return_address(_x); \
				                                           \
				if (NULL == addr)                          \
				{                                          \
					return num;                            \
				}                                          \
				                                           \
				_outStack[num++] = uintptr_t(addr);        \
			}                                              \
		}                                                  \
		else                                               \
		{                                                  \
			return num;                                    \
		}

		RETURN_ADDRESS(0);
		RETURN_ADDRESS(1);
		RETURN_ADDRESS(2);
		RETURN_ADDRESS(3);
		RETURN_ADDRESS(4);
		RETURN_ADDRESS(5);
		RETURN_ADDRESS(6);
		RETURN_ADDRESS(7);
		RETURN_ADDRESS(8);
		RETURN_ADDRESS(9);

		RETURN_ADDRESS(10);
		RETURN_ADDRESS(11);
		RETURN_ADDRESS(12);
		RETURN_ADDRESS(13);
		RETURN_ADDRESS(14);
		RETURN_ADDRESS(15);
		RETURN_ADDRESS(16);
		RETURN_ADDRESS(17);
		RETURN_ADDRESS(18);
		RETURN_ADDRESS(19);

		RETURN_ADDRESS(20);
		RETURN_ADDRESS(21);
		RETURN_ADDRESS(22);
		RETURN_ADDRESS(23);
		RETURN_ADDRESS(24);
		RETURN_ADDRESS(25);
		RETURN_ADDRESS(26);
		RETURN_ADDRESS(27);
		RETURN_ADDRESS(28);
		RETURN_ADDRESS(29);

		RETURN_ADDRESS(30);
		RETURN_ADDRESS(31);

#undef RETURN_ADDRESS

		BX_PRAGMA_DIAGNOSTIC_POP();

		return num;
#else
		BX_UNUSED(_skip, _max, _outStack);
		return 0;
#endif // BX_COMPILER_GCC || BX_COMPILER_CLANG
	}

#if !BX_PLATFORM_WINDOWS
#	define __stdcall
#endif // !BX_PLATFORM_WINDOWS

	typedef uint16_t (__stdcall* RtlCaptureStackBackTraceFn)(uint32_t _framesToSkip, uint32_t _framesToCapture, void** _outBacktrace, uint32_t* _outhash);

	uint16_t __stdcall stubTryLoadRtlCaptureStackBackTrace(uint32_t _framesToSkip, uint32_t _framesToCapture, void** _outBacktrace, uint32_t* _outhash);
	RtlCaptureStackBackTraceFn RtlCaptureStackBackTrace = stubTryLoadRtlCaptureStackBackTrace;

	uint16_t __stdcall stubRtlCaptureStackBackTrace(uint32_t _framesToSkip, uint32_t _framesToCapture, void** _outBacktrace, uint32_t* _outhash)
	{
		BX_UNUSED(_framesToSkip, _framesToCapture, _outBacktrace, _outhash);
		return 0;
	}

	uint16_t __stdcall stubTryLoadRtlCaptureStackBackTrace(uint32_t _framesToSkip, uint32_t _framesToCapture, void** _outBacktrace, uint32_t* _outhash)
	{
		void* kernel32Dll = bx::dlopen("kernel32.dll");

		RtlCaptureStackBackTraceFn fn = NULL != kernel32Dll
			? bx::dlsym<RtlCaptureStackBackTraceFn>(kernel32Dll, "RtlCaptureStackBackTrace")
			: NULL
			;

		RtlCaptureStackBackTrace = NULL != fn
			? fn
			: stubRtlCaptureStackBackTrace
			;

		return RtlCaptureStackBackTrace(_framesToSkip, _framesToCapture, _outBacktrace, _outhash);
	}

	BX_NO_INLINE uint32_t getCallStackWinRtl(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
#if BX_PLATFORM_WINDOWS
		return RtlCaptureStackBackTrace(_skip + 1 /* skip self */, _max, (void**)_outStack, NULL);
#elif BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
		return ::RtlCaptureStackBackTrace(_skip + 1 /* skip self */, _max, (void**)_outStack, NULL);
#else
		BX_UNUSED(_skip, _max, _outStack);
		return 0;
#endif // BX_PLATFORM_WINDOWS
	}

	inline uintptr_t getWindowsX86StackHigh()
	{
#if BX_TLS_DATA_TEB && BX_ARCH_32BIT
		return uintptr_t(readTeb(0x04) ); // NT_TIB::StackBase
#else
		return UINTPTR_MAX;
#endif // BX_TLS_DATA_TEB && BX_ARCH_32BIT
	}

	BX_NO_INLINE uint32_t getCallStackWinAbi(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
		if constexpr (BX_ENABLED(BX_PLATFORM_WINDOWS && BX_CPU_X86 && BX_ARCH_32BIT) )
		{
			const uintptr_t  stackHigh  = getWindowsX86StackHigh();
			const uintptr_t* stackFrame = (uintptr_t*)&_skip - 2;

			uint32_t num = 0;

			while (NULL != stackFrame
			&&      num < _max)
			{
				if (uintptr_t(0) == stackFrame[1])
				{
					break;
				}

				if (0 < _skip) [[unlikely]]
				{
					--_skip;
				}
				else
				{
					_outStack[num++] = stackFrame[1];
				}

				stackFrame = nextStackFrame(stackFrame, stackHigh);
			}

			return num;
		}
		else if constexpr (BX_ENABLED(BX_PLATFORM_WINDOWS && BX_ARCH_64BIT) )
		{
			return getCallStackWinRtl(_skip + 1 /* skip self */, _max, _outStack);
		}
		else
		{
			return 0;
		}
	}

	static constexpr uint32_t kCallStackInternalFrames = 4;

	using GetCallStackFn = uint32_t (*)(uint32_t _skip, uint32_t _max, uintptr_t* _outStack);

	static uint32_t getCallStackFrom(uintptr_t _returnAddress, GetCallStackFn _fn, uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
		const uint32_t max   = _skip + _max + kCallStackInternalFrames;
		uintptr_t*     stack = (uintptr_t*)BX_STACK_ALLOC(max * sizeof(uintptr_t) );

		const uint32_t num = _fn(0, max, stack);

		uint32_t first = 0;
		while (first < num
		&&     _returnAddress != stack[first])
		{
			++first;
		}

		first = min( (num == first ? 0 : first) + _skip, num);

		const uint32_t result = min(num - first, _max);
		memCopy(_outStack, &stack[first], result * sizeof(uintptr_t) );

		return result;
	}

	BX_NO_INLINE uint32_t getCallStackFast(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
		const uintptr_t returnAddress = BX_RETURN_ADDRESS();

#if BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX || BX_PLATFORM_OSX
		return getCallStackFrom(returnAddress, getCallStackSystemVAbi, _skip, _max, _outStack);
#elif BX_PLATFORM_WINDOWS && BX_CPU_X86 && BX_ARCH_32BIT
		return getCallStackFrom(returnAddress, getCallStackWinAbi, _skip, _max, _outStack);
#elif BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
		return getCallStackFrom(returnAddress, getCallStackWinRtl, _skip, _max, _outStack);
#elif BX_COMPILER_GCC || BX_COMPILER_CLANG
		return getCallStackFrom(returnAddress, getCallStackGccBuiltin, _skip, _max, _outStack);
#else
		BX_UNUSED(returnAddress, _skip, _max, _outStack);
		return 0;
#endif // BX_PLATFORM_*
	}

	BX_NO_INLINE uint32_t getCallStackExact(uint32_t _skip, uint32_t _max, uintptr_t* _outStack)
	{
		const uintptr_t returnAddress = BX_RETURN_ADDRESS();

#if BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX
		return getCallStackFrom(returnAddress, getCallStackUnwind, _skip, _max, _outStack);
#elif BX_PLATFORM_OSX
		return getCallStackFrom(returnAddress, getCallStackExecInfoBacktrace, _skip, _max, _outStack);
#elif  BX_PLATFORM_WINDOWS \
	|| BX_PLATFORM_WINRT   \
	|| BX_PLATFORM_XBOXONE
		return getCallStackFrom(returnAddress, getCallStackWinRtl, _skip, _max, _outStack);
#else
		BX_UNUSED(returnAddress, _skip, _max, _outStack);
		return 0;
#endif // BX_PLATFORM_*
	}

	static constexpr uint32_t kWidth   = 80;
	static constexpr uint32_t kWidthPc = 16;

#if BX_PLATFORM_LINUX || BX_PLATFORM_OSX || BX_PLATFORM_WINDOWS
	static constexpr uint32_t kResolveBatch       = 2048;
	static constexpr uint32_t kResolvePerRun      = BX_PLATFORM_WINDOWS ? 1024 : 2048;
	static constexpr uint32_t kResolveMaxModules  = 64;
	static constexpr uint32_t kResolveTextSize    = 1<<20;
	static constexpr uint32_t kResolveAddressSize = 24;
	static constexpr uint32_t kResolveMaxArgs     = 8;
	static constexpr uint32_t kResolveNoModule    = UINT32_MAX;

	struct ResolveFrame
	{
		uint32_t module;
		uint32_t function;
		uint32_t functionLength;
		uint32_t filePath;
		uint32_t filePathLength;
		uint32_t line;
	};

	struct ResolveModule
	{
		uintptr_t base;
		uintptr_t offset;
		uintptr_t begin;
		uintptr_t end;
		FilePath  filePath;
	};

	struct ResolveScratch
	{
		ResolveFrame  frames[kResolveBatch];
		ResolveModule modules[kResolveMaxModules];
		uint32_t      numModules;
		uint32_t      indices[kResolvePerRun];
		const char*   argv[kResolveMaxArgs + kResolvePerRun + 1];
		char          addresses[kResolvePerRun * kResolveAddressSize];
		uint32_t      textUsed;
		char          text[kResolveTextSize];
	};

	static Mutex& getResolveMutex()
	{
		static Mutex s_mutex;
		return s_mutex;
	}

	static ResolveScratch* getResolveScratch()
	{
		static ResolveScratch* s_scratch = NULL;

		if (NULL == s_scratch)
		{
			void* ptr = memoryMap(NULL, sizeof(ResolveScratch), 0, Memory::ReadWrite, ErrorIgnore{});

			if (NULL != ptr)
			{
				s_scratch = BX_PLACEMENT_NEW(ptr, ResolveScratch);
			}
		}

		return s_scratch;
	}

	static void resolveRef(ResolveScratch& _scratch, uint32_t& _outOffset, uint32_t& _outLength, const StringView& _str)
	{
		const char* text = _scratch.text;

		if (text <= _str.getPtr()
		&&  _str.getTerm() <= &text[_scratch.textUsed])
		{
			_outOffset = uint32_t(_str.getPtr() - text);
			_outLength = uint32_t(_str.getLength() );
			return;
		}

		const uint32_t length = min(uint32_t(_str.getLength() ), kResolveTextSize - _scratch.textUsed);
		memCopy(&_scratch.text[_scratch.textUsed], _str.getPtr(), length);

		_outOffset = _scratch.textUsed;
		_outLength = length;
		_scratch.textUsed += length;
	}

	static void resolveSet(ResolveScratch& _scratch, uint32_t _index, const StringView& _filePath, uint32_t _line, const StringView& _function)
	{
		ResolveFrame& frame = _scratch.frames[_index];
		resolveRef(_scratch, frame.filePath, frame.filePathLength, _filePath);
		resolveRef(_scratch, frame.function, frame.functionLength, _function);
		frame.line = _line;
	}

#	define BX_RESOLVE_TOOL (0                                                \
		|| (BX_PLATFORM_LINUX && !BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE) \
		|| BX_PLATFORM_OSX                                               \
		|| BX_CRT_MINGW                                                  \
		)

#	if BX_RESOLVE_TOOL
	static bool isResolved(const ResolveScratch& _scratch, uint32_t _index)
	{
		return 0 != _scratch.frames[_index].filePathLength;
	}

	static StringView resolveNextLine(StringView& _inoutRest)
	{
		const StringView eol  = strFind(_inoutRest, '\n');
		const StringView line = { _inoutRest.getPtr(), eol.isEmpty() ? _inoutRest.getTerm() : eol.getPtr() };
		_inoutRest = eol.isEmpty() ? StringView() : StringView(eol.getTerm(), _inoutRest.getTerm() );
		return strRTrim(line, "\r");
	}

	static bool resolveFileLine(const StringView& _text, StringView& _outFilePath, uint32_t& _outLine)
	{
		const StringView colon = strRFind(_text, ':');

		if (colon.isEmpty() )
		{
			return false;
		}

		_outFilePath = StringView(_text.getPtr(), colon.getPtr() );

		if (_outFilePath.isEmpty()
		||  0 == strCmp(_outFilePath, "??") )
		{
			return false;
		}

		int32_t line = 0;
		fromString(&line, strWord(StringView(colon.getTerm(), _text.getTerm() ) ) );
		_outLine = uint32_t(max(line, 0) );

		return true;
	}

	static StringView resolveRun(ResolveScratch& _scratch, const char* const* _argv)
	{
		Process process;

		if (!process.open(_argv, ProcessFlags::StdinNull | ProcessFlags::StdoutPipe | ProcessFlags::StderrNull) )
		{
			return StringView();
		}

		char* begin = &_scratch.text[_scratch.textUsed];
		int32_t size = 0;

		for (;;)
		{
			const int32_t left = int32_t(kResolveTextSize - _scratch.textUsed) - size;

			if (0 == left)
			{
				char discard[4<<10];

				while (0 < process.readPartial(discard, sizeof(discard) ) )
				{
				}

				break;
			}

			const int32_t got = process.readPartial(&begin[size], left);

			if (0 >= got)
			{
				break;
			}

			size += got;
		}

		process.wait();
		_scratch.textUsed += size;

		return StringView(begin, size);
	}

#		if BX_CRT_MINGW
	constexpr uint32_t kGetModuleHandleExFlagUnchangedRefcount = 0x00000002;
	constexpr uint32_t kGetModuleHandleExFlagFromAddress       = 0x00000004;
	constexpr uint32_t kPeHeaderOffset                         = 0x3c;

	static void* const kCurrentProcess = (void*)UINTPTR_MAX;

	struct PeFileHeader
	{
		uint32_t signature;
		uint16_t machine;
		uint16_t numSections;
		uint32_t timeDateStamp;
		uint32_t symbolTable;
		uint32_t numSymbols;
		uint16_t optionalHeaderSize;
		uint16_t characteristics;
	};

	struct PeSectionHeader
	{
		char     name[8];
		uint32_t virtualSize;
		uint32_t virtualAddress;
		uint32_t rawDataSize;
		uint32_t rawData;
		uint32_t relocations;
		uint32_t lineNumbers;
		uint16_t numRelocations;
		uint16_t numLineNumbers;
		uint32_t characteristics;
	};

	static bool getTextSection(uintptr_t& _outBegin, uintptr_t& _outEnd, const void* _module)
	{
		const uint8_t*         base    = (const uint8_t*)_module;
		const PeFileHeader*    header  = (const PeFileHeader*)(base + *(const uint32_t*)(base + kPeHeaderOffset) );
		const PeSectionHeader* section = (const PeSectionHeader*)( (const uint8_t*)&header[1] + header->optionalHeaderSize);

		for (uint32_t ii = 0, num = header->numSections; ii < num; ++ii)
		{
			if (0 == memCmp(section[ii].name, ".text", sizeof(".text") ) )
			{
				_outBegin = uintptr_t(base) + section[ii].virtualAddress;
				_outEnd   = _outBegin + section[ii].virtualSize;
				return true;
			}
		}

		return false;
	}

	static bool getModuleFilePath(FilePath& _outFilePath, void* _module)
	{
		wchar_t mappedUtf16[kMaxFilePath];
		const uint32_t len = K32GetMappedFileNameW(kCurrentProcess, _module, mappedUtf16, BX_COUNTOF(mappedUtf16) );

		char mapped[kMaxFilePath];

		if (0 == len
		||  BX_COUNTOF(mappedUtf16) <= len
		||  0 == fromUtf16(mapped, BX_COUNTOF(mapped), (const uint16_t*)mappedUtf16) )
		{
			return false;
		}

		const StringView kNetworkDevice = "\\Device\\Mup\\";

		if (0 == strCmpI(mapped, kNetworkDevice, kNetworkDevice.getLength() ) )
		{
			FixedStringT<kMaxFilePath> filePath("\\\\");
			filePath.append(&mapped[kNetworkDevice.getLength()]);
			_outFilePath.set(filePath);
			return true;
		}

		wchar_t drive[] = L"A:";

		for (; drive[0] <= L'Z'; ++drive[0])
		{
			wchar_t deviceUtf16[kMaxFilePath];
			char    device[kMaxFilePath];

			if (0 == QueryDosDeviceW(drive, deviceUtf16, BX_COUNTOF(deviceUtf16) )
			||  0 == fromUtf16(device, BX_COUNTOF(device), (const uint16_t*)deviceUtf16) )
			{
				continue;
			}

			const int32_t deviceLen = strLen(device);

			if (0 == strCmpI(mapped, device, deviceLen)
			&&  '\\' == mapped[deviceLen])
			{
				FixedStringT<kMaxFilePath> filePath;
				const char driveName[] = { char(drive[0]), ':', '\0' };
				filePath.append(driveName);
				filePath.append(&mapped[deviceLen]);
				_outFilePath.set(filePath);
				return true;
			}
		}

		return false;
	}
#		endif // BX_CRT_MINGW

	static uint32_t resolveModuleFind(ResolveScratch& _scratch, uintptr_t _addr)
	{
		ResolveModule module;

#		if BX_CRT_MINGW
		HINSTANCE__* handle = NULL;

		if (0 == GetModuleHandleExW(
			  kGetModuleHandleExFlagFromAddress | kGetModuleHandleExFlagUnchangedRefcount
			, (const wchar_t*)_addr
			, &handle
			)
		||  NULL == handle)
		{
			return kResolveNoModule;
		}

		module.base = uintptr_t(handle);
#		else
		Dl_info info;

		if (0 == dladdr( (const void*)_addr, &info)
		||  NULL == info.dli_fbase)
		{
			return kResolveNoModule;
		}

		module.base = uintptr_t(info.dli_fbase);
#		endif // BX_CRT_MINGW

		for (uint32_t ii = 0, num = _scratch.numModules; ii < num; ++ii)
		{
			if (module.base == _scratch.modules[ii].base)
			{
				return ii;
			}
		}

		if (kResolveMaxModules == _scratch.numModules)
		{
			return kResolveNoModule;
		}

		module.offset = 0;
		module.begin  = 0;
		module.end    = UINTPTR_MAX;

#		if BX_CRT_MINGW
		if (!getTextSection(module.begin, module.end, handle)
		||  !getModuleFilePath(module.filePath, handle) )
		{
			return kResolveNoModule;
		}

		module.offset = module.begin;
#		else
		Dl_info self;

		if (NULL == info.dli_fname
		||  (0 != dladdr( (const void*)&resolveCallstack, &self) && info.dli_fbase == self.dli_fbase) )
		{
			module.filePath.set(Dir::Executable);
		}
		else
		{
			module.filePath.set(info.dli_fname);
		}

#			if BX_PLATFORM_LINUX
		if (ET_DYN == ( (const ElfW(Ehdr)*)info.dli_fbase)->e_type)
		{
			module.offset = module.base;
		}
#			endif // BX_PLATFORM_LINUX
#		endif // BX_CRT_MINGW

		_scratch.modules[_scratch.numModules] = module;
		return _scratch.numModules++;
	}

	static void resolveTool(ResolveScratch& _scratch, const uintptr_t* _stack, uint32_t _num)
	{
		_scratch.numModules = 0;

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			_scratch.frames[ii].module = 0 == _stack[ii] || isResolved(_scratch, ii)
				? kResolveNoModule
				: resolveModuleFind(_scratch, _stack[ii] - 1)
				;
		}

		for (uint32_t mm = 0, numModules = _scratch.numModules; mm < numModules; ++mm)
		{
			const ResolveModule& module = _scratch.modules[mm];

#		if BX_PLATFORM_OSX
			char base[kResolveAddressSize];
			snprintf(base, BX_COUNTOF(base), "0x%" PRIxPTR, module.base);

			FixedString1024 dsym(module.filePath);
			dsym.append(".dSYM/Contents/Resources/DWARF/");
			dsym.append(module.filePath.getFileName() );

			FileInfo fi;
			const FilePath object = stat(fi, FilePath(dsym) )
				? FilePath(dsym)
				: module.filePath
				;
#		endif // BX_PLATFORM_OSX

			for (uint32_t ii = 0; ii < _num;)
			{
				uint32_t numArgs = 0;

#		if BX_PLATFORM_OSX
				_scratch.argv[numArgs++] = "atos";
				_scratch.argv[numArgs++] = "--fullPath";
				_scratch.argv[numArgs++] = "-o";
				_scratch.argv[numArgs++] = object.getCPtr();
				_scratch.argv[numArgs++] = "-l";
				_scratch.argv[numArgs++] = base;
#		else
				_scratch.argv[numArgs++] = "addr2line";
				_scratch.argv[numArgs++] = "-C";
				_scratch.argv[numArgs++] = "-f";
#			if BX_CRT_MINGW
				_scratch.argv[numArgs++] = "-j";
				_scratch.argv[numArgs++] = ".text";
#			endif // BX_CRT_MINGW
				_scratch.argv[numArgs++] = "-e";
				_scratch.argv[numArgs++] = module.filePath.getCPtr();
#		endif // BX_PLATFORM_OSX

				uint32_t numIndices = 0;

				for (; ii < _num && numIndices < kResolvePerRun; ++ii)
				{
					const uintptr_t addr = _stack[ii] - 1;

					if (mm != _scratch.frames[ii].module
					||  module.begin > addr
					||  module.end  <= addr)
					{
						continue;
					}

					char* address = &_scratch.addresses[numIndices * kResolveAddressSize];
					snprintf(address, kResolveAddressSize, "0x%" PRIxPTR, addr - module.offset);

					_scratch.argv[numArgs++]           = address;
					_scratch.indices[numIndices++] = ii;
				}

				_scratch.argv[numArgs] = NULL;

				if (0 == numIndices)
				{
					continue;
				}

				StringView rest = resolveRun(_scratch, _scratch.argv);

				for (uint32_t jj = 0; jj < numIndices && !rest.isEmpty(); ++jj)
				{
					StringView filePath;
					uint32_t   line = 0;

#		if BX_PLATFORM_OSX
					const StringView text     = resolveNextLine(rest);
					const StringView in       = strFind(text, " (in ");
					const StringView function = in.isEmpty() ? StringView() : StringView(text.getPtr(), in.getPtr() );
					const StringView open     = strRFind(text, '(');

					if (in.isEmpty()
					||  open.isEmpty()
					||  open.getPtr() < in.getTerm()
					||  !resolveFileLine(strRTrim(StringView(open.getTerm(), text.getTerm() ), ")"), filePath, line) )
					{
						filePath = StringView();
					}
#		else
					const StringView name     = resolveNextLine(rest);
					const StringView fileLine = resolveNextLine(rest);
					const StringView function = 0 == strCmp(name, "??") ? StringView() : name;

					if (!resolveFileLine(fileLine, filePath, line) )
					{
						filePath = StringView();
					}
#		endif // BX_PLATFORM_OSX

					const uint32_t index = _scratch.indices[jj];
					ResolveFrame&  frame = _scratch.frames[index];

					if (!filePath.isEmpty() )
					{
						resolveSet(_scratch, index, filePath, line, function);
					}
					else if (0 == frame.functionLength)
					{
						resolveRef(_scratch, frame.function, frame.functionLength, function);
					}
				}
			}
		}
	}
#	endif // BX_RESOLVE_TOOL

#	if BX_CONFIG_CALLSTACK_USE_LIB_BACKTRACE
	struct BacktraceResolve
	{
		ResolveScratch* scratch;
		uint32_t        index;
	};

	static void backtraceSymInfoCb(void* _data, uintptr_t _pc, const char* _symName, uintptr_t _symVal, uintptr_t _symSize)
	{
		BX_UNUSED(_pc, _symVal, _symSize);

		if (NULL == _symName)
		{
			return;
		}

		BacktraceResolve& br = *(BacktraceResolve*)_data;
		ResolveFrame& frame = br.scratch->frames[br.index];

		char   demangled[4096];
		size_t demangledLen = BX_COUNTOF(demangled);
		int32_t status;
		abi::__cxa_demangle(_symName, demangled, &demangledLen, &status);

		resolveRef(*br.scratch, frame.function, frame.functionLength, 0 == status ? StringView(demangled) : StringView(_symName) );
	}

	static int backtraceFullCb(void* _data, uintptr_t _pc, const char* _fileName, int32_t _lineNo, const char* _function)
	{
		BX_UNUSED(_pc, _function);

		if (NULL != _fileName)
		{
			BacktraceResolve& br = *(BacktraceResolve*)_data;
			ResolveFrame& frame = br.scratch->frames[br.index];
			resolveRef(*br.scratch, frame.filePath, frame.filePathLength, StringView(_fileName) );
			frame.line = uint32_t(max(_lineNo, 0) );
		}

		return 1;
	}

	static void resolveBatch(ResolveScratch& _scratch, const uintptr_t* _stack, uint32_t _num)
	{
		static struct backtrace_state* s_state = backtrace_create_state(NULL, 0, NULL, NULL);

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			if (0 != _stack[ii])
			{
				BacktraceResolve br = { &_scratch, ii };
				backtrace_pcinfo(s_state, _stack[ii] - 1, backtraceFullCb, NULL, &br);
				backtrace_syminfo(s_state, _stack[ii] - 1, backtraceSymInfoCb, NULL, &br);
			}
		}
	}

#	elif BX_PLATFORM_LINUX || BX_PLATFORM_OSX
	static void resolveBatch(ResolveScratch& _scratch, const uintptr_t* _stack, uint32_t _num)
	{
		resolveTool(_scratch, _stack, _num);
	}

#	elif BX_PLATFORM_WINDOWS
	struct DbgHelpSymbolInfo
	{
		uint32_t SizeOfStruct;
		uint32_t TypeIndex;
		uint64_t Reserved[2];
		uint32_t Index;
		uint32_t Size;
		uint64_t ModBase;
		uint32_t Flags;
		uint64_t Value;
		uint64_t Address;
		uint32_t Register;
		uint32_t Scope;
		uint32_t Tag;
		uint32_t NameLen;
		uint32_t MaxNameLen;
		char     Name[512];
	};

	struct ImageHlpLine
	{
		uint32_t    SizeOfStruct;
		void*       Key;
		uint32_t    LineNumber;
		const char* FileName;
		uintptr_t   Address;
	};

	using SymInitializeFn      = bool     (__stdcall*)(void* _process, const char* _userSearchPath, bool _invadeProcess);
	using SymSetOptionsFn      = uint32_t (__stdcall*)(uint32_t _options);
	using SymFromAddrFn        = bool     (__stdcall*)(void* _process, uint64_t _address, uint64_t* _outDisplacement, DbgHelpSymbolInfo* _inoutSymbol);
	using SymGetLineFromAddrFn = bool     (__stdcall*)(void* _process, uintptr_t _address, uint32_t* _outDisplacement, ImageHlpLine* _inoutLine);

	constexpr uint32_t kSymOptUndName       = 0x00000002;
	constexpr uint32_t kSymOptDeferredLoads = 0x00000004;
	constexpr uint32_t kSymOptLoadLines     = 0x00000010;
	constexpr uint32_t kSymFlagExport       = 0x00000200;

	struct DbgHelp
	{
		DbgHelp()
		{
			if constexpr (!BX_CONFIG_CALLSTACK_USE_DBGHELP)
			{
				return;
			}

			void* dll = dlopen("dbghelp.dll");

			if (NULL == dll)
			{
				return;
			}

			const SymInitializeFn      symInitialize      = dlsym<SymInitializeFn     >(dll, "SymInitialize");
			const SymSetOptionsFn      symSetOptions      = dlsym<SymSetOptionsFn     >(dll, "SymSetOptions");
			const SymFromAddrFn        symFromAddr        = dlsym<SymFromAddrFn       >(dll, "SymFromAddr");
			const SymGetLineFromAddrFn symGetLineFromAddr = dlsym<SymGetLineFromAddrFn>(dll, BX_ARCH_32BIT ? "SymGetLineFromAddr" : "SymGetLineFromAddr64");

			if (NULL == symInitialize
			||  NULL == symSetOptions
			||  NULL == symFromAddr
			||  NULL == symGetLineFromAddr)
			{
				return;
			}

			symSetOptions(kSymOptUndName | kSymOptDeferredLoads | kSymOptLoadLines);

			char symCache[1024] = "SRV*";
			uint32_t len = BX_COUNTOF(symCache) - 4;

			if (getEnv(symCache + 4, &len, "TEMP") )
			{
				len += 4;
				snprintf(symCache + len, BX_COUNTOF(symCache) - len, "\\SymbolCache*http://msdl.microsoft.com/download/symbols;");
			}
			else
			{
				symCache[0] = '\0';
			}

			if (symInitialize(kDbgHelpProcess, symCache, true) )
			{
				m_symFromAddr        = symFromAddr;
				m_symGetLineFromAddr = symGetLineFromAddr;
			}
		}

		static inline void* const kDbgHelpProcess = (void*)UINTPTR_MAX;

		SymFromAddrFn        m_symFromAddr        = NULL;
		SymGetLineFromAddrFn m_symGetLineFromAddr = NULL;
	};

	static void resolveBatch(ResolveScratch& _scratch, const uintptr_t* _stack, uint32_t _num)
	{
		static DbgHelp s_dbgHelp;

		if (NULL != s_dbgHelp.m_symFromAddr)
		{
			for (uint32_t ii = 0; ii < _num; ++ii)
			{
				if (0 == _stack[ii])
				{
					continue;
				}

				const uintptr_t addr = _stack[ii] - 1;

				DbgHelpSymbolInfo symbol = {};
				symbol.SizeOfStruct = sizeof(DbgHelpSymbolInfo) - sizeof(symbol.Name);
				symbol.MaxNameLen   = sizeof(symbol.Name);

				ImageHlpLine line = {};
				line.SizeOfStruct = sizeof(ImageHlpLine);

				uint32_t displacement = 0;

				uint64_t symbolDisplacement = 0;
				char     exported[BX_COUNTOF(symbol.Name) + kResolveAddressSize];

				StringView function;

				if (s_dbgHelp.m_symFromAddr(DbgHelp::kDbgHelpProcess, addr, &symbolDisplacement, &symbol) )
				{
					function = 0 != (symbol.Flags & kSymFlagExport)
						? StringView(exported, snprintf(exported, BX_COUNTOF(exported), "%s+0x%" PRIx64, symbol.Name, symbolDisplacement) )
						: StringView(symbol.Name)
						;
				}

				const bool hasLine = true
					&& s_dbgHelp.m_symGetLineFromAddr(DbgHelp::kDbgHelpProcess, addr, &displacement, &line)
					&& NULL != line.FileName
					;

				resolveSet(_scratch, ii, hasLine ? StringView(line.FileName) : StringView(), hasLine ? line.LineNumber : 0, function);
			}
		}

#		if BX_CRT_MINGW
		resolveTool(_scratch, _stack, _num);
#		endif // BX_CRT_MINGW
	}
#	endif // BX_PLATFORM_*

	uint32_t resolveCallstack(const uintptr_t* _stack, uint32_t _num, ResolveCallstackFn _fn, void* _userData)
	{
		MutexScope scope(getResolveMutex() );

		ResolveScratch* scratch = getResolveScratch();
		uint32_t numResolved = 0;

		for (uint32_t begin = 0; begin < _num; begin += kResolveBatch)
		{
			const uint32_t num = min(_num - begin, kResolveBatch);

			if (NULL == scratch)
			{
				for (uint32_t ii = 0; ii < num; ++ii)
				{
					_fn(_userData, begin + ii, StringView(), 0, StringView() );
				}

				continue;
			}

			scratch->textUsed = 0;
			memSet(scratch->frames, 0, num * sizeof(ResolveFrame) );

			resolveBatch(*scratch, &_stack[begin], num);

			for (uint32_t ii = 0; ii < num; ++ii)
			{
				const ResolveFrame& frame = scratch->frames[ii];
				const StringView function(&scratch->text[frame.function], int32_t(frame.functionLength) );

				if (0 == frame.filePathLength)
				{
					_fn(_userData, begin + ii, StringView(), 0, function);
					continue;
				}

				const FilePath filePath(StringView(&scratch->text[frame.filePath], int32_t(frame.filePathLength) ) );
				_fn(_userData, begin + ii, filePath, frame.line, function);

				++numResolved;
			}
		}

		return numResolved;
	}

#else

	uint32_t resolveCallstack(const uintptr_t* _stack, uint32_t _num, ResolveCallstackFn _fn, void* _userData)
	{
		BX_UNUSED(_stack);

		for (uint32_t ii = 0; ii < _num; ++ii)
		{
			_fn(_userData, ii, StringView(), 0, StringView() );
		}

		return 0;
	}

#endif // BX_PLATFORM_LINUX || BX_PLATFORM_OSX || BX_PLATFORM_WINDOWS

	struct WriteCallstack
	{
		WriterI*         writer;
		Error*           err;
		const uintptr_t* stack;
		int32_t          total;
	};

	static void writeCallstackFrame(void* _userData, uint32_t _index, const StringView& _filePath, uint32_t _line, const StringView& _function)
	{
		WriteCallstack& wc = *(WriteCallstack*)_userData;

		if (!wc.err->isOk() )
		{
			return;
		}

		const StringView filePath = strTail(_filePath.isEmpty() ? StringView("<Unknown?>") : _filePath, kWidth);
		const StringView function = _function.isEmpty() ? StringView("<Unknown?>") : _function;

		wc.total += write(wc.writer, wc.err
			, "\t%2d: %-*S % 6d  %*p  %S\n"
			, _index
			, kWidth
			, &filePath
			, 0 == _line ? -1 : int32_t(_line)
			, kWidthPc
			, wc.stack[_index]
			, &function
			);
	}

	int32_t writeCallstack(WriterI* _writer, const uintptr_t* _stack, uint32_t _num, Error* _err)
	{
		WriteCallstack wc = { _writer, _err, _stack, 0 };

		wc.total += write(_writer, _err, "Callstack (%d):\n", _num);
		wc.total += write(_writer, _err, "\t #: %-*s   Line  %-*s  Function ---\n", kWidth, "File ---", kWidthPc, "PC ---");

		resolveCallstack(_stack, _num, writeCallstackFrame, &wc);

		return wc.total;
	}

	void debugOutputCallstack(uint32_t _skip)
	{
		char temp[8192];
		StaticMemoryBlockWriter smb(temp, BX_COUNTOF(temp) );

		uintptr_t stack[kMaxCallStackFrames];
		const uint32_t  num = getCallStackExact(_skip + 1 /* skip self */, BX_COUNTOF(stack), stack);
		const int32_t total = writeCallstack(&smb, stack, num, ErrorIgnore{});

		write(getDebugOut(), temp, total, ErrorIgnore{});
	}

#if BX_CONFIG_EXCEPTION_HANDLING_USE_POSIX_SIGNALS
	struct SignalInfo
	{
		int32_t signalId;
		const char* name;
	};

	static const SignalInfo s_signalInfo[] =
	{   // Linux
		{ /*  4 */ SIGILL,  "SIGILL - Illegal instruction signal."     },
		{ /*  5 */ SIGTRAP, "SIGTRAP - Trap signal."                   },
		{ /*  6 */ SIGABRT, "SIGABRT - Abort signal."                  },
		{ /*  7 */ SIGBUS,  "SIGBUS - Bus error signal."               },
		{ /*  8 */ SIGFPE,  "SIGFPE - Floating point error signal."    },
		{ /* 11 */ SIGSEGV, "SIGSEGV - Segmentation violation signal." },
	};

	struct ExceptionHandler
	{
		ExceptionHandler()
		{
			BX_TRACE("ExceptionHandler - POSIX");

			stack_t stack = {};
			stack.ss_sp    = s_stack;
			stack.ss_size  = sizeof(s_stack);
			stack.ss_flags = 0;
			sigaltstack(&stack, &m_oldStack);

			struct sigaction sa = {};
			sa.sa_handler   = NULL;
			sa.sa_sigaction = signalActionHandler;
			sa.sa_mask      = { 0 };
			sa.sa_flags     = SA_ONSTACK | SA_SIGINFO;

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_signalInfo); ++ii)
			{
				sigaction(s_signalInfo[ii].signalId, &sa, &m_oldSignalAction[ii]);
			}
		}

		~ExceptionHandler()
		{
		}

		static void signalActionHandler(int32_t _signalId, siginfo_t* _info, void* _context)
		{
			BX_UNUSED(_context);

			const char* name = "Unknown signal?";

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_signalInfo); ++ii)
			{
				const SignalInfo& signalInfo = s_signalInfo[ii];

				if (signalInfo.signalId == _signalId)
				{
					name = signalInfo.name;
					break;
				}
			}

			if (assertFunction(Location("Exception Handler", UINT32_MAX), 2
				, "%s SIGNAL %d, ERRNO %d, CODE %d"
				, name
				, _info->si_signo
				, _info->si_errno
				, _info->si_code
				) )
			{
				exit(kExitFailure, false);
			}
		}

		static constexpr uint32_t kExceptionStackSize = 64<<10;

		static char s_stack[kExceptionStackSize];

		stack_t m_oldStack;
		struct sigaction m_oldSignalAction[BX_COUNTOF(s_signalInfo)];
	};

	char ExceptionHandler::s_stack[kExceptionStackSize];

#elif BX_CONFIG_EXCEPTION_HANDLING_USE_WINDOWS_SEH

	struct ExceptionInfo
	{
		uint32_t exceptionCode;
		const char* name;
	};

	static const ExceptionInfo s_exceptionInfo[] =
	{   // Windows
		{ /* EXCEPTION_BREAKPOINT            */ 0x80000003u, "Breakpoint."                },
		{ /* EXCEPTION_ACCESS_VIOLATION      */ 0xc0000005u, "Access violation."          },
		{ /* EXCEPTION_IN_PAGE_ERROR         */ 0xc0000006u, "In page error."             },
		{ /* EXCEPTION_ILLEGAL_INSTRUCTION   */ 0xc000001du, "Illegal instruction."       },
		{ /* EXCEPTION_INT_DIVIDE_BY_ZERO    */ 0xc0000094u, "Integer divide by zero."    },
		{ /* EXCEPTION_PRIV_INSTRUCTION      */ 0xc0000096u, "Privileged instruction."    },
		{ /* EXCEPTION_STACK_OVERFLOW        */ 0xc00000fdu, "Stack overflow."            },
		{ /* STATUS_HEAP_CORRUPTION          */ 0xc0000374u, "Heap corruption."           },
	};

	constexpr uint32_t kExceptionHeapCorruption = 0xc0000374u;

	struct ExceptionRecord
	{
		uint32_t exceptionCode;
		uint32_t exceptionFlags;

		ExceptionRecord* exceptionRecord;

		uintptr_t exceptionAddress;
		uint32_t  numberParameters;
		uintptr_t exceptionInformation[15];
	};

	struct ExceptionPointers
	{
		ExceptionRecord* exceptionRecord;
		void* contextRecord;
	};

	typedef uint32_t (__stdcall* TopLevelExceptionFilterFn)(ExceptionPointers* _exceptionInfo);
	typedef TopLevelExceptionFilterFn (__stdcall* SetUnhandledExceptionFilterFn)(TopLevelExceptionFilterFn _topLevelExceptionFilter);
	using VectoredExceptionHandlerFn    = int32_t (__stdcall*)(ExceptionPointers* _exceptionInfo);
	using AddVectoredExceptionHandlerFn = void* (__stdcall*)(uint32_t _first, VectoredExceptionHandlerFn _handler);

#if BX_CRT_MSVC || BX_CRT_MINGW
	template<uint16_t MaxCapacityT>
	static void wcharToNarrow(FixedStringT<MaxCapacityT>& _dst, const wchar_t* _src)
	{
		if (NULL == _src)
		{
			_dst.set("<unknown>");
			return;
		}

		typename FixedStringT<MaxCapacityT>::Pod& pod = _dst.asPod();
		const uint32_t last = MaxCapacityT - 1;
		uint32_t ii = 0;
		for (; ii < last && _src[ii] != L'\0'; ++ii)
		{
			const wchar_t wc = _src[ii];
			pod.storage[ii] = (wc >= 0x20 && wc < 0x7f) ? char(wc) : '?';
		}
		pod.storage[ii] = '\0';
		pod.len = int32_t(ii);
	}

	static void invalidParameterHandler(const wchar_t* _expression, const wchar_t* _function, const wchar_t* _file, unsigned int _line, uintptr_t /*_reserved*/)
	{
		FixedString256 expression;
		FixedString256 function;
		FixedString1024 file;
		wcharToNarrow(expression, _expression);
		wcharToNarrow(function,   _function);
		wcharToNarrow(file,       _file);

		const StringView svExpression = expression;
		const StringView svFunction   = function;
		const StringView svFile       = file;

		if (assertFunction(
			  Location("MSVC CRT Debug Error", UINT32_MAX)
			, 3
			, "CRT Invalid parameter: %S (%S:%u) %S"
			, &svFunction
			, &svFile
			, _line
			, &svExpression
			) )
		{
			exit(kExitFailure, false);
		}
	}

	static void pureCallHandler()
	{
		if (assertFunction(Location("Exception Handler", UINT32_MAX), 1, "CRT Pure virtual function call.") )
		{
			exit(kExitFailure, false);
		}
	}
#endif // BX_CRT_MSVC || BX_CRT_MINGW

	static void __cdecl abortSignalHandler(int /*_signal*/)
	{
		if (assertFunction(Location("Exception Handler", UINT32_MAX), 1, "SIGABRT - Abort signal.") )
		{
			exit(kExitFailure, false);
		}
	}

#if BX_CRT_MSVC
#	if BX_CONFIG_DEBUG
	static int __cdecl crtReportHook(int _reportType, char* _message, int* _returnValue)
	{
		const char* type = "Report";
		switch (_reportType)
		{
		case 0 /*_CRT_WARN  */: type = "Warning"; break;
		case 1 /*_CRT_ERROR */: type = "Error";   break;
		case 2 /*_CRT_ASSERT*/: type = "Assert";  break;
		default: break;
		}

		if (assertFunction(
			  Location("MSVC CRT Debug Error", UINT32_MAX)
			, 3
			, "CRT %s: %s"
			, type
			, NULL != _message ? _message : "<unknown>"
			) )
		{
			exit(kExitFailure, false);
		}

		if (NULL != _returnValue)
		{
			*_returnValue = 0;
		}

		return 1 /* TRUE: report handled, suppress dialog */;
	}
#	endif // BX_CONFIG_DEBUG
#endif // BX_CRT_MSVC

	struct ExceptionHandler
	{
		ExceptionHandler()
		{
			void* kernel32Dll = bx::dlopen("kernel32.dll");

			if (NULL != kernel32Dll)
			{
				SetUnhandledExceptionFilterFn setUnhandledExceptionFilter = bx::dlsym<SetUnhandledExceptionFilterFn>(kernel32Dll, "SetUnhandledExceptionFilter");

				if (NULL != setUnhandledExceptionFilter)
				{
					BX_TRACE("ExceptionHandler - Windows SEH");
					setUnhandledExceptionFilter(topLevelExceptionFilter);
				}

				// Heap corruption ends the process without the unhandled exception filter.
				AddVectoredExceptionHandlerFn addVectoredExceptionHandler = bx::dlsym<AddVectoredExceptionHandlerFn>(kernel32Dll, "AddVectoredExceptionHandler");

				if (NULL != addVectoredExceptionHandler)
				{
					addVectoredExceptionHandler(1, vectoredExceptionHandler);
				}

				bx::dlclose(kernel32Dll);
			}

#if BX_CRT_MSVC
			// Suppress Windows error mode dialogs ("application has stopped working").
			SetErrorMode(0
				| 0x0001 /* SEM_FAILCRITICALERRORS */
				| 0x0002 /* SEM_NOGPFAULTERRORBOX  */
				);

			// Suppress the "abort() has been called" message box and Windows Error Reporting.
			_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);

			_set_thread_local_invalid_parameter_handler(invalidParameterHandler);

#	if BX_CONFIG_DEBUG
			// Route _CrtDbgReport "Debug Error!" dialogs through bx assert handler.
			_CrtSetReportMode(_CRT_WARN,   _CRTDBG_MODE_DEBUG);
			_CrtSetReportMode(_CRT_ERROR,  _CRTDBG_MODE_DEBUG);
			_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_DEBUG);
			_CrtSetReportHook(crtReportHook);
#	endif // BX_CONFIG_DEBUG
#endif // BX_CRT_MSVC

#if BX_CRT_MSVC || BX_CRT_MINGW
			// Route CRT invalid parameter and pure virtual call into bx assert handler.
			_set_invalid_parameter_handler(invalidParameterHandler);
			_set_purecall_handler(pureCallHandler);
#endif // BX_CRT_MSVC || BX_CRT_MINGW

			// abort() raises SIGABRT, not an exception the filter sees.
			signal(SIGABRT, abortSignalHandler);
		}

		static int32_t __stdcall vectoredExceptionHandler(ExceptionPointers* _info)
		{
			static uint32_t s_reported = 0;

			if (kExceptionHeapCorruption == _info->exceptionRecord->exceptionCode
			&&  0 == atomicExchange<uint32_t>(&s_reported, 1) )
			{
				topLevelExceptionFilter(_info);
			}

			return 0 /* EXCEPTION_CONTINUE_SEARCH */;
		}

		static uint32_t __stdcall topLevelExceptionFilter(ExceptionPointers* _info)
		{
			const char* name = "Unknown signal?";

			const uint32_t exceptionCode = _info->exceptionRecord->exceptionCode;

			for (uint32_t ii = 0; ii < BX_COUNTOF(s_exceptionInfo); ++ii)
			{
				const ExceptionInfo& signal = s_exceptionInfo[ii];

				if (signal.exceptionCode == exceptionCode)
				{
					name = signal.name;
					break;
				}
			}

			uintptr_t stack[kMaxCallStackFrames];
			const uint32_t num = getCallStackExact(0, BX_COUNTOF(stack), stack);

			uint32_t skip = 0;
			while (skip < num
			&&     _info->exceptionRecord->exceptionAddress != stack[skip])
			{
				++skip;
			}

			if (assertFunction(Location("Exception Handler", UINT32_MAX), num == skip ? 0 : skip
				, "%s Exception Code %x"
				, name
				, _info->exceptionRecord->exceptionCode
				) )
			{
				exit(kExitFailure, false);
			}

			return 0 /* EXCEPTION_CONTINUE_SEARCH */;
		}
	};

#else // Noop exception handler

	class ExceptionHandler
	{
	public:
		ExceptionHandler()
		{
			BX_TRACE("ExceptionHandler - Noop");
		}
	};

#endif // BX_CONFIG_EXCEPTION_HANDLING_*

	void installExceptionHandler()
	{
		static bool s_installed = false;

		if (!s_installed)
		{
			s_installed = true;

			static ExceptionHandler s_exceptionHandler;
		}
	}

	namespace
	{
		constexpr uint32_t kErrorContextBlockShift = 8;
		constexpr uint32_t kErrorContextBlockSize  = 1u << kErrorContextBlockShift;
		constexpr uint32_t kErrorContextNumBlocks  = BX_CONFIG_ERROR_CONTEXT_RING_SIZE >> kErrorContextBlockShift;
		constexpr uint32_t kErrorContextMaxBlocks  = BX_CONFIG_ERROR_CONTEXT_MAX_SIZE  >> kErrorContextBlockShift;

		struct ErrorContextHeader
		{
			uintptr_t frames[kMaxCallStackFrames];
			uint32_t  numFrames;
			uint32_t  numBlocks;
		};

		static_assert(sizeof(ErrorContextHeader) < kErrorContextBlockSize * kErrorContextMaxBlocks, "ErrorContextHeader leaves no room for text.");

		BX_ALIGN_DECL_16(uint8_t s_errorContextRing[kErrorContextNumBlocks * kErrorContextBlockSize]);

		uint32_t s_errorContextHead = 1;

		uint8_t* errorContextBlock(uint32_t _block)
		{
			return &s_errorContextRing[(_block % kErrorContextNumBlocks) * kErrorContextBlockSize];
		}

		bool isErrorContextIntact(uint32_t _start)
		{
			const uint32_t head = atomicLoad(&s_errorContextHead);

			return head - _start <= kErrorContextNumBlocks;
		}

		uint32_t reserveErrorContext(uint32_t _numBlocks)
		{
			for (;;)
			{
				const uint32_t head  = atomicLoad(&s_errorContextHead);
				const uint32_t index = head % kErrorContextNumBlocks;

				const uint32_t wrapped = index + _numBlocks > kErrorContextNumBlocks
					? head + (kErrorContextNumBlocks - index)
					: head
					;
				const uint32_t start = 0 == wrapped ? kErrorContextNumBlocks : wrapped;

				if (head == atomicCompareAndSwap<uint32_t>(&s_errorContextHead, head, start + _numBlocks) )
				{
					return start;
				}
			}
		}

	} // namespace

	ErrorContext::ErrorContext(Error* _err, ErrorResult _result, const StringLiteral& _msg, int32_t _size, uint32_t _skip, const Location& _location)
		: m_err(NULL)
		, m_text(NULL)
		, m_max(0)
		, m_len(0)
		, m_start(0)
	{
		if (NULL == _err
		||  !_err->isOk() )
		{
			return;
		}

		_err->setError(_result, _msg, _location);

		const uint32_t size      = uint32_t(sizeof(ErrorContextHeader) ) + uint32_t(max(_size, 0) ) + 1;
		const uint32_t numBlocks = min( (size + kErrorContextBlockSize - 1) >> kErrorContextBlockShift, kErrorContextMaxBlocks);

		m_start = reserveErrorContext(numBlocks);

		ErrorContextHeader* header = (ErrorContextHeader*)errorContextBlock(m_start);
		header->numFrames = getCallStackFast(_skip + 1 /* skip self */, kMaxCallStackFrames, header->frames);
		header->numBlocks = numBlocks;

		m_err   = _err;
		m_text  = (char*)(header + 1);
		m_max   = int32_t(numBlocks * kErrorContextBlockSize - sizeof(ErrorContextHeader) );
		m_text[0] = '\0';
	}

	ErrorContext::~ErrorContext()
	{
		if (NULL != m_err)
		{
			m_err->m_context = m_start;
		}
	}

	int32_t ErrorContext::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_UNUSED(_err);

		if (NULL == m_text)
		{
			return 0;
		}

		const int32_t size = clamp(_size, 0, m_max - 1 - m_len);
		memCopy(&m_text[m_len], _data, size);
		m_len += size;
		m_text[m_len] = '\0';

		return size;
	}

	int32_t write(WriterI* _writer, const Error& _error, bool _callstack, Error* _err)
	{
		const uint32_t start = _error.getContext();

		if (0 == start)
		{
			return 0;
		}

		const StringView overwritten("Error context was overwritten.\n");

		if (!isErrorContextIntact(start) )
		{
			return write(_writer, overwritten, _err);
		}

		BX_ALIGN_DECL_16(uint8_t copy[kErrorContextMaxBlocks * kErrorContextBlockSize]);
		const ErrorContextHeader* ring = (const ErrorContextHeader*)errorContextBlock(start);
		const uint32_t numBlocks = clamp<uint32_t>(ring->numBlocks, 1, kErrorContextMaxBlocks);
		memCopy(copy, ring, numBlocks * kErrorContextBlockSize);

		if (!isErrorContextIntact(start) )
		{
			return write(_writer, overwritten, _err);
		}

		const ErrorContextHeader* header = (const ErrorContextHeader*)copy;
		const char*   text    = (const char*)(header + 1);
		const int32_t maxText = int32_t(numBlocks * kErrorContextBlockSize - sizeof(ErrorContextHeader) );

		int32_t total = write(_writer, StringView(text, strLen(text, maxText) ), _err);

		if (_callstack)
		{
			total += writeCallstack(_writer, header->frames, min(header->numFrames, kMaxCallStackFrames), _err);
		}

		return total;
	}

} // namespace bx
