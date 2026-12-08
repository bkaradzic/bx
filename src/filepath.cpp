/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include <bx/file.h>
#include <bx/os.h>
#include <bx/readerwriter.h>
#include <bx/scanner.h>

#if BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
#	include <direct.h>   // _wgetcwd
#elif !BX_CRT_MSVC
#	include <unistd.h>   // getcwd
#endif // BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE

#if BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
#if !defined(GetModuleFileName)
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(void* _module, wchar_t* _outFilePath, unsigned long _size);
#endif
extern "C" __declspec(dllimport) unsigned long __stdcall GetTempPathW(unsigned long _max, wchar_t* _outFilePath);

struct BxKnownFolderId
{
	uint32_t data1;
	uint16_t data2;
	uint16_t data3;
	uint8_t  data4[8];
};

typedef long (__stdcall* PFN_SHGetKnownFolderPath)(const BxKnownFolderId& _id, unsigned long _flags, void* _token, wchar_t** _outPath);
typedef void (__stdcall* PFN_CoTaskMemFree)(void* _ptr);
#elif BX_PLATFORM_OSX
extern "C" int _NSGetExecutablePath(char* _buf, uint32_t* _bufSize);
#endif // BX_PLATFORM_*

namespace bx
{
	static bool isNotPathSeparator(char _ch)
	{
		return !isPathSeparator(_ch);
	}

	static int32_t normalizeFilePath(char* _dst, int32_t _dstSize, const char* _src, int32_t _num)
	{
		// Reference(s):
		// - Lexical File Names in Plan 9 or Getting Dot-Dot Right
		//   https://web.archive.org/web/20180629044444/https://9p.io/sys/doc/lexnames.html

		const StringView src(_src, strLen(_src, _num) );

		if (src.isEmpty() )
		{
			return strCopy(_dst, _dstSize, ".");
		}

		int32_t size = 0;

		StaticMemoryBlockWriter writer(_dst, _dstSize);
		Error err;

		Scanner scanner(src);

		// Everything below `dotdot` is a prefix `..` can't back out of.
		int32_t dotdot = 0;

		if (2 <= src.getLength()
		&&  ':' == src.getPtr()[1])
		{
			size += write(&writer, toUpper(src.getPtr()[0]), &err);
			size += write(&writer, ':', &err);
			scanner.seek(2);
			dotdot = size;
		}

		const bool rooted = !scanner.accept(isPathSeparator).isEmpty();

		if (rooted)
		{
			size += write(&writer, '/', &err);
			dotdot = size;
		}

		const int32_t rootSize = size;

		bool trailingSlash = false;

		while (!scanner.isDone()
		&&     err.isOk() )
		{
			if (!scanner.acceptWhile(isPathSeparator).isEmpty() )
			{
				trailingSlash = scanner.isDone();
				continue;
			}

			const StringView component = scanner.acceptWhile(isNotPathSeparator);

			if (component == ".")
			{
				continue;
			}

			if (component == "..")
			{
				if (dotdot < size)
				{
					for (--size
						; dotdot < size && !isPathSeparator(_dst[size])
						; --size)
					{
					}

					seek(&writer, size, Whence::Begin);
				}
				else if (!rooted)
				{
					if (0 < size)
					{
						size += write(&writer, '/', &err);
					}

					size += write(&writer, "..", &err);
					dotdot = size;
				}

				continue;
			}

			if (rooted ? rootSize != size : 0 != size)
			{
				size += write(&writer, '/', &err);
			}

			size += write(&writer, component, &err);
		}

		if (0 == size)
		{
			size += write(&writer, '.', &err);
		}

		if (trailingSlash)
		{
			size += write(&writer, '/', &err);
		}

		write(&writer, '\0', &err);

		return size;
	}

	static bool getEnv(char* _out, uint32_t* _inOutSize, const StringView& _name, FileType::Enum _type)
	{
		uint32_t len = *_inOutSize;
		*_out = '\0';

		if (getEnv(_out, &len, _name) )
		{
			FileInfo fi;
			if (stat(fi, _out)
			&&  _type == fi.type)
			{
				*_inOutSize = len;
				return true;
			}
		}

		return false;
	}

