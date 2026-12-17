#pragma once

#include "DataStructures/Arena.h"
#include "DataStructures/Array.h"
#include "DataStructures/Hash.h"

#define SV_FMT "%.*s"
#define SV_ARG(sv) static_cast<i32>((sv).size), (sv).data
#define stringLen(LiteralString) arrayLen(LiteralString)
#define LiteralStringView(LiteralString) StringView{.data = (LiteralString), .size = stringLen(LiteralString) - 1}

#define MakeStringBuilder(NAME, SIZE) StringBuilder NAME; u8 _##NAME##Data[(SIZE)]; NAME.Init(_##NAME##Data, (SIZE))

namespace Turbo
{
	struct StringView
	{
		/* data */
		const char* data = nullptr;
		u64 size = 0;

		/* Creation methods */
		FORCEINLINE static StringView Create(CString string) { return {.data = string, .size = strlen(string)}; }

		/* API */
		void ChopRight(u64 numCharacters)
		{
			check(size >= numCharacters);
			size -= numCharacters;
		}

		void ChopLeft(u64 numCharacters)
		{
			check(size >= numCharacters);
			data += numCharacters;
			size -= numCharacters;
		}

		template<typename Func>
		StringView ChopByPredicate(Func&& predicate)
		{
			u64 i = 0;
			while (i < size && Invoke(predicate, data[i]) == false)
			{
				++i;
			}

			StringView result = *this;
			if (i < size)
			{
				result.size = i;
				ChopLeft(i);

				return result;
			}

			ChopLeft(size);
			return result;
		}

		StringView ChopByDelimiter(char delimiter)
		{
			return ChopByPredicate(
				[delimiter](char c)
				{
					return c == delimiter;
				}
			);
		}

		void TrimNul()
		{
			if (size > 0 && data[size - 1] == 0)
			{
				ChopRight(1);
			}
		}

		ByteView ToByteView() const
		{
			return {(u8*)data, size};
		}

		static bool Compare(const StringView& lhs, const StringView& rhs)
		{
			return lhs.size == rhs.size && (lhs.size == 0 || strncmp(lhs.data, rhs.data, lhs.size) == 0);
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
			check(size + src.size <= capacity);

			Memcpy(&data[size], src.data, src.size);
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
				.data = data + offset,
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
