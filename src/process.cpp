/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include <bx/process.h>
#include <bx/file.h>
#include <bx/os.h>
#include <bx/string.h>

#if BX_PROCESS_POSIX
#	include <errno.h>
#	include <fcntl.h>
#	include <pthread.h>
#	include <signal.h>
#	include <spawn.h>
#	include <sys/wait.h>
#	include <unistd.h>

extern char** environ;

#	define BX_PROCESS_FORK_ANDROID (BX_PLATFORM_ANDROID && BX_PLATFORM_ANDROID < 34)
#elif BX_PROCESS_WINDOWS
#	include <bx/array.h>
#	include <bx/mutex.h>
#	include <bx/stringpool.h>
#	include <fcntl.h>
#	include <io.h>
#	include <windows.h>
#endif // BX_PROCESS_*

namespace bx
{
	Process::Process()
		: m_handle(NULL)
		, m_id(0)
		, m_pipe(-1)
		, m_input(-1)
		, m_exitCode(-1)
		, m_ended(false)
	{
		BX_UNUSED(m_handle, m_pipe, m_input, m_ended);
	}

#if BX_PROCESS_POSIX || BX_PROCESS_WINDOWS
	namespace
	{
		constexpr char kProcessPathSeparator = BX_PLATFORM_WINDOWS ? ';' : ':';

		bool processIsProgram(const FilePath& _filePath)
		{
			FileInfo fi;
			return stat(fi, _filePath)
				&& FileType::File == fi.type
#if BX_PROCESS_POSIX
				&& 0 == ::access(_filePath.getCPtr(), X_OK)
#endif // BX_PROCESS_POSIX
				;
		}

		bool processProgramTry(FilePath& _outFilePath, const StringView& _dir, const StringView& _name)
		{
			if (_dir.isEmpty() )
			{
				_outFilePath.set(_name);
			}
			else
			{
				_outFilePath.set(_dir);
				_outFilePath.join(_name);
			}

			const bool hasExt = !_outFilePath.getExt().isEmpty();

			if ( (!BX_PLATFORM_WINDOWS || hasExt)
			&&  processIsProgram(_outFilePath) )
			{
				return true;
			}

			if (!BX_PLATFORM_WINDOWS)
			{
				return false;
			}

			char exts[1<<10];
			uint32_t size = sizeof(exts);
			const StringView pathExt = getEnv(exts, &size, "PATHEXT")
				? StringView(exts, int32_t(size) )
				: StringView(".COM;.EXE;.BAT;.CMD")
				;

			char name[kMaxFilePath];
			const int32_t len = strCopy(name, BX_COUNTOF(name), _outFilePath);

			for (const char* ptr = pathExt.getPtr(); ptr < pathExt.getTerm();)
			{
				const StringView ext = strFind(StringView(ptr, pathExt.getTerm() ), kProcessPathSeparator);
				const char* end = ext.isEmpty() ? pathExt.getTerm() : ext.getPtr();

				if (end > ptr)
				{
					strCopy(&name[len], BX_COUNTOF(name) - len, StringView(ptr, end) );
					_outFilePath.set(name);

					if (processIsProgram(_outFilePath) )
					{
						return true;
					}
				}

				ptr = end + 1;
			}

			return false;
		}

	} // namespace

	bool processProgramFind(FilePath& _outFilePath, const StringView& _name)
	{
		if (_name.isEmpty() )
		{
			return false;
		}

		if (!strFind(_name, '/').isEmpty()
		|| (BX_PLATFORM_WINDOWS && !strFind(_name, '\\').isEmpty() )
		|| (BX_PLATFORM_WINDOWS && !strFind(_name, ':').isEmpty() ) )
		{
			return processProgramTry(_outFilePath, StringView(), _name);
		}

		char path[32<<10];
		uint32_t size = sizeof(path);
		const StringView paths = getEnv(path, &size, "PATH")
			? StringView(path, int32_t(size) )
			: StringView(BX_PLATFORM_WINDOWS ? "" : "/usr/local/bin:/usr/bin:/bin")
			;

		for (const char* ptr = paths.getPtr(); ptr < paths.getTerm();)
		{
			const StringView separator = strFind(StringView(ptr, paths.getTerm() ), kProcessPathSeparator);
			const char* end = separator.isEmpty() ? paths.getTerm() : separator.getPtr();

			if (end > ptr
			&&  processProgramTry(_outFilePath, StringView(ptr, end), _name) )
			{
				return true;
			}

			ptr = end + 1;
		}

		return false;
	}
#endif // BX_PROCESS_POSIX || BX_PROCESS_WINDOWS

#if BX_PROCESS_POSIX
	namespace
	{
		int32_t toExitCode(int32_t _status)
		{
			return WIFEXITED(_status)   ? WEXITSTATUS(_status)
				:  WIFSIGNALED(_status) ? 128 + WTERMSIG(_status)
				:  0
				;
		}

