/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#define CATCH_CONFIG_RUNNER
#include "test.h"
#include <bx/string.h>
#include <bx/file.h>
#include <bx/simd_t.h>
#include <bx/stringpool.h>

BX_PRAGMA_DIAGNOSTIC_PUSH();
BX_PRAGMA_DIAGNOSTIC_IGNORED_MSVC(4702); // warning C4702: unreachable code

bool testAssertHandler(const bx::Location& _location, uint32_t _skip, const char* _format, va_list _argList)
{
	bx::printf("%s(%d): ", _location.filePath, _location.line);
	bx::vprintf(_format, _argList);
	bx::printf("\n");

	uintptr_t stack[bx::kMaxCallStackFrames];
	const uint32_t num = bx::getCallStackExact(2 /* skip self */ + _skip, BX_COUNTOF(stack), stack);
	bx::writeCallstack(bx::getStdOut(), stack, num, bx::ErrorIgnore{});

	// Throwing exceptions is required for testing asserts being trigged.
	// Use REQUIRE_ASSERTS to test asserts.
	throw std::exception();

	return true;
}

BX_PRAGMA_DIAGNOSTIC_POP();

static void printBuildInfo()
{
	bx::printf(
		"Compiler: " BX_COMPILER_NAME
		", CPU: " BX_CPU_NAME
		", Arch: " BX_ARCH_NAME
		", OS: " BX_PLATFORM_NAME
		", CRT: " BX_CRT_NAME
		", Features: " BX_CPP_NAME
#if BX_SIMD_SUPPORTED
		", SIMD"
#	if BX_SIMD_AVX
		", AVX"
#	endif // BX_SIMD_AVX
#	if BX_SIMD_LANGEXT
		", LangExt"
#	endif // BX_SIMD_LANGEXT
#	if BX_SIMD_NEON
		", Neon"
#	endif // BX_SIMD_NEON
#	if BX_SIMD_SSE
		", SSE"
#	endif // BX_SIMD_SSE
#	if BX_SIMD_WASM
		", Wasm"
#	endif // BX_SIMD_WASM
#endif // BX_SIMD_SUPPORTED

		", Date: " __DATE__
		", Time: " __TIME__
		"\n"
		);
}

class FailedTestsListener : public Catch::EventListenerBase
{
public:
	using Catch::EventListenerBase::EventListenerBase;

	void testCaseStarting(const Catch::TestCaseInfo& _testInfo) override
	{
		m_lines.clear();
		m_name = bx::String(bx::StringView(_testInfo.name.c_str(), int32_t(_testInfo.name.size() ) ) );
	}

	void assertionEnded(const Catch::AssertionStats& _assertionStats) override
	{
		const Catch::AssertionResult& result = _assertionStats.assertionResult;

		if (!result.isOk() )
		{
			const Catch::SourceLineInfo location = result.getSourceInfo();
			const std::string expression = result.hasExpression() ? result.getExpressionInMacro() : std::string();

			char text[1024];
			bx::snprintf(text, sizeof(text), "\t%s(%d): %s", location.file, int32_t(location.line), expression.c_str() );
			m_lines.add(bx::String(bx::StringView(text) ) );

			if (result.hasExpression() )
			{
				addLines("\t\twith expansion: ", result.getExpandedExpression().c_str() );
			}

			if (result.hasMessage() )
			{
				addLines("\t\t", std::string(result.getMessage() ).c_str() );
			}

			for (const Catch::MessageInfo& info : _assertionStats.infoMessages)
			{
				addLines("\t\t", info.message.c_str() );
			}
		}
	}

	void testCaseEnded(const Catch::TestCaseStats& _testCaseStats) override
	{
		if (0 != _testCaseStats.totals.testCases.failed)
		{
			m_failed.add(m_name);

			for (const bx::String& line : m_lines)
			{
				m_failed.add(line);
			}
		}
	}

	void testRunEnded(const Catch::TestRunStats& /*_testRunStats*/) override
	{
		if (m_failed.isEmpty() )
		{
			return;
		}

		bx::printf("\nFailed tests:\n");

		for (const bx::String& line : m_failed)
		{
			const bx::StringView view = line;
			bx::printf("\t%S\n", &view);
		}

		bx::printf("\n");
		printBuildInfo();
		bx::printf("\n");
	}

private:
	void addLines(const char* _prefix, const char* _str)
	{
		for (bx::StringView line(_str); !line.isEmpty(); line = bx::strFindNl(line) )
		{
			const bx::StringView text(line.getPtr(), bx::strFindEol(line).getPtr() );

			char buffer[1024];
			bx::snprintf(buffer, sizeof(buffer), "%s%S", _prefix, &text);
			m_lines.add(bx::String(bx::StringView(buffer) ) );

			_prefix = "\t\t";
		}
	}

	bx::String m_name;
	bx::ArrayT<bx::String> m_lines;
	bx::ArrayT<bx::String> m_failed;
};

CATCH_REGISTER_LISTENER(FailedTestsListener)

int32_t processTestChild(int32_t _argc, const char* _argv[]);

int runAllTests(int32_t _argc, const char* _argv[])
{
	const int32_t childExitCode = processTestChild(_argc, _argv);

	if (0 <= childExitCode)
	{
		return childExitCode;
	}

	bx::setAssertHandler(testAssertHandler);

	bx::printf("\n");
	printBuildInfo();
	bx::printf("\n");

	bx::printf("Args:\n");

	for (int32_t ii = 0; ii < _argc; ++ii)
	{
		bx::printf("\t%2d: \"%s\"\n", ii, _argv[ii]);
	}

	bx::printf("\n");

	using namespace Catch;

	Session session;

	ConfigData config;
	config.defaultColourMode = BX_PLATFORM_EMSCRIPTEN
		? ColourMode::None
		: ColourMode::PlatformDefault
		;
	config.showDurations = ShowDurations::Always;

	session.useConfigData(config);

	const int32_t result = session.run(_argc, _argv);

	return result;
}
