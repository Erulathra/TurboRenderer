#pragma once

#include <ctype.h>
#include <string.h>

#include "DataStructures/Arena.h"
#include "DataStructures/Array.h"
#include "DataStructures/Hash.h"

#define SV_FMT "%.*s"
#define SV_ARG(sv) static_cast<i32>((sv).size), (sv).data
#define stringLen(LiteralString) arrayLen(LiteralString)
#define LiteralStringView(LiteralString) StringView{.data = (LiteralString), .size = stringLen(LiteralString) - 1}

#define MakeInlineStringBuilder(NAME, SIZE) StringBuilder NAME; u8 _##NAME##Data[(SIZE)]; NAME.Init(_##NAME##Data, (SIZE))

namespace Turbo
{
	struct StringView;

	// ##################################################################################
	//                                       String
	// ##################################################################################

	namespace String
	{
		void* InitNameDB(Arena& arena);
		void* InitNameDB(void* nameDB);

		FORCEINLINE bool IsWhiteSpace(char c) { return isspace((unsigned char) c); }
		FORCEINLINE bool IsDigit(char c) { return isdigit((unsigned char) c); }
		FORCEINLINE i32 Compare(CString lhs, CString rhs, u64 size) { return strncmp(lhs, rhs, size); }
		FORCEINLINE u64 Strlen(CString str) { return strlen(str); }

		bool StrToUint(CString str, u64 size, u64& outInt);
		bool StrToInt(CString str, u64 size, i64& outInt);
		bool StrToFloat(CString str, u64 size, fp32& outFloat);

		FORCEINLINE i32 VPrintf(char* buf, u64 bufSize, CString fmt, va_list& args)
		{
			return vsnprintf(buf, bufSize, fmt, args);
		}

		TURBO_ATTRIBUTE_PRINTF(3, 4)
		inline i32 Printf(char* buf, u64 bufSize, CString fmt, ...)
		{
			va_list args;
			va_start(args, fmt);
			u64 finalSize = VPrintf(buf, bufSize, fmt, args);
			va_end(args);

			return finalSize;
		}
	}

	// ##################################################################################
	//                                  StringView
	// ##################################################################################

	struct StringView
	{
		/* data */
		const char* data = nullptr;
		u64 size = 0;

		/* Creation methods */
		FORCEINLINE static StringView Create(CString string) { return {.data = string, .size = strlen(string)}; }

		/* Operators */
		bool operator==(const StringView& rhs) const
		{
			return size == rhs.size && String::Compare(data, rhs.data, size) == 0;
		}
		bool operator!=(const StringView& rhs) const { return !(*this == rhs); }

		bool operator==(CString rhs) const
		{
			const u64 rhsSize = String::Strlen(rhs);
			return size == rhsSize && String::Compare(data, rhs, size) == 0;
		}
		bool operator!=(CString rhs) const { return !(*this == rhs); }

		char operator[](u64 idx) const 
		{
			check(idx < size);
			return data[idx];
		}

		/* API */
		FORCEINLINE bool IsEmpty() const { return size == 0; }

		void ChopRight(u64 numCharacters)
		{
			check(size >= numCharacters);
			size -= numCharacters;
		}

		void ChopLeft(u64 numCharacters)
		{
			check(size >= numCharacters);
			size -= numCharacters;
			data += numCharacters;
		}

		template<typename Func>
		StringView ChopLeftByPredicate(Func&& predicate)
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
				ChopLeft(i + 1);

				return result;
			}

