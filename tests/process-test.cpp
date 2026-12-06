/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/file.h>
#include <bx/os.h>
#include <bx/process.h>
#include <bx/string.h>

#if BX_PLATFORM_WINDOWS
TEST_CASE("ProcessReader quoted path and arguments", "[process]")
{
	bx::FilePath dir(bx::Dir::Temp);
	dir.join("bx process test");
	bx::removeAll(dir, bx::ErrorIgnore{});
	REQUIRE(bx::makeAll(dir, bx::ErrorAssert{}) );

	bx::FilePath file(dir);
	file.join("echo.bat");

	{
		const bx::StringView script = "@echo %*\r\n";

		bx::FileWriter writer;
		REQUIRE(bx::open(&writer, file, false, bx::ErrorAssert{}) );
		REQUIRE(script.getLength() == bx::write(&writer, script.getPtr(), script.getLength(), bx::ErrorAssert{}) );
		bx::close(&writer);
	}

	bx::ProcessReader reader;
	bx::Error err;

	REQUIRE(reader.open(file, "\"a b\" c", &err) );

	char tmp[256];
	const int32_t size = bx::read(&reader, tmp, sizeof(tmp)-1, &err);
	reader.close();
	tmp[size] = '\0';

	bx::removeAll(dir, bx::ErrorIgnore{});

	REQUIRE(0 == reader.getExitCode() );
	REQUIRE(bx::hasPrefix(tmp, "\"a b\" c") );
}

TEST_CASE("ProcessReader command line too long", "[process]")
{
	char args[bx::kMaxFilePath*2 + 1];
	bx::memSet(args, 'a', sizeof(args)-1);
	args[sizeof(args)-1] = '\0';

	bx::ProcessReader reader;
	bx::Error err;

	const bool opened = reader.open("C:/Windows/System32/cmd.exe", args, &err);
	if (opened)
	{
		reader.close();
	}

	REQUIRE(!opened);
	REQUIRE(!err.isOk() );
}
#endif // BX_PLATFORM_WINDOWS

static constexpr const char* kProcessTestEcho = "--process-test-echo";

int32_t processTestChild(int32_t _argc, const char* _argv[])
{
	if (2 != _argc
	||  0 != bx::strCmp(_argv[1], kProcessTestEcho) )
	{
		return -1;
	}

	char buffer[256];
	bx::Error err;

	while (err.isOk() )
	{
		const int32_t size = bx::read(bx::getStdIn(), buffer, sizeof(buffer), &err);
		bx::write(bx::getStdOut(), buffer, size, bx::ErrorIgnore{});
	}

	return bx::kExitSuccess;
}

#if BX_PROCESS_POSIX || BX_PROCESS_WINDOWS

namespace
{
	bx::StringView processReadAll(bx::Process& _process, char* _buffer, int32_t _size)
	{
		int32_t total = 0;

		for (int32_t got = _process.readPartial(_buffer, _size); 0 < got; got = _process.readPartial(_buffer + total, _size - total) )
		{
			total += got;
		}

		return bx::strRTrim(bx::StringView(_buffer, total), "\r\n");
	}

} // namespace

#if BX_PLATFORM_WINDOWS
#	define BX_PROCESS_TEST_SHELL     "cmd", "/c"
#	define BX_PROCESS_TEST_OUTPUT    "echo one two& exit /b 3"
#	define BX_PROCESS_TEST_SLEEP     "ping -n 2 127.0.0.1 >nul"
#	define BX_PROCESS_TEST_DETACHED  "ping -n 2 127.0.0.1 >nul & exit /b 5"
#	define BX_PROCESS_TEST_STDIN     "set /p line=& if not defined line echo ok"
#	define BX_PROCESS_TEST_EXIT_CODE 5
#else
#	define BX_PROCESS_TEST_SHELL     "sh", "-c"
#	define BX_PROCESS_TEST_OUTPUT    "printf 'one two'; exit 3"
#	define BX_PROCESS_TEST_SLEEP     "sleep 0.2"
#	define BX_PROCESS_TEST_DETACHED  "kill -9 $$"
#	define BX_PROCESS_TEST_STDIN     "[ \"$(ps -o sid= -p $$ | tr -d ' ')\" = \"$$\" ] && [ ! -t 0 ] && read -r line; [ -z \"$line\" ] && printf ok"
#	define BX_PROCESS_TEST_EXIT_CODE (128 + 9)
#endif // BX_PLATFORM_WINDOWS

