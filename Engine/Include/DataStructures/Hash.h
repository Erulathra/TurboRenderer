#pragma once

namespace Turbo
{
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
}
