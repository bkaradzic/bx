/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include <bx/base64.h>

namespace bx
{
	constexpr uint8_t kBase64Space     = 0x40;
	constexpr uint8_t kBase64Pad       = 0x41;
	constexpr uint8_t kBase64Invalid   = 0x80;
	constexpr uint8_t kBase64NotSextet = 0xc0;

	struct Base64DecodeTable
	{
		constexpr Base64DecodeTable()
			: value{}
		{
			for (uint32_t ii = 0; ii < 256; ++ii)
			{
				value[ii] = kBase64Invalid;
			}

			for (uint32_t ii = 0; ii < 26; ++ii)
			{
				value['A' + ii] = uint8_t(ii);
				value['a' + ii] = uint8_t(26 + ii);
			}

			for (uint32_t ii = 0; ii < 10; ++ii)
			{
				value['0' + ii] = uint8_t(52 + ii);
			}

			value[uint8_t('+')]  = 62;
			value[uint8_t('/')]  = 63;
			value[uint8_t('=')]  = kBase64Pad;
			value[uint8_t(' ')]  = kBase64Space;
			value[uint8_t('\t')] = kBase64Space;
			value[uint8_t('\n')] = kBase64Space;
			value[uint8_t('\f')] = kBase64Space;
			value[uint8_t('\r')] = kBase64Space;
		}

		uint8_t value[256];
	};

	static constexpr Base64DecodeTable s_base64Decode;

	static constexpr char s_base64Encode[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

	Base64Reader::Base64Reader(ReaderI* _reader)
		: m_reader(_reader)
		, m_bits(0)
		, m_numBits(0)
		, m_numChars(0)
		, m_pos(0)
		, m_num(0)
		, m_end(false)
		, m_invalid(false)
	{
	}

	Base64Reader::~Base64Reader()
	{
	}

	int32_t Base64Reader::read(void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		uint8_t* dst      = (uint8_t*)_data;
		int32_t  size     = 0;
		uint32_t bits     = m_bits;
		uint32_t numBits  = m_numBits;
		uint32_t numChars = m_numChars;

		while (size < _size
		&&     !m_invalid)
		{
			if (m_pos == m_num)
			{
				if (m_end)
				{
					break;
				}

				Error err;
				m_num = uint32_t(max(m_reader->read(m_text, int32_t(kBase64ReaderChunk), &err), 0) );
				m_pos = 0;
				m_end = kBase64ReaderChunk != m_num;
				continue;
			}

			const uint8_t* text = (const uint8_t*)m_text;

			while (m_pos + 4 <= m_num
			&&     size + 3 <= _size)
			{
				const uint32_t aa = s_base64Decode.value[text[m_pos    ] ];
				const uint32_t bb = s_base64Decode.value[text[m_pos + 1] ];
				const uint32_t cc = s_base64Decode.value[text[m_pos + 2] ];
				const uint32_t dd = s_base64Decode.value[text[m_pos + 3] ];

				if (0 != ( (aa | bb | cc | dd) & kBase64NotSextet) )
				{
					break;
				}

				bits = (bits << 24) | (aa << 18) | (bb << 12) | (cc << 6) | dd;
				dst[size    ] = uint8_t(bits >> (numBits + 16) );
				dst[size + 1] = uint8_t(bits >> (numBits +  8) );
				dst[size + 2] = uint8_t(bits >>  numBits       );
				size     += 3;
				numChars += 4;
				m_pos    += 4;
			}

			if (m_pos == m_num
			||  size == _size)
			{
				continue;
			}

			const uint32_t value = s_base64Decode.value[text[m_pos++] ];

			if (0 == (value & kBase64NotSextet) )
			{
				bits     = (bits << 6) | value;
				numBits += 6;
				++numChars;

				if (8 <= numBits)
				{
					numBits -= 8;
					dst[size++] = uint8_t(bits >> numBits);
				}

				continue;
			}

			if (kBase64Space == value)
			{
				continue;
			}

			if (kBase64Pad == value)
			{
				m_end = true;
				m_pos = m_num;
				continue;
			}

			m_invalid = true;
		}

		m_bits     = bits;
		m_numBits  = numBits;
		m_numChars = numChars;

		if (size < _size)
		{
			if (m_invalid
			||  1 == (numChars & 3) )
			{
				m_invalid = true;
				BX_ERROR_SET(_err, kErrorBase64Invalid, "Base64Reader: invalid text.");
			}
			else
			{
				BX_ERROR_SET(_err, kErrorReaderWriterEof, "Base64Reader: EOF.");
			}
		}

		return size;
	}

	Base64Writer::Base64Writer(WriterI* _writer)
		: m_writer(_writer)
		, m_numHeld(0)
	{
	}

	Base64Writer::~Base64Writer()
	{
	}

	static void base64EncodeGroup(char* _text, uint32_t _aa, uint32_t _bb, uint32_t _cc)
	{
		const uint32_t bits = (_aa << 16) | (_bb << 8) | _cc;
		_text[0] = s_base64Encode[(bits >> 18) & 63];
		_text[1] = s_base64Encode[(bits >> 12) & 63];
		_text[2] = s_base64Encode[(bits >>  6) & 63];
		_text[3] = s_base64Encode[ bits        & 63];
	}

	int32_t Base64Writer::write(const void* _data, int32_t _size, Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		const uint8_t* src  = (const uint8_t*)_data;
		const uint32_t size = uint32_t(max(_size, 0) );

		if (m_numHeld + size < 3)
		{
			for (uint32_t ii = 0; ii < size; ++ii)
			{
				m_held[m_numHeld++] = src[ii];
			}

			return _size;
		}

		char     text[kBase64WriterChunk];
		uint32_t len   = 0;
		uint32_t pos   = 0;
		uint32_t start = 0;

		if (0 != m_numHeld)
		{
			const uint32_t aa = m_held[0];
			const uint32_t bb = 2 == m_numHeld ? m_held[1] : src[pos++];
			const uint32_t cc = src[pos++];
			base64EncodeGroup(text, aa, bb, cc);
			len       = 4;
			m_numHeld = 0;
		}

		for (;;)
		{
			while (pos + 3 <= size
			&&     len + 4 <= kBase64WriterChunk)
			{
				base64EncodeGroup(&text[len], src[pos], src[pos + 1], src[pos + 2]);
				len += 4;
				pos += 3;
			}

			if (0 == len)
			{
				break;
			}

			bx::write(m_writer, text, int32_t(len), _err);

			if (!_err->isOk() )
			{
				return int32_t(start);
			}

			len   = 0;
			start = pos;
		}

		for (; pos < size; ++pos)
		{
			m_held[m_numHeld++] = src[pos];
		}

		return _size;
	}

	int32_t Base64Writer::flush(Error* _err)
	{
		BX_ASSERT(NULL != _err, "Reader/Writer interface calling functions must handle errors.");

		if (0 == m_numHeld)
		{
			return 0;
		}

		char text[4];
		base64EncodeGroup(text, m_held[0], 2 == m_numHeld ? m_held[1] : 0, 0);
		text[3] = '=';

		if (1 == m_numHeld)
		{
			text[2] = '=';
		}

		m_numHeld = 0;
		return bx::write(m_writer, text, int32_t(sizeof(text) ), _err);
	}

} // namespace bx
