#pragma once

namespace Turbo
{
	FORCEINLINE constexpr u64 HashCombine(u64 lhs, u64 rhs)
	{
		// SOURCE: https://stackoverflow.com/questions/5889238/why-is-xor-the-default-way-to-combine-hashes
		lhs ^= rhs + 0x9E3779B9 + (lhs << 6) + (lhs >> 2);
		return lhs;
	}

	inline u64 FNVHash(ConstByteView byteView)
	{
		// SOURCE: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
		u64 h = 0xcbf29ce484222325ul;
		for (u8 byte : byteView)
		{
			h ^= byte;
			h *= 0x00000100000001b3;
		}
		return h;
	}

	template <typename T>
	u64 Hash(const T& value) { static_assert(false, "You need to provide Turbo::Hash specialization"); }

	template <>
	FORCEINLINE u64 Hash(const u64& x)
	{
		u64 res = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ul;
		res = (res ^ (res >> 27)) * 0x94d049bb133111ebul;
		res = res ^ (res >> 31);

		return res;
	}

	template <>
	FORCEINLINE u64 Hash(const u32& x) { return Hash<u64>(x); }

	template <>
	FORCEINLINE u64 Hash(const i32& x) { return Hash<u64>((u64)x); }

	template <>
	FORCEINLINE u64 Hash(const i64& x) { return Hash<u64>((u64)x); }

	template <typename E> requires std::is_enum_v<E>
	FORCEINLINE u64 Hash(const E& x) { return Hash<u64>((u64)x); }
}