	static char* pwd(char* _buffer, uint32_t _size)
	{
#if BX_PLATFORM_PS4 \
 || BX_PLATFORM_PS5 \
 || BX_CRT_NONE
		BX_UNUSED(_buffer, _size);
		return NULL;
#elif BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
		wchar_t tmp[kMaxFilePath];

		if (NULL == ::_wgetcwd(tmp, BX_COUNTOF(tmp) )
		||  0 == fromUtf16(_buffer, int32_t(_size), (const uint16_t*)tmp) )
		{
			return NULL;
		}

		return _buffer;
#else
		return ::getcwd(_buffer, _size);
#endif // BX_PLATFORM_*
	}

	static bool getCurrentPath(char* _out, uint32_t* _inOutSize)
	{
		uint32_t len = *_inOutSize;
		if (NULL != pwd(_out, len))
		{
			*_inOutSize = strLen(_out);
			return true;
		}

		return false;
	}

	static bool getExecutablePath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
		wchar_t tmp[kMaxFilePath];
		const uint32_t len = ::GetModuleFileNameW(NULL, tmp, BX_COUNTOF(tmp) );

		if (0 == len
		||  BX_COUNTOF(tmp) <= len)
		{
			return false;
		}

		const int32_t num = fromUtf16(_out, int32_t(*_inOutSize), (const uint16_t*)tmp);
		*_inOutSize = 0 != num ? num-1 : fromUtf16(NULL, 0, (const uint16_t*)tmp)-1;
		return 0 != num;
#elif BX_PLATFORM_ANDROID || BX_PLATFORM_LINUX
		char tmp[64];
		snprintf(tmp, sizeof(tmp), "/proc/%d/exe", getpid() );
		ssize_t result = readlink(tmp, _out, *_inOutSize);

		if (-1 < result)
		{
			*_inOutSize = uint32_t(result);
			return true;
		}

		return false;
#elif BX_PLATFORM_OSX
		uint32_t len = *_inOutSize;
		bool result = _NSGetExecutablePath(_out, &len);
		return 0 == result;
#else
		BX_UNUSED(_out, _inOutSize);
		return false;
#endif // BX_PLATFORM_*
	}

	static bool getHomePath(char* _out, uint32_t* _inOutSize)
	{
		return false
#if BX_PLATFORM_WINDOWS
			|| getEnv(_out, _inOutSize, "USERPROFILE", FileType::Dir)
#endif // BX_PLATFORM_WINDOWS
			|| getEnv(_out, _inOutSize, "HOME", FileType::Dir)
			;
	}

	static bool getTempPath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS || BX_PLATFORM_WINRT || BX_PLATFORM_XBOXONE
		wchar_t tmp[kMaxFilePath];
		const uint32_t len = ::GetTempPathW(BX_COUNTOF(tmp), tmp);

		if (0 == len
		||  BX_COUNTOF(tmp) <= len)
		{
			return false;
		}

		const int32_t num = fromUtf16(_out, int32_t(*_inOutSize), (const uint16_t*)tmp);
		*_inOutSize = 0 != num ? num-1 : fromUtf16(NULL, 0, (const uint16_t*)tmp)-1;
		return 0 != num;
#else
		static const StringView s_tmp[] =
		{
			"TMPDIR",
			"TMP",
			"TEMP",
			"TEMPDIR",

			""
		};

		for (const StringView* tmp = s_tmp; !tmp->isEmpty(); ++tmp)
		{
			uint32_t len = *_inOutSize;
			*_out = '\0';
			bool ok = getEnv(_out, &len, *tmp, FileType::Dir);

			if (ok
			&&  len != 0
			&&  len < *_inOutSize)
			{
				*_inOutSize = len;
				return ok;
			}
		}

		FileInfo fi;
		if (stat(fi, "/tmp")
		&&  FileType::Dir == fi.type)
		{
			strCopy(_out, *_inOutSize, "/tmp");
			*_inOutSize = 4;
			return true;
		}

		return false;