		int32_t waitFor(uint32_t _id, bool _block)
		{
			int status = 0;

			for (;;)
			{
				const pid_t result = ::waitpid(pid_t(_id), &status, _block ? 0 : WNOHANG);

				if (0 < result)
				{
					return WIFEXITED(status) || WIFSIGNALED(status) ? toExitCode(status) : -1;
				}

				if (0 == result)
				{
					return -1;
				}

				if (EINTR != errno)
				{
					return -2;
				}
			}
		}

#	if BX_PROCESS_FORK_ANDROID
		[[noreturn]] void processChildFail(int _errorFd)
		{
			const int error = errno;
			const ssize_t written = ::write(_errorFd, &error, sizeof(error) );
			BX_UNUSED(written);
			::_exit(127);
		}

		void processChildDup(int _errorFd, int _fd, int _target)
		{
			if (0 > ::dup2(_fd, _target) )
			{
				processChildFail(_errorFd);
			}
		}

		void processChildNull(int _errorFd, int _target, int _mode)
		{
			const int fd = ::open("/dev/null", _mode);

			if (0 > fd)
			{
				processChildFail(_errorFd);
			}

			if (fd != _target)
			{
				processChildDup(_errorFd, fd, _target);
				::close(fd);
			}
		}

		int processFork(pid_t& _outPid, const char* const* _argv, uint32_t _flags, const StringView& _dir, int _stdin, int _stdout)
		{
			char dir[kMaxFilePath];
			strCopy(dir, sizeof(dir), _dir);

			int errorFds[2];

			if (0 != ::pipe(errorFds) )
			{
				return errno;
			}

			::fcntl(errorFds[0], F_SETFD, FD_CLOEXEC);
			::fcntl(errorFds[1], F_SETFD, FD_CLOEXEC);

			const pid_t pid = ::fork();

			if (0 == pid)
			{
				if ('\0' != dir[0]
				&&  0 != ::chdir(dir) )
				{
					processChildFail(errorFds[1]);
				}

				if (0 != (_flags & ProcessFlags::StdinPipe) )
				{
					processChildDup(errorFds[1], _stdin, STDIN_FILENO);
				}
				else if (0 != (_flags & ProcessFlags::StdinNull) )
				{
					processChildNull(errorFds[1], STDIN_FILENO, O_RDONLY);
				}

				if (0 != (_flags & ProcessFlags::StdoutPipe) )
				{
					processChildDup(errorFds[1], _stdout, STDOUT_FILENO);
				}
				else if (0 != (_flags & ProcessFlags::StdoutNull) )
				{
					processChildNull(errorFds[1], STDOUT_FILENO, O_WRONLY);
				}

				if (0 != (_flags & ProcessFlags::StderrStdout) )
				{
					processChildDup(errorFds[1], STDOUT_FILENO, STDERR_FILENO);
				}
				else if (0 != (_flags & ProcessFlags::StderrNull) )
				{
					processChildNull(errorFds[1], STDERR_FILENO, O_WRONLY);
				}

				if (0 != (_flags & ProcessFlags::NewSession) )
				{
					::setsid();
				}

				::execvp(_argv[0], const_cast<char* const*>(_argv) );
				processChildFail(errorFds[1]);
			}

			int result = 0 > pid ? errno : 0;
			::close(errorFds[1]);

			if (0 < pid)
			{
				int error = 0;
				ssize_t got = 0;

				do
				{
					got = ::read(errorFds[0], &error, sizeof(error) );
				}
				while (0 > got && EINTR == errno);

				if (ssize_t(sizeof(error) ) == got)
				{
					waitFor(uint32_t(pid), true);
					result = error;
				}
			}

			::close(errorFds[0]);

			_outPid = pid;
			return result;
		}
#	endif // BX_PROCESS_FORK_ANDROID

	} // namespace

