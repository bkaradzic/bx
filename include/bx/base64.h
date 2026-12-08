/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#ifndef BX_BASE64_H_HEADER_GUARD
#define BX_BASE64_H_HEADER_GUARD

#include "readerwriter.h"

namespace bx
{
	BX_ERROR_RESULT(kErrorBase64Invalid, BX_MAKEFOURCC('b', 'x', 7, 1) );

	constexpr uint32_t kBase64ReaderChunk = 1024; //!< Base64Reader reads its text this many bytes at a time.
	constexpr uint32_t kBase64WriterChunk = 1024; //!< Base64Writer writes its text this many bytes at a time.

	/// Base64 reader: decodes base64 text (RFC 4648's alphabet) read from another reader.
	///
	/// @remarks
	///   ASCII whitespace in the text is skipped and padding may be left out (as data: URIs and
	///   the WHATWG's forgiving base64 decode allow). The text ends at its end or at the first
	///   `=`; nothing after a `=` is read.
	///
	class Base64Reader : public ReaderI
	{
		BX_CLASS(Base64Reader
			, NO_DEFAULT_CTOR
			, NO_COPY
			);

	public:
		/// Reads base64 text from `_reader`.
		///
		/// @param[in] _reader Reader of the text.
		///
		Base64Reader(ReaderI* _reader);

		///
		virtual ~Base64Reader();

		/// Decodes up to `_size` bytes.
		///
		/// @param[out] _data Decoded bytes.
		/// @param[in] _size Number of bytes to decode.
		/// @param[in,out] _err Error: `kErrorReaderWriterEof` when the text ends before
		///   `_size` bytes, `kErrorBase64Invalid` for a character outside of the alphabet or
		///   text that ends one character into a group of four.
		///
		/// @returns Number of bytes decoded.
		///
		virtual int32_t read(void* _data, int32_t _size, Error* _err) override;

	private:
		ReaderI* m_reader;
		uint32_t m_bits;
		uint32_t m_numBits;
		uint32_t m_numChars;
		uint32_t m_pos;
		uint32_t m_num;
		bool     m_end;
		bool     m_invalid;
		char     m_text[kBase64ReaderChunk];
	};

	/// Base64 writer: encodes what's written to it as base64 text (RFC 4648, padded, no line
	/// breaks) into another writer.
	///
	/// @remarks
	///   The last one or two bytes are held until flush(), which must be called once all has
	///   been written.
	///
	class Base64Writer : public WriterI
	{
		BX_CLASS(Base64Writer
			, NO_DEFAULT_CTOR
			, NO_COPY
			);

	public:
		/// Writes base64 text to `_writer`.
		///
		/// @param[in] _writer Writer of the text.
		///
		Base64Writer(WriterI* _writer);

		///
		virtual ~Base64Writer();

		/// Encodes `_size` bytes.
		///
		/// @param[in] _data Bytes.
		/// @param[in] _size Number of bytes.
		/// @param[in,out] _err Error, when the text's writer fails.
		///
		/// @returns Number of bytes encoded.
		///
		virtual int32_t write(const void* _data, int32_t _size, Error* _err) override;

		/// Writes the held bytes' group, padded.
		///
		/// @param[in,out] _err Error, when the text's writer fails.
		///
		/// @returns Number of characters written.
		///
		int32_t flush(Error* _err);

	private:
		WriterI* m_writer;
		uint8_t  m_held[2];
		uint32_t m_numHeld;
	};

} // namespace bx

#endif // BX_BASE64_H_HEADER_GUARD