#endif // BX_PLATFORM_*
	}

	[[maybe_unused]] static bool pathCopy(char* _out, uint32_t* _inOutSize, const FilePath& _path)
	{
		const StringView path(_path);

		if (path.getLength() >= int32_t(*_inOutSize) )
		{
			return false;
		}

		strCopy(_out, int32_t(*_inOutSize), path);
		*_inOutSize = uint32_t(path.getLength() );
		return true;
	}

#if BX_PLATFORM_WINDOWS
	static bool getKnownFolderPath(const BxKnownFolderId& _id, char* _out, uint32_t* _inOutSize)
	{
		void* shell32 = dlopen("shell32.dll");
		void* ole32   = dlopen("ole32.dll");

		const PFN_SHGetKnownFolderPath getKnownFolder = NULL != shell32 ? dlsym<PFN_SHGetKnownFolderPath>(shell32, "SHGetKnownFolderPath") : NULL;
		const PFN_CoTaskMemFree        coTaskMemFree  = NULL != ole32   ? dlsym<PFN_CoTaskMemFree>(ole32, "CoTaskMemFree")              : NULL;

		bool ok = false;

		if (true
		&&  NULL != getKnownFolder
		&&  NULL != coTaskMemFree
		   )
		{
			wchar_t* path = NULL;

			if (0 <= getKnownFolder(_id, 0, NULL, &path) )
			{
				const int32_t num = fromUtf16(_out, int32_t(*_inOutSize), (const uint16_t*)path);
				*_inOutSize = 0 != num ? num-1 : 0;
				ok = 0 != num;
			}

			coTaskMemFree(path);
		}

		if (NULL != ole32)
		{
			dlclose(ole32);
		}

		if (NULL != shell32)
		{
			dlclose(shell32);
		}

		return ok;
	}
#endif // BX_PLATFORM_WINDOWS

#if BX_PLATFORM_OSX
	static bool getHomeRelativePath(const StringView& _relative, char* _out, uint32_t* _inOutSize)
	{
		uint32_t len = *_inOutSize;

		if (!getHomePath(_out, &len) )
		{
			return false;
		}

		FilePath path(StringView(_out, int32_t(len) ) );
		path.join(_relative);
		return pathCopy(_out, _inOutSize, path);
	}
#endif // BX_PLATFORM_OSX

#if BX_PLATFORM_LINUX || BX_PLATFORM_BSD
	static bool getXdgPath(const StringView& _env, const StringView& _default, char* _out, uint32_t* _inOutSize)
	{
		uint32_t len = *_inOutSize;

		if (true
		&&  getEnv(_out, &len, _env)
		&&  0 != len
		&&  '/' == _out[0]
		   )
		{
			*_inOutSize = len;
			return true;
		}

		len = *_inOutSize;

		if (!getHomePath(_out, &len) )
		{
			return false;
		}

		FilePath path(StringView(_out, int32_t(len) ) );
		path.join(_default);
		return pathCopy(_out, _inOutSize, path);
	}
#endif // BX_PLATFORM_LINUX || BX_PLATFORM_BSD

	static bool getConfigPath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS
		static constexpr BxKnownFolderId kFolderRoamingAppData = { 0x3eb685db, 0x65f9, 0x4cf6, { 0xa0, 0x3a, 0xe3, 0xef, 0x65, 0x72, 0x9f, 0x3d } };
		return getKnownFolderPath(kFolderRoamingAppData, _out, _inOutSize);
#elif BX_PLATFORM_OSX
		return getHomeRelativePath("Library/Application Support", _out, _inOutSize);
#elif BX_PLATFORM_LINUX || BX_PLATFORM_BSD
		return getXdgPath("XDG_CONFIG_HOME", ".config", _out, _inOutSize);
