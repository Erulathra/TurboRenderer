#pragma once

#include "DataStructures/Arena.h"
#include "DataStructures/Array.h"
#include "DataStructures/Hash.h"

#define SV_FMT "%.*s"
#define SV_ARG(sv) static_cast<i32>((sv).size), (sv).start
#define stringLen(LiteralString) arrayLen(LiteralString)
#define LiteralStringView(LiteralString) StringView{.start = (LiteralString), .size = stringLen(LiteralString) - 1}

#define MakeStringBuilder(NAME, SIZE) StringBuilder NAME; u8 _##NAME##Data[(SIZE)]; NAME.Init(_##NAME##Data, (SIZE))

namespace Turbo
{
	struct StringView
	{
		/* data */
		const char* start = nullptr;
		u64 size = 0;

		/* Creation methods */
		FORCEINLINE static StringView Create(CString string) { return {.start = string, .size = strlen(string)}; }

		/* API */
		StringView ChopRight(u64 numCharacters)
		{
			check(size >= numCharacters);
			return {start, size - numCharacters};
		}

		StringView ChopLeft(u64 numCharacters)
		{
			check(size >= numCharacters);
			return {start + numCharacters, size - numCharacters};
		}

		StringView TrimNul()
		{
			if (size > 0 && start[size - 1] == 0)
			{
				return ChopRight(1);
			}

			return {start, size};
		}

		ByteView ToByteView() const
		{
			return {(u8*)start, size};
		}

		static bool Compare(const StringView& lhs, const StringView& rhs)
		{
			return lhs.size == rhs.size && (lhs.size == 0 || strncmp(lhs.start, rhs.start, lhs.size) == 0);
		}
	};

	struct StringBuilder
	{
		/* data */
		char* data = nullptr;
		u64 size = 0;
		u64 capacity = 0;

		/* API */
		void Init(void* inData, u64 inSize)
		{
			data = (char*)inData;
			size = 0;
			capacity = inSize;
		};
		
		void Init(Arena& arena, u64 inSize)
		{
			Init(arena.Allocate(inSize), inSize);
		};

		static StringBuilder Create(void* inData, u64 inSize)
		{
			StringBuilder result = {};
			result.Init(inData, inSize);
			return result;
		}

		char* Top() { return data + size; }

		void ChopRight(u64 numCharacters)
		{
			check(size >= numCharacters);
			size = size - numCharacters;
		}

		void AppendString(StringView src)
		{
			check(size + src.size < capacity);

			Memcpy(&data[size], src.start, src.size);
			size += src.size;
		}

		void AppendString(CString str)
		{
			AppendString(StringView::Create(str));
		}

		void AppendChar(char character)
		{
			check(size + 1 < capacity);
			*(data + size) = character;
			size += 1;
		}

		void AppendNul()
		{
			AppendChar(0);
		}

		/* Remember, builder still owns the memory. */
		StringView Build(u64 offset = 0)
		{
			check(offset <= size);
			return StringView{
				.start = data + offset,
				.size = size - offset,
			};
		}

		CString CStr(u64 offset = 0)
		{
			check(offset <= size && size > 0 && data[size - 1] == 0);
			return data + offset;
		}
	};

	struct Name
	{
		const char* stringLookUp = nullptr;
		u64 id = 0;

		Name() = delete;
		Name(CString cstr);

		bool operator==(const Name& rhs) const { return id == rhs.id; }
		bool operator!=(const Name& rhs) const { return !(*this == rhs); }

		static Name None();
	};

	namespace String
	{
		void* InitNameDB(Arena& arena);
		void* InitNameDB(void* nameDB);
	}

	template <>
	FORCEINLINE u64 Hash(const StringView& sv) { return FNVHash(sv.ToByteView()); }

	template <>
	FORCEINLINE u64 Hash(const Name& name) { return Hash<u64>(name.id); }

} // namespace Turbo