			ChopLeft(size);
			return result;
		}

		template<typename Func>
		StringView ChopRightByPredicate(Func&& predicate)
		{
			i64 i = size - 1;
			while (i >= 0 && Invoke(predicate, data[i]) == false)
			{
				--i;
			}

			StringView result = *this;
			if (i >= 0)
			{
				result.data = data + i + 1;
				result.size = size - i - 1;
				ChopRight(size - i);

				return result;
			}

			ChopRight(size);
			return result;
		}

		StringView ChopLeftByDelimiter(char delimiter)
		{
			return ChopLeftByPredicate(
				[delimiter](char c)
				{
					return c == delimiter;
				}
			);
		}

		StringView ChopLeftByWhiteSpace()
		{
			return ChopLeftByPredicate(String::IsWhiteSpace);
		}

		StringView ChopRightByDelimiter(char delimiter)
		{
			return ChopRightByPredicate(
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

		ConstByteView ToByteView() const
		{
			return MakeConstByteView(data, size);
		}

		static bool Compare(const StringView& lhs, const StringView& rhs)
		{
			return lhs.size == rhs.size && (lhs.size == 0 || strncmp(lhs.data, rhs.data, lhs.size) == 0);
		}
	};

	namespace String 
	{
		FORCEINLINE bool StrToUint(const StringView& sv, u64& outInt) { return StrToUint(sv.data, sv.size, outInt); }
		FORCEINLINE bool StrToInt(const StringView& sv, i64& outInt) { return StrToInt(sv.data, sv.size, outInt); }
		FORCEINLINE bool StrToFloat(const StringView& sv, fp32& outFloat) { return StrToFloat(sv.data, sv.size, outFloat); };
	}

	namespace FilePath
	{
		FORCEINLINE StringView GetFileName(StringView filePath, bool chopExtension = true) 
		{
			if (chopExtension)
			{
				StringView extension = filePath.ChopRightByDelimiter('.');
				if (filePath.IsEmpty())
				{
					filePath = extension;
				}
			}
			return filePath.ChopRightByDelimiter('/'); 
		}
	}

	// ##################################################################################
	//                                  StringBuilder
	// ##################################################################################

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

		char* Top() const { return data + size; }

		void Clear() { size = 0; }

		void ChopRight(u64 numCharacters)
		{
			check(size >= numCharacters);
			size = size - numCharacters;
		}

		u64 AppendString(StringView src)
		{
			check(size + src.size <= capacity);

			Memcpy(&data[size], src.data, src.size);
			size += src.size;

			return src.size;
		}

		u64 AppendString(CString str)
		{
			return AppendString(StringView::Create(str));
		}

		TURBO_ATTRIBUTE_PRINTF(2, 3)
		u64 AppendStringf(LiteralString fmt, ...)
		{
			char* startPtr = data + size;

			va_list args;
			va_start(args, fmt);
			const u64 appendedSize = String::VPrintf(startPtr, capacity - size, fmt, args);
			check(appendedSize >= 0);
			va_end(args);

			size += appendedSize;
			return appendedSize;
		}

		void AppendChar(char character)
		{
			check(size + 1 <= capacity);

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

	namespace String 
	{
		template<typename TEnum, typename TFunc>
		void EnumFlagsToString(StringBuilder& builder, TEnum flags, const TFunc&& enumToString)
		{
			static_assert(sizeof(TEnum) <= sizeof(u32), "For now this method only support < u32 bit flags");

			if ((u32)flags == 0)
			{
				builder.AppendString("None");
				return;
			}

			while ((u32)flags != 0) 
			{
				const u32 modIndex = CountTrailingZeros((u32)flags);
				const u32 flag = (1 << modIndex);
				flags &= (TEnum)~flag;

				builder.AppendString(Invoke(enumToString, ((TEnum)flag)));
				builder.AppendChar('|');
			}

			// Chop trailing "|"
			builder.ChopRight(1);
		}
	}

	struct Name
	{
		const char* stringLookUp = nullptr;
		u64 id = 0;

		Name() = delete;
		Name(CString cstr);
		Name(StringView sv);

		bool operator==(const Name& rhs) const { return id == rhs.id; }
		bool operator!=(const Name& rhs) const { return !(*this == rhs); }

		static Name None();
	};

	template <>
	FORCEINLINE u64 Hash(const StringView& sv) { return FNVHash(sv.ToByteView()); }

	template <>
	FORCEINLINE u64 Hash(const Name& name) { return Hash<u64>(name.id); }

} // namespace Turbo