	Process::~Process()
	{
		close();
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, Error* _err)
	{
		return open(_argv, _flags, StringView(), _err);
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, const StringView& _dir, Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		close();

		m_id       = 0;
		m_exitCode = -1;
		m_ended    = false;

		if (NULL == _argv
		||  NULL == _argv[0])
		{
			BX_ERROR_SET(_err, kErrorProcessSpawn, "Empty argument vector.");
			return false;
		}

#	if BX_PLATFORM_ANDROID
		// Bionic's posix_spawn doesn't report exec failure, child exits with 127.
		{
			const StringView name(_argv[0]);
			const bool fromDir = true
				&& !_dir.isEmpty()
				&& !strFind(name, '/').isEmpty()
				&& '/' != name.getPtr()[0]
				;

			FilePath program;
			const bool found = fromDir
				? processProgramTry(program, _dir, name)
				: processProgramFind(program, name)
				;

			if (!found)
			{
				BX_ERROR_SET(_err, kErrorFileNotFound, "No such file or directory");
				return false;
			}
		}
#	endif // BX_PLATFORM_ANDROID

		int fds[2] = { -1, -1 };
		int inFds[2] = { -1, -1 };

		if (0 != (_flags & ProcessFlags::StdoutPipe) )
		{
			if (0 != ::pipe(fds) )
			{
				BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to create pipe.");
				return false;
			}

			::fcntl(fds[0], F_SETFD, FD_CLOEXEC);
			::fcntl(fds[1], F_SETFD, FD_CLOEXEC);
		}

		if (0 != (_flags & ProcessFlags::StdinPipe) )
		{
			if (0 != ::pipe(inFds) )
			{
				if (0 <= fds[0])
				{
					::close(fds[0]);
					::close(fds[1]);
				}

				BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to create pipe.");
				return false;
			}

			::fcntl(inFds[0], F_SETFD, FD_CLOEXEC);
			::fcntl(inFds[1], F_SETFD, FD_CLOEXEC);
#	if defined(F_SETNOSIGPIPE)
			::fcntl(inFds[1], F_SETNOSIGPIPE, 1);
#	endif // defined(F_SETNOSIGPIPE)
		}

		pid_t pid = 0;

#	if BX_PROCESS_FORK_ANDROID
		const int result = processFork(pid, _argv, _flags, _dir, inFds[0], fds[1]);
#	else
		posix_spawn_file_actions_t actions;
		posix_spawn_file_actions_init(&actions);

		if (!_dir.isEmpty() )
		{
#	if BX_PLATFORM_ANDROID || BX_PLATFORM_OSX || (defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 29) ) )
			char dir[kMaxFilePath];
			strCopy(dir, sizeof(dir), _dir);
			BX_PRAGMA_DIAGNOSTIC_PUSH();
			BX_PRAGMA_DIAGNOSTIC_IGNORED_CLANG_GCC("-Wdeprecated-declarations"); // macOS 26's posix_spawn_file_actions_addchdir isn't in older ones
			posix_spawn_file_actions_addchdir_np(&actions, dir);
			BX_PRAGMA_DIAGNOSTIC_POP();
#	else
			posix_spawn_file_actions_destroy(&actions);

			if (0 <= fds[0])
			{
				::close(fds[0]);
				::close(fds[1]);
			}

			if (0 <= inFds[0])
			{
				::close(inFds[0]);
				::close(inFds[1]);
			}

			BX_ERROR_SET(_err, kErrorProcessSpawn, "Working directory isn't supported on this platform.");
			return false;
#	endif // posix_spawn_file_actions_addchdir_np
		}

		if (0 != (_flags & ProcessFlags::StdinPipe) )
		{
			posix_spawn_file_actions_adddup2(&actions, inFds[0], STDIN_FILENO);
		}
		else if (0 != (_flags & ProcessFlags::StdinNull) )
		{
			posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
		}

		if (0 != (_flags & ProcessFlags::StdoutPipe) )
		{
			posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
		}
		else if (0 != (_flags & ProcessFlags::StdoutNull) )
		{
			posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
		}

		if (0 != (_flags & ProcessFlags::StderrStdout) )
		{
			posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
		}
		else if (0 != (_flags & ProcessFlags::StderrNull) )
		{
			posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
		}

		posix_spawnattr_t attr;
		posix_spawnattr_init(&attr);

#	if defined(POSIX_SPAWN_SETSID)
		if (0 != (_flags & ProcessFlags::NewSession) )
		{
			posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSID);
		}
#	endif // defined(POSIX_SPAWN_SETSID)

		const int result = ::posix_spawnp(&pid, _argv[0], &actions, &attr, const_cast<char* const*>(_argv), environ);

		posix_spawnattr_destroy(&attr);
		posix_spawn_file_actions_destroy(&actions);
#	endif // BX_PROCESS_FORK_ANDROID

		if (0 <= fds[1])
		{
			::close(fds[1]);
		}

		if (0 <= inFds[0])
		{
			::close(inFds[0]);
		}

		if (0 != result)
		{
			if (0 <= fds[0])
			{
				::close(fds[0]);
			}

			if (0 <= inFds[1])
			{
				::close(inFds[1]);
			}

			switch (result)
			{
			case ENOENT: BX_ERROR_SET(_err, kErrorFileNotFound, "No such file or directory"); break;
			case EACCES: BX_ERROR_SET(_err, kErrorAccess,       "Permission denied");         break;
			default:     BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to start process.");  break;
			}

			return false;
		}

		m_id    = uint32_t(pid);
		m_pipe  = fds[0];
		m_input = inFds[1];
		return true;
	}

	void Process::close()
	{
		closeInput();

		if (0 <= m_pipe)
		{
			::close(m_pipe);
			m_pipe = -1;
		}
	}

	void Process::closeInput()
	{
		if (0 <= m_input)
		{
			::close(m_input);
			m_input = -1;
		}
	}

	int32_t Process::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (0 > m_input)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterWrite, "Process: Standard input isn't piped.");
			return 0;
		}

#	if !defined(F_SETNOSIGPIPE)
		sigset_t pipeSet;
		sigset_t oldSet;
		sigset_t pending;
		sigemptyset(&pipeSet);
		sigaddset(&pipeSet, SIGPIPE);
		sigpending(&pending);
		const bool wasPending = 1 == sigismember(&pending, SIGPIPE);
		pthread_sigmask(SIG_BLOCK, &pipeSet, &oldSet);