#else
		BX_UNUSED(_out, _inOutSize);
		return false;
#endif // BX_PLATFORM_*
	}

	static bool getDownloadsPath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS
		static constexpr BxKnownFolderId kFolderDownloads = { 0x374de290, 0x123f, 0x4565, { 0x91, 0x64, 0x39, 0xc4, 0x92, 0x5e, 0x46, 0x7b } };
		return getKnownFolderPath(kFolderDownloads, _out, _inOutSize);
#elif BX_PLATFORM_OSX
		return getHomeRelativePath("Downloads", _out, _inOutSize);
#elif BX_PLATFORM_LINUX || BX_PLATFORM_BSD
		char home[kMaxFilePath];
		uint32_t homeLen = BX_COUNTOF(home);

		if (!getHomePath(home, &homeLen) )
		{
			return false;
		}

		char config[kMaxFilePath];
		uint32_t configLen = BX_COUNTOF(config);

		if (!getConfigPath(config, &configLen) )
		{
			return false;
		}

		FilePath dirs(StringView(config, int32_t(configLen) ) );
		dirs.join("user-dirs.dirs");

		char text[4096];
		int32_t size = 0;

		{
			FileReader reader;

			if (!open(&reader, dirs) )
			{
				return false;
			}

			Error err;
			size = read(&reader, text, int32_t(sizeof(text) - 1), &err);
			close(&reader);
		}

		static constexpr StringView kKey = "XDG_DOWNLOAD_DIR=\"";

		StringView value;

		for (LineReader lr(StringView(text, max(size, 0) ) ); !lr.isDone();)
		{
			const StringView line = strLTrimSpace(lr.next() );

			if (0 == strCmp(line, kKey, kKey.getLength() ) )
			{
				const StringView rest(line.getPtr() + kKey.getLength(), line.getTerm() );
				const StringView quote = strFind(rest, '"');

				if (!quote.isEmpty() )
				{
					value = StringView(rest.getPtr(), quote.getPtr() );
				}
			}
		}

		if (value.isEmpty() )
		{
			return false;
		}

		FilePath path;

		if (true
		&&  0 == strCmp(value, "$HOME", 5)
		&&  (5 == value.getLength() || '/' == value.getPtr()[5])
		   )
		{
			path.set(StringView(home, int32_t(homeLen) ) );
			value = StringView(value.getPtr() + 5, value.getTerm() );

			if (!value.isEmpty() )
			{
				path.join(value);
			}
		}
		else if ('/' == value.getPtr()[0])
		{
			path.set(value);
		}
		else
		{
			return false;
		}

		return pathCopy(_out, _inOutSize, path);
#else
		BX_UNUSED(_out, _inOutSize);
		return false;
#endif // BX_PLATFORM_*
	}

	static bool getDataPath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS
		static constexpr BxKnownFolderId kFolderLocalAppData = { 0xf1b32785, 0x6fba, 0x4fcf, { 0x9d, 0x55, 0x7b, 0x8e, 0x7f, 0x15, 0x70, 0x91 } };
		return getKnownFolderPath(kFolderLocalAppData, _out, _inOutSize);
#elif BX_PLATFORM_OSX
		return getHomeRelativePath("Library/Application Support", _out, _inOutSize);
#elif BX_PLATFORM_LINUX || BX_PLATFORM_BSD
		return getXdgPath("XDG_DATA_HOME", ".local/share", _out, _inOutSize);
#else
		BX_UNUSED(_out, _inOutSize);
		return false;