TEST_CASE("Process output and exit code", "[process]")
{
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PROCESS_TEST_OUTPUT, NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe) );
	REQUIRE(0 != process.getId() );

	char output[64];
	REQUIRE(0 == bx::strCmp(processReadAll(process, output, sizeof(output) ), "one two") );
	REQUIRE(3 == process.wait() );

	int32_t exitCode = -1;
	REQUIRE(process.poll(exitCode) );
	REQUIRE(3 == exitCode);
}

TEST_CASE("Process as CloserI, ReaderI and WriterI", "[process]")
{
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PROCESS_TEST_OUTPUT, NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe) );

	char output[64];
	bx::Error err;
	const int32_t got = bx::read(&process, output, sizeof(output), &err);
	REQUIRE(err == bx::kErrorReaderWriterEof);
	REQUIRE(0 == bx::strCmp(bx::strRTrim(bx::StringView(output, got), "\r\n"), "one two") );

	err.reset();
	REQUIRE(0 == process.readPartial(output, sizeof(output), &err) );
	REQUIRE(err == bx::kErrorReaderWriterEof);

	err.reset();
	REQUIRE(0 == bx::write(&process, output, 1, &err) );
	REQUIRE(err == bx::kErrorReaderWriterWrite);

	bx::close(&process);
	err.reset();
	REQUIRE(0 == process.readPartial(output, sizeof(output), &err) );
	REQUIRE(err == bx::kErrorReaderWriterEof);
	REQUIRE(3 == process.wait() );
}

TEST_CASE("Process poll", "[process]")
{
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PROCESS_TEST_SLEEP, NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutNull | bx::ProcessFlags::StderrNull) );

	int32_t exitCode = -1;
	REQUIRE(!process.poll(exitCode) );

	bool ended = false;

	for (uint32_t ii = 0; ii < 500 && !ended; ++ii)
	{
		bx::sleep(10);
		ended = process.poll(exitCode);
	}

	REQUIRE(ended);
	REQUIRE(0 == exitCode);
}

TEST_CASE("Process by id", "[process]")
{
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PROCESS_TEST_DETACHED, NULL };

	uint32_t id = 0;

	{
		bx::Process process;
		REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutNull) );
		id = process.getId();
	}

	int32_t exitCode = -1;
	bool ended = false;

	for (uint32_t ii = 0; ii < 500 && !ended; ++ii)
	{
		bx::sleep(10);
		ended = bx::pollProcess(id, exitCode);
	}

	REQUIRE(ended);
	REQUIRE(BX_PROCESS_TEST_EXIT_CODE == exitCode);
}

TEST_CASE("Process new session, null stdio", "[process]")
{
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PROCESS_TEST_STDIN, NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::NewSession | bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe) );

	char output[16];
	REQUIRE(0 == bx::strCmp(processReadAll(process, output, sizeof(output) ), "ok") );
	REQUIRE(0 == process.wait() );
}

TEST_CASE("Process stdin pipe", "[process]")
{
	{
		const bx::FilePath exe(bx::Dir::Executable);
		const char* argv[] = { exe.getCPtr(), kProcessTestEcho, NULL };

		bx::Process process;
		REQUIRE(process.open(argv, bx::ProcessFlags::StdinPipe | bx::ProcessFlags::StdoutPipe) );

		const char* lines = "b\na\n";
		bx::Error err;
		REQUIRE(4 == process.write(lines, 4, &err) );
		REQUIRE(err.isOk() );
		process.closeInput();

		char output[64];
		const bx::StringView echoed = processReadAll(process, output, sizeof(output) );
		char text[64];
		int32_t len = 0;

		for (int32_t ii = 0, num = echoed.getLength(); ii < num; ++ii)
		{
			if ('\r' != echoed.getPtr()[ii])
			{
				text[len++] = echoed.getPtr()[ii];
			}
		}

		REQUIRE(0 == bx::strCmp(bx::StringView(text, len), "b\na") );
		REQUIRE(0 == process.wait() );
	}

	{
		const char* argv[] = { BX_PROCESS_TEST_SHELL, "exit 0", NULL };

		bx::Process process;
		REQUIRE(process.open(argv, bx::ProcessFlags::StdinPipe | bx::ProcessFlags::StdoutNull) );
		REQUIRE(0 == process.wait() );

		static uint8_t data[256 << 10];
		bx::Error err;
		REQUIRE(int32_t(sizeof(data) ) > process.write(data, int32_t(sizeof(data) ), &err) );
		REQUIRE(err == bx::kErrorReaderWriterWrite);
	}
}