#	endif // !defined(F_SETNOSIGPIPE)

		const uint8_t* data = (const uint8_t*)_data;
		int32_t total = 0;
		bool broken = false;

		while (total < _size)
		{
			const ssize_t put = ::write(m_input, data + total, size_t(_size - total) );

			if (0 < put)
			{
				total += int32_t(put);
				continue;
			}

			if (0 > put
			&&  EINTR == errno)
			{
				continue;
			}

			broken = 0 > put && EPIPE == errno;
			break;
		}

#	if !defined(F_SETNOSIGPIPE)
		if (broken
		&&  !wasPending)
		{
			sigpending(&pending);

			if (1 == sigismember(&pending, SIGPIPE) )
			{
				int received = 0;
				sigwait(&pipeSet, &received);
			}
		}

		pthread_sigmask(SIG_SETMASK, &oldSet, NULL);
#	else
		BX_UNUSED(broken);
#	endif // !defined(F_SETNOSIGPIPE)

		if (total != _size)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterWrite, "Process: Standard input is closed.");
		}

		return total;
	}

	int32_t Process::readPartial(void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (0 > m_pipe)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterEof, "Process: Standard output isn't piped.");
			return 0;
		}

		for (;;)
		{
			const ssize_t got = ::read(m_pipe, _data, size_t(_size) );

			if (0 < got)
			{
				return int32_t(got);
			}

			if (0 == got)
			{
				BX_ERROR_SET(_err, kErrorReaderWriterEof, "Process: EOF.");
				return 0;
			}

			if (EINTR != errno)
			{
				BX_ERROR_SET(_err, kErrorReaderWriterRead, "Process: Read error.");
				return 0;
			}
		}
	}

	bool Process::poll(int32_t& _outExitCode)
	{
		if (!m_ended
		&&  0 != m_id)
		{
			const int32_t result = waitFor(m_id, false);

			if (-1 != result)
			{
				m_ended    = true;
				m_exitCode = -2 == result ? 0 : result;
			}
		}

		_outExitCode = m_exitCode;
		return m_ended;
	}

	int32_t Process::wait()
	{
		if (!m_ended
		&&  0 != m_id)
		{
			const int32_t result = waitFor(m_id, true);
			m_ended    = true;
			m_exitCode = 0 > result ? 0 : result;
		}

		return m_exitCode;
	}

	bool pollProcess(uint32_t _id, int32_t& _outExitCode)
	{
		const int32_t result = waitFor(_id, false);

		if (-1 == result)
		{
			return false;
		}

		_outExitCode = -2 == result ? 0 : result;
		return true;
	}

