/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_DEBUG_H_HEADER_GUARD
#define BX_DEBUG_H_HEADER_GUARD

#include "platform.h"

#include <stdint.h> // uint32_t
#include <stdarg.h> // va_list

/// Address of current stack frame.
#if BX_COMPILER_MSVC
extern "C" void* _AddressOfReturnAddress();
#	pragma intrinsic(_AddressOfReturnAddress)
#	define BX_STACK_FRAME_ADDRESS() uintptr_t(_AddressOfReturnAddress() )
#else
#	define BX_STACK_FRAME_ADDRESS() uintptr_t(__builtin_frame_address(0) )
#endif // BX_COMPILER_MSVC

namespace bx
{
	class  Error;
	class  StringView;
	struct WriterI;

	/// Maximum number of stack frames bx captures for callstacks it writes.
	constexpr uint32_t kMaxCallStackFrames = 32;

	/// Break in debugger.
	///
	void debugBreak();

	/// Check whether a debugger is present or not.
	///
	/// @returns True when debugger is present. Otherwise returns false.
	///
	bool isDebuggerPresent();

	/// Write string to debug output.
	///
	/// @param[in] _str Zero terminated string to write.
	///
	void debugOutput(const char* _str);

	/// Write string to debug output.
	///
	/// @param[in] _str StringView to write.
	///
	void debugOutput(const StringView& _str);

	/// Write formatted string to debug output.
	///
	void debugPrintfVargs(const char* _format, va_list _argList);

	/// Write formatted string to debug output.
	///
	void debugPrintf(const char* _format, ...);

	/// Write hex data into debug output.
	///
	void debugPrintfData(const void* _data, uint32_t _size, const char* _format, ...);

	/// Return debug output writer.
	///
	/// @returns Debug output writer.
	///
	WriterI* getDebugOut();

	/// Capture current callstack fast.
	///
	/// @param[in]  _skip Skip top N stack frames.
	/// @param[in]  _max Maximum frame to capture.
	/// @param[out] _outStack Stack frames array. Must be at least `_max` elements.
	///
	/// @returns Number of stack frames captured.
	///
	uint32_t getCallStackFast(uint32_t _skip, uint32_t _max, uintptr_t* _outStack);

	/// Capture current callstack with slower but more accurate method.
	///
	/// @param[in]  _skip Skip top N stack frames.
	/// @param[in]  _max Maximum frame to capture.
	/// @param[out] _outStack Stack frames array. Must be at least `_max` elements.
	///
	/// @returns Number of stack frames captured.
	///
	uint32_t getCallStackExact(uint32_t _skip, uint32_t _max, uintptr_t* _outStack);

	/// Set bounds of stack calling thread is running on. Thread that switches to stack other
	/// than its own (fiber, coroutine) has to set it for `getCallStackFast` to capture callstack
	/// there, and reset it when it switches back.
	///
	/// @param[in] _low Lowest address of stack, 0 for thread's own stack.
	/// @param[in] _high Address past the end of stack, 0 for thread's own stack.
	///
	void setCallStackBounds(uintptr_t _low, uintptr_t _high);

	/// Called by `resolveCallstack` for each frame, in order.
	///
	/// @param[in] _userData User data.
	/// @param[in] _index Index of frame in call stack.
	/// @param[in] _filePath Source file path, full and normalized, empty when unknown.
	/// @param[in] _line Source line, 0 when unknown.
	/// @param[in] _function Function name, demangled, empty when unknown.
	///
	using ResolveCallstackFn = void (*)(
		  void* _userData
		, uint32_t _index
		, const StringView& _filePath
		, uint32_t _line
		, const StringView& _function
		);

	/// Resolve call stack, as `getCallStackFast` or `getCallStackExact` captured it, to source
	/// locations. Thread safe.
	///
	/// @param[in] _stack Call stack, return addresses.
	/// @param[in] _num Number of frames in `_stack`.
	/// @param[in] _fn Callback, called for each frame, resolved or not.
	/// @param[in] _userData User data passed to `_fn`.
	///
	/// @returns Number of frames resolved to a source location.
	///
	uint32_t resolveCallstack(const uintptr_t* _stack, uint32_t _num, ResolveCallstackFn _fn, void* _userData);

	/// Write callstack, as `resolveCallstack` resolves it.
	///
	/// @param[in]  _writer Writer.
	/// @param[in]  _stack Callstack.
	/// @param[in]  _num Number of stack addresses in `_stack` array.
	/// @param[out] _err Error.
	///
	/// @returns Number of bytes writen to `_writer`.
	///
	int32_t writeCallstack(WriterI* _writer, const uintptr_t* _stack, uint32_t _num, Error* _err);

	/// Capture call stack with `bx::getCallStackExact`, and write it to debug output.
	///
	/// @param[in] _skip Skip top N stack frames.
	///
	void debugOutputCallstack(uint32_t _skip);

	/// Install BX exception handler.
	void installExceptionHandler();

} // namespace bx

#endif // BX_DEBUG_H_HEADER_GUARD
