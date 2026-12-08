/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_PROCESS_H_HEADER_GUARD
#define BX_PROCESS_H_HEADER_GUARD

#include "error.h"
#include "filepath.h"
#include "readerwriter.h"

#define BX_PROCESS_POSIX   (BX_CONFIG_CRT_PROCESS && BX_PLATFORM_POSIX)
#define BX_PROCESS_WINDOWS (BX_CONFIG_CRT_PROCESS && BX_PLATFORM_WINDOWS)

namespace bx
{
	BX_ERROR_RESULT(kErrorProcessSpawn, BX_MAKEFOURCC('b', 'x', 6, 1) );

	/// Process flags.
	struct ProcessFlags
	{
		/// Process flags:
		enum Enum
		{
			None         = 0,
			NewSession   = 1<<0, //!< Own session, without a controlling terminal; it outlives the parent's.
			StdinNull    = 1<<1, //!< Standard input from the null device, otherwise the parent's.
			StdinPipe    = 1<<2, //!< Standard input from a pipe, `Process::write` writes it.
			StdoutNull   = 1<<3, //!< Standard output to the null device.
			StdoutPipe   = 1<<4, //!< Standard output to a pipe, `Process::read` reads it.
			StderrNull   = 1<<5, //!< Standard error to the null device.
			StderrStdout = 1<<6, //!< Standard error to where standard output goes, the pipe with `StdoutPipe`.
		};
	};

	/// Child process, started from an argument vector, without a shell.
	///
	class Process
		: public CloserI
		, public ReaderI
		, public WriterI
	{
		BX_CLASS_NO_COPY(Process);

	public:
		/// Constructs process that's not running.
		///
		Process();

		/// Destroys process: closes the pipes, doesn't wait for the process or stop it.
		///
		virtual ~Process();

		/// Starts process.
		///
		/// @param[in] _argv NULL-terminated argument vector, `_argv[0]` is searched for in `PATH`
		///   when it has no `/`. On Windows, as `processProgramFind` finds it, and batch files
		///   run with `cmd.exe`, their arguments quoted so that it doesn't expand them.
		/// @param[in] _flags `ProcessFlags::Enum` flags.
		/// @param[out] _err Error, `kErrorFileNotFound` when the program isn't found,
		///   `kErrorAccess` when it can't be run, `kErrorFileUnsupported` on platforms without
		///   processes, `kErrorProcessSpawn` otherwise.
		///
		/// @returns True if started.
		///
		/// @remarks
		///   Process started before is closed first, it's not waited for.
		///
		bool open(const char* const* _argv, uint32_t _flags = ProcessFlags::None, Error* _err = ErrorIgnore{});

		/// Starts process in working directory.
		///
		/// @param[in] _argv NULL-terminated argument vector, as `open` above. `_argv[0]` with
		///   `/` in it, and not absolute, is relative to `_dir`.
		/// @param[in] _flags `ProcessFlags::Enum` flags.
		/// @param[in] _dir Working directory, the parent's when empty.
		/// @param[out] _err Error, as `open` above.
		///
		/// @returns True if started.
		///
		bool open(const char* const* _argv, uint32_t _flags, const StringView& _dir, Error* _err = ErrorIgnore{});

		/// Closes standard input and standard output pipes. Process keeps running, `poll` and
		/// `wait` still work.
		///
		virtual void close() override;

		/// Writes standard input, with `ProcessFlags::StdinPipe`. Blocks until all data is
		/// written, or process closes its input.
		///
		/// @param[in] _data Data.
		/// @param[in] _size Data size.
		/// @param[out] _err Error, `kErrorReaderWriterWrite` when not all data is written.
		///
		/// @returns Bytes written, less than `_size` once process closed its input, 0 without
		///   `ProcessFlags::StdinPipe`.
		///
		/// @remarks
		///   Writing after process closed its input doesn't raise `SIGPIPE`.
		///
		virtual int32_t write(const void* _data, int32_t _size, Error* _err) override;

		/// Closes standard input pipe, process reads end of input.
		///
		void closeInput();

		/// Reads standard output, with `ProcessFlags::StdoutPipe`. Blocks until `_size` bytes
		/// are read, or process closes its output.
		///
		/// @param[out] _data Buffer.
		/// @param[in] _size Buffer size.
		/// @param[out] _err Error, `kErrorReaderWriterEof` when output ends before `_size` bytes,
		///   `kErrorReaderWriterRead` on error.
		///
		/// @returns Bytes read.
		///
		virtual int32_t read(void* _data, int32_t _size, Error* _err) override;

		/// Reads standard output, with `ProcessFlags::StdoutPipe`. Blocks until there's data,
		/// and returns what's there, without waiting for `_size` bytes.
		///
		/// @param[out] _data Buffer.
		/// @param[in] _size Buffer size.
		/// @param[out] _err Error, `kErrorReaderWriterEof` once process closed its output, or
		///   without `ProcessFlags::StdoutPipe`, `kErrorReaderWriterRead` on error.
		///
		/// @returns Bytes read, at most `_size`, 0 with error.
		///
		int32_t readPartial(void* _data, int32_t _size, Error* _err = ErrorIgnore{});

		/// Checks if process ended, without waiting.
		///
		/// @param[out] _outExitCode Exit code, 128 + signal number when killed by a signal,
		///   -1 while it's running, or if it's not started.
		///
		/// @returns True once ended.
		///
		bool poll(int32_t& _outExitCode);

		/// Waits for process to end.
		///
		/// @returns Exit code, 128 + signal number when killed by a signal, -1 if not started.
		///
		int32_t wait();

		/// Returns process id.
		///
		/// @returns Process id, 0 if not started.
		///
		uint32_t getId() const { return m_id; }

	private:
		void*    m_handle;
		uint32_t m_id;
		int32_t  m_pipe;
		int32_t  m_input;
		int32_t  m_exitCode;
		bool     m_ended;
	};