#elif BX_PROCESS_WINDOWS
	namespace
	{
		constexpr int32_t kProcessCommandLineMax = 32767;

		constexpr uint32_t kProcessDetachedMax = 64;

		struct ProcessDetached
		{
			uint32_t id;
			HANDLE   handle;
		};

		Mutex           s_detachedMutex;
		ProcessDetached s_detached[kProcessDetachedMax];
		uint32_t        s_detachedCount;

		void processDetach(uint32_t _id, HANDLE _handle)
		{
			MutexScope scope(s_detachedMutex);

			if (kProcessDetachedMax == s_detachedCount)
			{
				CloseHandle(_handle);
				return;
			}

			s_detached[s_detachedCount++] = { _id, _handle };
		}

		bool processHandlePoll(HANDLE _handle, DWORD _timeout, int32_t& _outExitCode)
		{
			if (WAIT_OBJECT_0 != WaitForSingleObject(_handle, _timeout) )
			{
				return false;
			}

			DWORD exitCode = 0;
			_outExitCode = GetExitCodeProcess(_handle, &exitCode) ? int32_t(exitCode) : 0;
			CloseHandle(_handle);
			return true;
		}

		void processArgAppend(StringBuilder& _cmd, const StringView& _arg)
		{
			bool quote = _arg.isEmpty();

			for (const char* ptr = _arg.getPtr(); ptr < _arg.getTerm() && !quote; ++ptr)
			{
				quote = ' ' == *ptr || '\t' == *ptr || '\n' == *ptr || '\v' == *ptr || '"' == *ptr;
			}

			if (!quote)
			{
				_cmd.add(_arg);
				return;
			}

			_cmd.add('"');

			uint32_t backslashes = 0;

			for (const char* ptr = _arg.getPtr(); ptr < _arg.getTerm(); ++ptr)
			{
				if ('\\' == *ptr)
				{
					++backslashes;
					continue;
				}

				const uint32_t num = '"' == *ptr ? backslashes*2 + 1 : backslashes;

				for (uint32_t ii = 0; ii < num; ++ii)
				{
					_cmd.add('\\');
				}

				_cmd.add(*ptr);
				backslashes = 0;
			}

			for (uint32_t ii = 0; ii < backslashes*2; ++ii)
			{
				_cmd.add('\\');
			}

			_cmd.add('"');
		}

		bool processBatchArgAppend(StringBuilder& _cmd, const StringView& _arg)
		{
			bool quote = _arg.isEmpty() || '\\' == _arg.getTerm()[-1];

			for (const char* ptr = _arg.getPtr(); ptr < _arg.getTerm(); ++ptr)
			{
				const char ch = *ptr;

				if ('\r' == ch
				||  '\n' == ch)
				{
					return false;
				}

				quote |= 0 == (0x80 & ch)
					&& !isAlphaNum(ch)
					&& strFind("#$*+-./:?@\\_", ch).isEmpty()
					;
			}

			if (quote)
			{
				_cmd.add('"');
			}

			uint32_t backslashes = 0;

			for (const char* ptr = _arg.getPtr(); ptr < _arg.getTerm(); ++ptr)
			{
				const char ch = *ptr;

				if ('\\' == ch)
				{
					++backslashes;
				}
				else
				{
					for (uint32_t ii = 0, num = '"' == ch ? backslashes : 0; ii < num; ++ii)
					{
						_cmd.add('\\');
					}

					backslashes = 0;
				}

				if ('%' == ch)
				{
					_cmd.add("%%cd:~,");
				}
				else if ('"' == ch)
				{
					_cmd.add('"');
				}

				_cmd.add(ch);
			}

			if (quote)
			{
				for (uint32_t ii = 0; ii < backslashes; ++ii)
				{
					_cmd.add('\\');
				}

				_cmd.add('"');
			}

			return true;
		}

		void processPathAppend(StringBuilder& _cmd, const StringView& _path)
		{
			_cmd.add('"');

			for (const char* ptr = _path.getPtr(); ptr < _path.getTerm(); ++ptr)
			{
				_cmd.add('/' == *ptr ? '\\' : *ptr);
			}

			_cmd.add('"');
		}

		bool processToWide(ArrayT<uint16_t>& _out, const StringView& _str)
		{
			_out.setCount(uint32_t(_str.getLength() ) + 1, InitNone);

			const int32_t len = toUtf16(_out.getPtr(), int32_t(_out.getCount() ), _str);

			if (0 == len)
			{
				return false;
			}

			_out.setCount(uint32_t(len) );
			return true;
		}

		HANDLE processStdHandleDuplicate(DWORD _std)
		{
			const HANDLE handle = GetStdHandle(_std);
			HANDLE result = NULL;

			if (NULL != handle
			&&  INVALID_HANDLE_VALUE != handle)
			{
				DuplicateHandle(GetCurrentProcess(), handle, GetCurrentProcess(), &result, 0, TRUE, DUPLICATE_SAME_ACCESS);
			}

			return result;
		}

		HANDLE processNullOpen(DWORD _access)
		{
			SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
			const HANDLE handle = CreateFileW(L"NUL", _access, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
			return INVALID_HANDLE_VALUE == handle ? NULL : handle;
		}

		void processHandleClose(HANDLE _handle)
		{
			if (NULL != _handle)
			{
				CloseHandle(_handle);
			}
		}

	} // namespace

	Process::~Process()
	{
		close();

		if (NULL != m_handle)
		{
			processDetach(m_id, m_handle);
		}
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, Error* _err)
	{
		return open(_argv, _flags, StringView(), _err);
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, const StringView& _dir, Error* _err)
	{
		BX_ERROR_SCOPE(_err);

		close();

		if (NULL != m_handle)
		{
			processDetach(m_id, m_handle);
			m_handle = NULL;
		}

		m_id       = 0;
		m_exitCode = -1;
		m_ended    = false;

		if (NULL == _argv
		||  NULL == _argv[0])
		{
			BX_ERROR_SET(_err, kErrorProcessSpawn, "Empty argument vector.");
			return false;
		}

		FilePath program;

		if (!processProgramFind(program, _argv[0]) )
		{
			BX_ERROR_SET(_err, kErrorFileNotFound, "No such file or directory");
			return false;
		}

		const StringView ext = program.getExt();
		const bool batch = 0 == strCmpI(ext, ".bat")
			|| 0 == strCmpI(ext, ".cmd")
			;

		StringBuilder cmd;
		FilePath application;

		if (batch)
		{
			wchar_t systemDir[MAX_PATH];
			const UINT len = GetSystemDirectoryW(systemDir, BX_COUNTOF(systemDir) );
			char dir[kMaxFilePath];

			if (0 == len
			||  BX_COUNTOF(systemDir) <= len
			||  0 == fromUtf16(dir, BX_COUNTOF(dir), (const uint16_t*)systemDir) )
			{
				BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to find cmd.exe.");
				return false;
			}

			application.set(dir);
			application.join("cmd.exe");

			cmd.add("cmd.exe /e:ON /v:OFF /d /c \"");
			processPathAppend(cmd, program);

			for (const char* const* arg = &_argv[1]; NULL != *arg; ++arg)
			{
				cmd.add(' ');

				if (!processBatchArgAppend(cmd, *arg) )
				{
					BX_ERROR_SET(_err, kErrorProcessSpawn, "Batch file argument with a line break.");
					return false;
				}
			}

			cmd.add('"');
		}
		else
		{
			application = program;

			for (const char* const* arg = _argv; NULL != *arg; ++arg)
			{
				if (arg != _argv)
				{
					cmd.add(' ');
				}

				processArgAppend(cmd, *arg);
			}
		}

		if (kProcessCommandLineMax <= cmd.getLength() )
		{
			BX_ERROR_SET(_err, kErrorProcessSpawn, "Command line is too long.");
			return false;
		}

		char applicationPath[kMaxFilePath];
		const int32_t applicationLen = strCopy(applicationPath, BX_COUNTOF(applicationPath), application);

		for (int32_t ii = 0; ii < applicationLen; ++ii)
		{
			applicationPath[ii] = '/' == applicationPath[ii] ? '\\' : applicationPath[ii];
		}

		ArrayT<uint16_t> applicationWide;
		ArrayT<uint16_t> cmdWide;
		ArrayT<uint16_t> dirWide;

		if (!processToWide(applicationWide, StringView(applicationPath, applicationLen) )
		||  !processToWide(cmdWide, cmd.getView() )
		||  (!_dir.isEmpty() && !processToWide(dirWide, _dir) ) )
		{
			BX_ERROR_SET(_err, kErrorProcessSpawn, "Invalid UTF-8 in command line.");
			return false;
		}

		HANDLE pipeRead  = NULL;
		HANDLE pipeWrite = NULL;
		HANDLE inputRead  = NULL;
		HANDLE inputWrite = NULL;

		if (0 != (_flags & ProcessFlags::StdoutPipe) )
		{
			if (!CreatePipe(&pipeRead, &pipeWrite, NULL, 0)
			||  !SetHandleInformation(pipeWrite, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) )
			{
				processHandleClose(pipeRead);
				processHandleClose(pipeWrite);
				BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to create pipe.");
				return false;
			}
		}

		if (0 != (_flags & ProcessFlags::StdinPipe) )
		{
			if (!CreatePipe(&inputRead, &inputWrite, NULL, 0)
			||  !SetHandleInformation(inputRead, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT) )
			{
				processHandleClose(pipeRead);
				processHandleClose(pipeWrite);
				processHandleClose(inputRead);
				processHandleClose(inputWrite);
				BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to create pipe.");
				return false;
			}
		}

		HANDLE stdHandles[3] =
		{
			0 != (_flags & ProcessFlags::StdinPipe)  ? inputRead
			: 0 != (_flags & ProcessFlags::StdinNull)  ? processNullOpen(GENERIC_READ)  : processStdHandleDuplicate(STD_INPUT_HANDLE),
			0 != (_flags & ProcessFlags::StdoutPipe) ? pipeWrite
			: 0 != (_flags & ProcessFlags::StdoutNull) ? processNullOpen(GENERIC_WRITE) : processStdHandleDuplicate(STD_OUTPUT_HANDLE),
			0 != (_flags & ProcessFlags::StderrNull) ? processNullOpen(GENERIC_WRITE) : processStdHandleDuplicate(STD_ERROR_HANDLE),
		};

		if (0 != (_flags & ProcessFlags::StderrStdout)
		&&  NULL != stdHandles[1])
		{
			processHandleClose(stdHandles[2]);
			stdHandles[2] = NULL;
			DuplicateHandle(GetCurrentProcess(), stdHandles[1], GetCurrentProcess(), &stdHandles[2], 0, TRUE, DUPLICATE_SAME_ACCESS);
		}

		HANDLE inherit[3];
		uint32_t numInherit = 0;

		for (HANDLE handle : stdHandles)
		{
			if (NULL != handle)
			{
				inherit[numInherit++] = handle;
			}
		}

		SIZE_T attributeSize = 0;
		InitializeProcThreadAttributeList(NULL, 1, 0, &attributeSize);

		uint8_t attributeData[256];
		LPPROC_THREAD_ATTRIBUTE_LIST attributes = sizeof(attributeData) >= attributeSize
			? LPPROC_THREAD_ATTRIBUTE_LIST(attributeData)
			: NULL
			;

		const bool listed = NULL != attributes
			&& InitializeProcThreadAttributeList(attributes, 1, 0, &attributeSize)
			;

		if (listed
		&&  0 != numInherit)
		{
			UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherit, numInherit * sizeof(HANDLE), NULL, NULL);
		}

		STARTUPINFOEXW startupInfo;
		memSet(&startupInfo, 0, sizeof(startupInfo) );
		startupInfo.StartupInfo.cb         = sizeof(startupInfo);
		startupInfo.StartupInfo.dwFlags    = STARTF_USESTDHANDLES;
		startupInfo.StartupInfo.hStdInput  = stdHandles[0];
		startupInfo.StartupInfo.hStdOutput = stdHandles[1];
		startupInfo.StartupInfo.hStdError  = stdHandles[2];
		startupInfo.lpAttributeList        = listed ? attributes : NULL;

		DWORD creationFlags = listed ? EXTENDED_STARTUPINFO_PRESENT : 0;

		if (0 != (_flags & ProcessFlags::NewSession) )
		{
			creationFlags |= CREATE_NEW_PROCESS_GROUP | CREATE_NO_WINDOW;
		}
		else if (NULL == GetConsoleWindow() )
		{
			// Parent without a console: a console program would get a new window.
			creationFlags |= CREATE_NO_WINDOW;
		}

		PROCESS_INFORMATION processInfo;
		memSet(&processInfo, 0, sizeof(processInfo) );

		const BOOL created = CreateProcessW(
			  (LPCWSTR)applicationWide.getPtr()
			, (LPWSTR)cmdWide.getPtr()
			, NULL
			, NULL
			, 0 != numInherit
			, creationFlags
			, NULL
			, _dir.isEmpty() ? NULL : (LPCWSTR)dirWide.getPtr()
			, &startupInfo.StartupInfo
			, &processInfo
			);
		const DWORD error = GetLastError();

		if (listed)
		{
			DeleteProcThreadAttributeList(attributes);
		}

		for (HANDLE handle : stdHandles)
		{
			processHandleClose(handle);
		}

		if (!created)
		{
			processHandleClose(pipeRead);
			processHandleClose(inputWrite);

			switch (error)
			{
			case ERROR_FILE_NOT_FOUND:
			case ERROR_PATH_NOT_FOUND: BX_ERROR_SET(_err, kErrorFileNotFound, "No such file or directory"); break;
			case ERROR_ACCESS_DENIED:  BX_ERROR_SET(_err, kErrorAccess,       "Permission denied");         break;
			default:                   BX_ERROR_SET(_err, kErrorProcessSpawn, "Failed to start process.");  break;
			}

			return false;
		}

		CloseHandle(processInfo.hThread);

		m_handle = processInfo.hProcess;
		m_id     = processInfo.dwProcessId;

		if (NULL != pipeRead)
		{
			m_pipe = _open_osfhandle(intptr_t(pipeRead), _O_RDONLY | _O_BINARY);

			if (0 > m_pipe)
			{
				CloseHandle(pipeRead);
			}
		}

		if (NULL != inputWrite)
		{
			m_input = _open_osfhandle(intptr_t(inputWrite), _O_WRONLY | _O_BINARY);

			if (0 > m_input)
			{
				CloseHandle(inputWrite);
			}
		}

		return true;
	}

	void Process::close()
	{
		closeInput();

		if (0 <= m_pipe)
		{
			::_close(m_pipe);
			m_pipe = -1;
		}
	}

	void Process::closeInput()
	{
		if (0 <= m_input)
		{
			::_close(m_input);
			m_input = -1;
		}
	}

	int32_t Process::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (0 > m_input)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterWrite, "Process: Standard input isn't piped.");
			return 0;
		}

		const uint8_t* data = (const uint8_t*)_data;
		int32_t total = 0;

		while (total < _size)
		{
			const int put = ::_write(m_input, data + total, uint32_t(_size - total) );

			if (0 >= put)
			{
				break;
			}

			total += put;
		}

		if (total != _size)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterWrite, "Process: Standard input is closed.");
		}

		return total;
	}

	int32_t Process::readPartial(void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (0 > m_pipe)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterEof, "Process: Standard output isn't piped.");
			return 0;
		}

		const int got = ::_read(m_pipe, _data, uint32_t(_size) );

		if (0 < got)
		{
			return int32_t(got);
		}

		if (0 == got)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterEof, "Process: EOF.");
		}
		else
		{
			BX_ERROR_SET(_err, kErrorReaderWriterRead, "Process: Read error.");
		}

		return 0;
	}

	bool Process::poll(int32_t& _outExitCode)
	{
		if (!m_ended
		&&  NULL != m_handle
		&&  processHandlePoll(m_handle, 0, m_exitCode) )
		{
			m_ended  = true;
			m_handle = NULL;
		}

		_outExitCode = m_exitCode;
		return m_ended;
	}

	int32_t Process::wait()
	{
		if (!m_ended
		&&  NULL != m_handle
		&&  processHandlePoll(m_handle, INFINITE, m_exitCode) )
		{
			m_ended  = true;
			m_handle = NULL;
		}

		return m_exitCode;
	}

	bool pollProcess(uint32_t _id, int32_t& _outExitCode)
	{
		{
			MutexScope scope(s_detachedMutex);

			for (uint32_t ii = 0; ii < s_detachedCount; ++ii)
			{
				if (_id == s_detached[ii].id)
				{
					if (!processHandlePoll(s_detached[ii].handle, 0, _outExitCode) )
					{
						return false;
					}

					s_detached[ii] = s_detached[--s_detachedCount];
					return true;
				}
			}
		}

		const HANDLE handle = OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, _id);

		if (NULL == handle)
		{
			_outExitCode = 0;
			return true;
		}

		if (processHandlePoll(handle, 0, _outExitCode) )
		{
			return true;
		}

		CloseHandle(handle);
		return false;
	}