#endif // BX_PLATFORM_*
	}

	static bool getCachePath(char* _out, uint32_t* _inOutSize)
	{
#if BX_PLATFORM_WINDOWS
		return getDataPath(_out, _inOutSize);
#elif BX_PLATFORM_OSX
		return getHomeRelativePath("Library/Caches", _out, _inOutSize);
#elif BX_PLATFORM_LINUX || BX_PLATFORM_BSD
		return getXdgPath("XDG_CACHE_HOME", ".cache", _out, _inOutSize);
#else
		BX_UNUSED(_out, _inOutSize);
		return false;
#endif // BX_PLATFORM_*
	}

	FilePath::FilePath()
	{
		set("");
	}

	FilePath::FilePath(Dir::Enum _dir)
	{
		set(_dir);
	}

	FilePath::FilePath(const char* _rhs)
	{
		set(_rhs);
	}

	FilePath::FilePath(const StringView& _filePath)
	{
		set(_filePath);
	}

	FilePath& FilePath::operator=(const char* _rhs)
	{
		set(_rhs);
		return *this;
	}

	FilePath& FilePath::operator=(const StringView& _rhs)
	{
		set(_rhs);
		return *this;
	}

	void FilePath::clear()
	{
		if (!isEmpty() )
		{
			set("");
		}
	}

	void FilePath::set(Dir::Enum _dir)
	{
		bool ok = false;
		char tmp[kMaxFilePath];
		uint32_t len = BX_COUNTOF(tmp);

		switch (_dir)
		{
		case Dir::Current:    ok = getCurrentPath(tmp, &len);    break;
		case Dir::Executable: ok = getExecutablePath(tmp, &len); break;
		case Dir::Home:       ok = getHomePath(tmp, &len);       break;
		case Dir::Temp:       ok = getTempPath(tmp, &len);       break;
		case Dir::Downloads:  ok = getDownloadsPath(tmp, &len);  break;
		case Dir::Config:     ok = getConfigPath(tmp, &len);     break;
		case Dir::Data:       ok = getDataPath(tmp, &len);       break;
		case Dir::Cache:      ok = getCachePath(tmp, &len);      break;

		default: break;
		}

		len = ok ? len : 0;

		set(StringView(tmp, len) );
	}

	void FilePath::set(const StringView& _filePath)
	{
		normalizeFilePath(
			  m_filePath
			, BX_COUNTOF(m_filePath)
			, _filePath.getPtr()
			, _filePath.getLength()
			);
	}

	void FilePath::join(const StringView& _str)
	{
		char tmp[kMaxFilePath];
		strCopy(tmp, BX_COUNTOF(tmp), m_filePath);
		strCat(tmp, BX_COUNTOF(tmp), "/");
		strCat(tmp, BX_COUNTOF(tmp), _str);
		set(tmp);
	}

	FilePath::operator StringView() const
	{
		return StringView(m_filePath, strLen(m_filePath) );
	}

	const char* FilePath::getCPtr() const
	{
		return m_filePath;
	}

	StringView FilePath::getPath() const
	{
		StringView end = strRFind(m_filePath, '/');
		if (!end.isEmpty() )
		{
			return StringView(m_filePath, end.getPtr()+1);
		}

		return StringView();
	}

	StringView FilePath::getFileName() const
	{
		StringView fileName = strRFind(m_filePath, '/');
		if (!fileName.isEmpty() )
		{
			return StringView(fileName.getPtr()+1);
		}

		return getCPtr();
	}

	StringView FilePath::getBaseName() const
	{
		const StringView fileName = getFileName();
		if (!fileName.isEmpty() )
		{
			StringView ext = strFind(fileName, '.');
			if (!ext.isEmpty() )
			{
				return StringView(fileName.getPtr(), ext.getPtr() );
			}

			return fileName;
		}

		return StringView();
	}

	StringView FilePath::getExt() const
	{
		const StringView fileName = getFileName();
		if (!fileName.isEmpty() )
		{
			const StringView dot = strFind(fileName, '.');
			return StringView(dot.getPtr(), fileName.getTerm() );
		}

		return StringView();
	}

	bool FilePath::isAbsolute() const
	{
		return  '/' == m_filePath[0] // no drive letter
			|| (':' == m_filePath[1] && '/' == m_filePath[2]) // with drive letter
			;
	}

	bool FilePath::isEmpty() const
	{
		return 0 == strCmp(m_filePath, ".");
	}

} // namespace bx
