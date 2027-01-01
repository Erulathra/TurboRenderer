#pragma once

template <typename T, u32 capacity>
struct TStaticStack
{
	using Iterator = T*;

	u32 size;
	T data[capacity];

	TStaticStack() : size(0) { }
	void Init() { Clear(); }

	T& Push(const T& newElement)
	{
		check(size + 1 <= capacity);
		++size;

		data[size - 1] = newElement;

		return data[size - 1];
	}

	T& Push()
	{
		check(size + 1 <= capacity);
		++size;

		return data[size - 1];
	}

	void Pop()
	{
		check(size > 0);
		--size;
	}

	FORCEINLINE u32 Capacity() const { return capacity; }
	FORCEINLINE u64 ByteCapacity() const { return capacity * sizeof(T); }

	FORCEINLINE u32 Size() const { return size; }
	FORCEINLINE u32 ByteSize() const { return size * sizeof(T); }

	void SetSize(u32 newSize)
	{
		check(newSize <= capacity);
		size = newSize;
	}

	FORCEINLINE void Clear() { size = 0; }

	FORCEINLINE bool IsEmpty() const { return size == 0; }

	FORCEINLINE T& At(u32 index) {
		check(index < size);
		return data[index];
	}

	FORCEINLINE const T& At(u32 index) const {
		check(index < size);
		return data[index];
	}

	FORCEINLINE T& First() { check(size > 0); return (*this)[0]; }
	FORCEINLINE const T& First() const { check(size > 0); return (*this)[0]; }
	FORCEINLINE T& Top() { check(size > 0); return (*this)[size - 1]; }
	FORCEINLINE const T& Top() const { check(size > 0); return (*this)[size - 1]; }

	/* Operators */
	FORCEINLINE T& operator[](u32 index) { return At(index); }
	FORCEINLINE const T& operator[](u32 index) const { return At(index); }

	/* Iterators () */
	Iterator begin() { return data; }
	Iterator end() { return data + size; }
};