#else

	Process::~Process()
	{
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, Error* _err)
	{
		return open(_argv, _flags, StringView(), _err);
	}

	bool Process::open(const char* const* _argv, uint32_t _flags, const StringView& _dir, Error* _err)
	{
		BX_UNUSED(_argv, _flags, _dir);
		BX_ERROR_SET(_err, kErrorFileUnsupported, "Not supported on this platform.");
		return false;
	}

	void Process::close()
	{
	}

	void Process::closeInput()
	{
	}

	int32_t Process::readPartial(void* _data, int32_t _size, Error* _err)
	{
		BX_UNUSED(_data, _size);
		BX_ERROR_SET(_err, kErrorReaderWriterEof, "Process: Not supported on this platform.");
		return 0;
	}

	int32_t Process::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_UNUSED(_data, _size);
		BX_ERROR_SET(_err, kErrorReaderWriterWrite, "Process: Not supported on this platform.");
		return 0;
	}

	bool Process::poll(int32_t& _outExitCode)
	{
		_outExitCode = m_exitCode;
		return true;
	}

	int32_t Process::wait()
	{
		return m_exitCode;
	}

	bool pollProcess(uint32_t _id, int32_t& _outExitCode)
	{
		BX_UNUSED(_id);
		_outExitCode = 0;
		return true;
	}

	bool processProgramFind(FilePath& _outFilePath, const StringView& _name)
	{
		BX_UNUSED(_outFilePath, _name);
		return false;
	}

