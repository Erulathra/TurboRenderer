#pragma once

#include <string.h>

namespace Turbo
{
	template<typename T>
	struct TArrayView
	{
		/* Data */
		T* data = nullptr;
		u64 size = 0;

		/* Ctors */
		TArrayView() : data(nullptr), size(0) {}
		TArrayView(T* inStart, u64 inSize) : data(inStart), size(inSize) {}
		TArrayView(T* inStart, T* inEnd) : data(inStart), size(u64((iPtr)inEnd - (iPtr)inStart)) { check(inStart < inEnd); }

		/* range-based-for requiments */
		FORCEINLINE T* begin() { return data; }
		FORCEINLINE T* end() { return data + size; }
	};

	using ByteView = TArrayView<u8>;
	using ConstByteView = TArrayView<const u8>;

	FORCEINLINE ByteView MakeByteView(LiteralString literalString)
	{
		return {(u8*)literalString, strlen(literalString)};
	}

	FORCEINLINE ByteView MakeByteView(void* data, u64 size)
	{
		return {(u8*)data, size};
	}

	FORCEINLINE ConstByteView MakeConstByteView(const void* data, u64 size)
	{
		return {(u8*)data, size};
	}

	template<typename T>
	FORCEINLINE ByteView MakeByteView(T* data)
	{
		return {(u8*)data, sizeof(T)};
	}

	template<typename T>
	FORCEINLINE ByteView MakeByteArrayView(T* data, u64 size)
	{
		return {(u8*)data, sizeof(T) * size};
	}

	struct ByteReader
	{
		ByteView byteView;
		u64 pointer;

		ByteReader(ByteView inByteView)
			 : byteView(inByteView)
			 , pointer(0)
		{
		}

		FORCEINLINE const ConstByteView Read(u64 size)
		{
			ConstByteView result = {};
			if (pointer + size <= byteView.size)
			{
				result.data = byteView.data + pointer;
				result.size = size;

				pointer += size;
			}

			return result;
		}
		FORCEINLINE const ConstByteView ReadChecked(u64 size)
		{
			check(pointer + size <= byteView.size);

			ConstByteView result = {};
			result.data = byteView.data + pointer;
			result.size = size;

			pointer += size;
			return result;
		}

		template<typename T>
		FORCEINLINE const T* Read() { return (T*)Read(sizeof(T)).data; }
		template<typename T>
		FORCEINLINE const T* ReadChecked() { return (T*)ReadChecked(sizeof(T)).data; }
	};
}