TEST_CASE("Process working directory", "[process]")
{
	const bx::FilePath temp(bx::Dir::Temp);
	const char* argv[] = { BX_PROCESS_TEST_SHELL, BX_PLATFORM_WINDOWS ? "cd" : "pwd -P", NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe, temp.getCPtr() ) );

	char output[bx::kMaxFilePath];
	const bx::StringView said = processReadAll(process, output, sizeof(output) );
	REQUIRE(0 == process.wait() );

	// macOS has /private in front of /var.
	const bx::FilePath where(said);
	const bx::StringView whereDir = bx::strRTrim(where.getCPtr(), "/");
	const bx::StringView tempDir  = bx::strRTrim(temp.getCPtr(), "/");
	REQUIRE(whereDir.getLength() >= tempDir.getLength() );
	REQUIRE(0 == bx::strCmpI(bx::StringView(whereDir.getTerm() - tempDir.getLength(), whereDir.getTerm() ), tempDir) );

	bx::Process here;
	REQUIRE(here.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe, bx::StringView() ) );
	REQUIRE(!processReadAll(here, output, sizeof(output) ).isEmpty() );
	REQUIRE(0 == here.wait() );
}

TEST_CASE("Process not found", "[process]")
{
	const char* argv[] = { "bx-process-no-such-program", NULL };

	bx::Error err;
	bx::Process process;
	REQUIRE(!process.open(argv, bx::ProcessFlags::None, &err) );
	REQUIRE(err == bx::kErrorFileNotFound);
	REQUIRE(0 == process.getId() );

	const char* empty[] = { NULL };
	err.reset();
	REQUIRE(!process.open(empty, bx::ProcessFlags::None, &err) );
	REQUIRE(err == bx::kErrorProcessSpawn);
}

TEST_CASE("Process program find", "[process]")
{
	bx::FilePath filePath;
	REQUIRE(bx::processProgramFind(filePath, BX_PLATFORM_WINDOWS ? "cmd" : "sh") );
	REQUIRE(filePath.isAbsolute() );
	REQUIRE(0 == bx::strCmpI(filePath.getFileName(), BX_PLATFORM_WINDOWS ? "cmd.exe" : "sh") );

	REQUIRE(!bx::processProgramFind(filePath, "bx-process-no-such-program") );
	REQUIRE(!bx::processProgramFind(filePath, "") );
}

#if BX_PLATFORM_WINDOWS
TEST_CASE("Process batch file arguments", "[process]")
{
	bx::FilePath script(bx::Dir::Temp);
	char name[64];
	bx::snprintf(name, sizeof(name), "bx process %u.cmd", bx::getTid() );
	script.join(name);

	{
		bx::FileWriter writer;
		REQUIRE(bx::open(&writer, script) );
		const bx::StringView text("@echo %*\r\n");
		bx::write(&writer, text.getPtr(), text.getLength(), bx::ErrorAssert{});
		bx::close(&writer);
	}

	const char* argv[] = { script.getCPtr(), "a & b", "100%PATH%", "plain", "q\"x", "", NULL };

	bx::Process process;
	REQUIRE(process.open(argv, bx::ProcessFlags::StdinNull | bx::ProcessFlags::StdoutPipe | bx::ProcessFlags::StderrNull) );

	char output[256];
	const bx::StringView got = processReadAll(process, output, sizeof(output) );
	REQUIRE(0 == bx::strCmp(got, "\"a & b\" \"100%PATH%\" plain \"q\"\"x\" \"\"") );
	REQUIRE(0 == process.wait() );

	const char* lineBreak[] = { script.getCPtr(), "a\nb", NULL };
	bx::Error err;
	REQUIRE(!process.open(lineBreak, bx::ProcessFlags::None, &err) );
	REQUIRE(err == bx::kErrorProcessSpawn);

	REQUIRE(bx::remove(script) );
}
#endif // BX_PLATFORM_WINDOWS

#endif // BX_PROCESS_POSIX || BX_PROCESS_WINDOWS