	/// Finds program the way `Process::open` does.
	///
	/// @param[out] _outFilePath Program's path.
	/// @param[in] _name Program, as it is when it has a `/`, otherwise searched for in `PATH`.
	///   On Windows, also with the extensions in `PATHEXT`.
	///
	/// @returns True if found.
	///
	bool processProgramFind(FilePath& _outFilePath, const StringView& _name);

	/// Checks if child process `_id` ended, without waiting. For processes whose `Process` is
	/// gone.
	///
	/// @param[in] _id Process id, `Process::getId`.
	/// @param[out] _outExitCode Exit code, 128 + signal number when killed by a signal, 0 when
	///   it isn't a child of this process (nothing to wait for).
	///
	/// @returns True once ended.
	///
	bool pollProcess(uint32_t _id, int32_t& _outExitCode);

	/// Reads standard output of process started with `Process`.
	///
	class ProcessReader
		: public ProcessOpenI
		, public CloserI
		, public ReaderI
	{
	public:
		/// Constructs reader without process.
		///
		ProcessReader();

		/// Destroys reader. It must be closed.
		///
		~ProcessReader();

		/// Starts process with standard output to pipe. Standard input and standard error are
		/// the parent's.
		///
		/// @param[in] _filePath Program, as `Process::open` finds it.
		/// @param[in] _args Arguments, split at spaces, double quotes group, no shell.
		/// @param[out] _err Error, `kErrorReaderWriterAlreadyOpen` when already open,
		///   `kErrorReaderWriterOpen` when arguments are too long, or process isn't started.
		///
		/// @returns True if started.
		///
		virtual bool open(const FilePath& _filePath, const StringView& _args, Error* _err) override;

		/// Closes standard output pipe, and waits for process to end.
		///
		virtual void close() override;

		/// Reads standard output. Blocks until `_size` bytes are read, or process closes its
		/// output.
		///
		/// @param[out] _data Buffer.
		/// @param[in] _size Buffer size.
		/// @param[out] _err Error, `kErrorReaderWriterEof` when output ends before `_size` bytes.
		///
		/// @returns Bytes read.
		///
		virtual int32_t read(void* _data, int32_t _size, Error* _err) override;

		/// Returns exit code.
		///
		/// @returns Exit code of process from last `close`, 0 before first.
		///
		int32_t getExitCode() const;

	private:
		Process m_process;
		int32_t m_exitCode;
		bool    m_open;
	};

	/// Writes standard input of process started with `Process`.
	///
	class ProcessWriter
		: public ProcessOpenI
		, public CloserI
		, public WriterI
	{
	public:
		/// Constructs writer without process.
		///
		ProcessWriter();

		/// Destroys writer. It must be closed.
		///
		~ProcessWriter();

		/// Starts process with standard input from pipe. Standard output and standard error
		/// are the parent's.
		///
		/// @param[in] _filePath Program, as `Process::open` finds it.
		/// @param[in] _args Arguments, split at spaces, double quotes group, no shell.
		/// @param[out] _err Error, `kErrorReaderWriterAlreadyOpen` when already open,
		///   `kErrorReaderWriterOpen` when arguments are too long, or process isn't started.
		///
		/// @returns True if started.
		///
		virtual bool open(const FilePath& _filePath, const StringView& _args, Error* _err) override;

		/// Closes standard input pipe, and waits for process to end.
		///
		virtual void close() override;

		/// Writes standard input. Blocks until all data is written, or process closes its
		/// input.
		///
		/// @param[in] _data Data.
		/// @param[in] _size Data size.
		/// @param[out] _err Error, `kErrorReaderWriterWrite` when not all data is written.
		///
		/// @returns Bytes written.
		///
		virtual int32_t write(const void* _data, int32_t _size, Error* _err) override;

		/// Returns exit code.
		///
		/// @returns Exit code of process from last `close`, 0 before first.
		///
		int32_t getExitCode() const;

	private:
		Process m_process;
		int32_t m_exitCode;
		bool    m_open;
	};

} // namespace bx

#endif // BX_PROCESS_H_HEADER_GUARD
