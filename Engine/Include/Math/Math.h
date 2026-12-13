#pragma once

#include <math.h>

#include "DataStructures/Array.h"

namespace Turbo
{
	// ##################################################################################
	//                                     Basic math
	// ##################################################################################

	template <typename T>
	FORCEINLINE constexpr T Max(T a, T b)
	{
		return a > b ? a : b;
	}

	template <typename T>
	FORCEINLINE constexpr T Min(T a, T b)
	{
		return a < b ? a : b;
	}

	template <typename T>
	FORCEINLINE constexpr T Floor(T x)
	{
		return floor(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Ceil(T x)
	{
		return ceil(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Round(T x)
	{
		return round(x);
	}

	template <typename T>
	FORCEINLINE constexpr void Swap(T& a, T& b)
	{
		T temp = a;
		a = b;
		b = temp;
	}

	template <typename T>
	FORCEINLINE constexpr T Sqrt(T x)
	{
		return sqrt(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Abs(T x)
	{
		return abs(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Sin(T x)
	{
		return sin(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Cos(T x)
	{
		return cos(x);
	}

	template <typename T>
	FORCEINLINE constexpr T Tan(T x)
	{
		return tan(x);
	}

	template <typename T>
	FORCEINLINE void SinCos(T x, T& outSin, T& outCos)
	{
		// Use sin and cos
		sincos(x, &outSin, &outCos);
	}

	template<>
	inline void SinCos<fp32>(fp32 x, fp32& outSin, fp32& outCos)
	{
		sincosf(x, &outSin, &outCos);
	}

	template<typename T>
	FORCEINLINE constexpr T DegToRad(T deg)
	{
		return deg * (T)TE_DEG_TO_RAD;
	}

	template<typename T>
	FORCEINLINE constexpr T RadToDeg(T deg)
	{
		return deg * (T)TE_RAD_TO_DEG;
	}

	template<typename T>
	FORCEINLINE constexpr bool IsNearZero(T value, T epsilon = SMALL_NUMBER)
	{
		return Abs(value) < epsilon;
	}

	template<UIntT T>
	FORCEINLINE constexpr bool IsPowerOfTwo(T value)
	{
		return value && !(value & (value - (T)1));
	}

	// ##################################################################################
	//                                 Integer Truncation
	// ##################################################################################

	template<IntT Dst, IntT Src>
	FORCEINLINE Dst IntCast(Src src)
	{
		check(InTypeRange<Dst>(src));
		return (Dst)src;
	}

	// ##################################################################################
	//                                   Hash functions
	// ##################################################################################

	inline u64 FNVHash(ByteView byteView)
	{
		// SOURCE: https://en.wikipedia.org/wiki/Fowler%E2%80%93Noll%E2%80%93Vo_hash_function
		u64 h = 0xcbf29ce484222325ul;
		for (u8 byte : byteView)
		{
			h ^= byte;
			h *= 16777619;
		}
		return h;
	}
} // namespace Turbo