#endif // BX_PROCESS_*

	int32_t Process::read(void* _data, int32_t _size, Error* _err)
	{
		uint8_t* data = (uint8_t*)_data;
		int32_t  size = 0;

		while (size < _size)
		{
			const int32_t got = readPartial(&data[size], _size - size, _err);

			if (0 == got)
			{
				break;
			}

			size += got;
		}

		return size;
	}

	static constexpr int32_t kProcessArgsMax = 256;

	static bool processArgvMake(const char** _outArgv, char* _buffer, int32_t _bufferSize, const FilePath& _filePath, const StringView& _args)
	{
		if (_args.getLength() >= _bufferSize)
		{
			return false;
		}

		int32_t num = 0;
		_outArgv[num++] = _filePath.getCPtr();

		char* dst = _buffer;

		for (const char* ptr = _args.getPtr(), *term = _args.getTerm(); ptr < term;)
		{
			if (isSpace(*ptr) )
			{
				++ptr;
				continue;
			}

			if (kProcessArgsMax - 1 <= num)
			{
				return false;
			}

			_outArgv[num++] = dst;

			for (bool quoted = false; ptr < term && (quoted || !isSpace(*ptr) ); ++ptr)
			{
				if ('"' == *ptr)
				{
					quoted = !quoted;
					continue;
				}

				*dst++ = *ptr;
			}

			*dst++ = '\0';
		}

		_outArgv[num] = NULL;

		return true;
	}

	static bool processOpen(Process& _process, const FilePath& _filePath, const StringView& _args, uint32_t _flags, Error* _err)
	{
		const char* argv[kProcessArgsMax];
		char buffer[kMaxFilePath*2];

		if (!processArgvMake(argv, buffer, BX_COUNTOF(buffer), _filePath, _args) )
		{
			BX_ERROR_SET(_err, kErrorReaderWriterOpen, "Process: Command line is too long.");
			return false;
		}

		if (!_process.open(argv, _flags, ErrorIgnore{}) )
		{
			BX_ERROR_SET(_err, kErrorReaderWriterOpen, "Process: Failed to open process.");
			return false;
		}

		return true;
	}

	ProcessReader::ProcessReader()
		: m_exitCode(0)
		, m_open(false)
	{
	}

	ProcessReader::~ProcessReader()
	{
		BX_ASSERT(!m_open, "Process not closed!");
	}

	bool ProcessReader::open(const FilePath& _filePath, const StringView& _args, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (m_open)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterAlreadyOpen, "ProcessReader: File is already open.");
			return false;
		}

		m_open = processOpen(m_process, _filePath, _args, ProcessFlags::StdoutPipe, _err);
		return m_open;
	}

	void ProcessReader::close()
	{
		BX_ASSERT(m_open, "Process not open!");
		m_process.close();
		m_exitCode = m_process.wait();
		m_open     = false;
	}

	int32_t ProcessReader::read(void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");
		return m_process.read(_data, _size, _err);
	}

	int32_t ProcessReader::getExitCode() const
	{
		return m_exitCode;
	}

	ProcessWriter::ProcessWriter()
		: m_exitCode(0)
		, m_open(false)
	{
	}

	ProcessWriter::~ProcessWriter()
	{
		BX_ASSERT(!m_open, "Process not closed!");
	}

	bool ProcessWriter::open(const FilePath& _filePath, const StringView& _args, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (m_open)
		{
			BX_ERROR_SET(_err, kErrorReaderWriterAlreadyOpen, "ProcessWriter: File is already open.");
			return false;
		}

		m_open = processOpen(m_process, _filePath, _args, ProcessFlags::StdinPipe, _err);
		return m_open;
	}

	void ProcessWriter::close()
	{
		BX_ASSERT(m_open, "Process not open!");
		m_process.closeInput();
		m_process.close();
		m_exitCode = m_process.wait();
		m_open     = false;
	}

	int32_t ProcessWriter::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");
		return m_process.write(_data, _size, _err);
	}

	int32_t ProcessWriter::getExitCode() const
	{
		return m_exitCode;
	}

} // namespace bx
