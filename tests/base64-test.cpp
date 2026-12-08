/*
 * Copyright 2010-2026 Branimir Karadzic. All rights reserved.
 * License: https://github.com/bkaradzic/bx/blob/master/LICENSE
 */

#include "test.h"
#include <bx/base64.h>
#include <bx/string.h>

namespace
{
	constexpr uint32_t kMaxBytes = 3*bx::kBase64ReaderChunk + 100;

	struct Vector
	{
		const char* bytes;
		const char* text;
	};

	constexpr Vector kVectors[] =
	{
		{ "",       ""         },
		{ "f",      "Zg=="     },
		{ "fo",     "Zm8="     },
		{ "foo",    "Zm9v"     },
		{ "foob",   "Zm9vYg==" },
		{ "fooba",  "Zm9vYmE=" },
		{ "foobar", "Zm9vYmFy" },
	};

	int32_t encode(char* _text, int32_t _capacity, const uint8_t* _data, int32_t _size, int32_t _piece)
	{
		bx::StaticMemoryBlockWriter memory(_text, uint32_t(_capacity) );
		bx::Base64Writer writer(&memory);
		bx::Error err;

		for (int32_t pos = 0; pos < _size; pos += _piece)
		{
			const int32_t num = bx::min(_piece, _size - pos);
			REQUIRE(num == writer.write(&_data[pos], num, &err) );
		}

		writer.flush(&err);
		REQUIRE(err.isOk() );

		return int32_t(memory.seek(0, bx::Whence::Current) );
	}

	int32_t decode(uint8_t* _data, int32_t _capacity, const char* _text, int32_t _length, int32_t _piece, bx::Error* _err)
	{
		bx::MemoryReader memory(_text, uint32_t(_length) );
		bx::Base64Reader reader(&memory);

		int32_t size = 0;
		while (_err->isOk() )
		{
			const int32_t num = bx::min(_piece, _capacity - size);
			if (0 == num)
			{
				break;
			}

			size += reader.read(&_data[size], num, _err);
		}

		return size;
	}

	int32_t decode(uint8_t* _data, int32_t _capacity, const char* _text, bx::Error* _err)
	{
		return decode(_data, _capacity, _text, bx::strLen(_text), _capacity, _err);
	}

} // namespace

TEST_CASE("Base64: RFC 4648's test vectors encode and decode", "[base64]")
{
	for (const Vector& vector : kVectors)
	{
		const int32_t numBytes = bx::strLen(vector.bytes);
		const int32_t length   = bx::strLen(vector.text);

		char text[16];
		CHECK(length == encode(text, sizeof(text), (const uint8_t*)vector.bytes, numBytes, 1) );
		CHECK(0 == bx::memCmp(text, vector.text, length) );

		uint8_t bytes[16];
		bx::Error err;
		CHECK(numBytes == decode(bytes, sizeof(bytes), vector.text, &err) );
		CHECK(err == bx::kErrorReaderWriterEof);
		CHECK(0 == bx::memCmp(bytes, vector.bytes, numBytes) );
	}
}

TEST_CASE("Base64: every size round trips, written and read in pieces", "[base64]")
{
	uint8_t data[kMaxBytes];
	for (uint32_t ii = 0; ii < kMaxBytes; ++ii)
	{
		data[ii] = uint8_t(ii*131 + (ii >> 3)*7);
	}

	constexpr int32_t kPieces[] = { 1, 2, 5, 256, int32_t(kMaxBytes) };

	static char    text[(kMaxBytes + 2)/3*4];
	static uint8_t bytes[kMaxBytes + 8];

	for (int32_t size = 0; size <= int32_t(kMaxBytes); size += 1 + size/16)
	{
		for (int32_t piece : kPieces)
		{
			const int32_t length = encode(text, sizeof(text), data, size, piece);
			REQUIRE((size + 2)/3*4 == length);

			bx::Error err;
			const int32_t num = decode(bytes, sizeof(bytes), text, length, piece, &err);
			REQUIRE(size == num);
			CHECK(err == bx::kErrorReaderWriterEof);
			CHECK(0 == bx::memCmp(bytes, data, size) );
		}
	}
}

TEST_CASE("Base64Reader: whitespace is skipped, padding may be left out, nothing after it is read", "[base64]")
{
	uint8_t bytes[16];

	bx::Error err;
	CHECK(5 == decode(bytes, sizeof(bytes), " Zm9v\r\n\tYmE", &err) );
	CHECK(err == bx::kErrorReaderWriterEof);
	CHECK(0 == bx::memCmp(bytes, "fooba", 5) );

	err.reset();
	CHECK(1 == decode(bytes, sizeof(bytes), "Z g = = Zm9v", &err) );
	CHECK(err == bx::kErrorReaderWriterEof);
	CHECK('f' == bytes[0]);
}

TEST_CASE("Base64Reader: a character outside of the alphabet, or one alone in its group, is invalid", "[base64]")
{
	uint8_t bytes[16];

	bx::Error err;
	CHECK(3 == decode(bytes, sizeof(bytes), "Zm9v*mFy", &err) );
	CHECK(err == bx::kErrorBase64Invalid);

	err.reset();
	CHECK(3 == decode(bytes, sizeof(bytes), "Zm9vY", &err) );
	CHECK(err == bx::kErrorBase64Invalid);

	err.reset();
	CHECK(0 == decode(bytes, sizeof(bytes), "Z=", &err) );
	CHECK(err == bx::kErrorBase64Invalid);

	err.reset();
	CHECK(1 == decode(bytes, sizeof(bytes), "Zm-_", &err) );
	CHECK(err == bx::kErrorBase64Invalid);
}
