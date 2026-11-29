#pragma once

namespace Turbo
{
	struct Handle
	{
		/* TypeDefs */
		using ValueType = u64;
		using IndexType = u32;
		using GenType = u32;

		/* Constants */
		constexpr static ValueType indexMask = 0xFFFFFFFF;
		constexpr static ValueType genMask = 0xFFFFFFFF;
		constexpr static ValueType indexMaskBits = 32;
		constexpr static ValueType nilIndex = 0;

		FORCEINLINE constexpr static Handle Nil() { return Handle(nilIndex); };

		/* Data */
		ValueType mIndexAndGen = 0;

		/* Api */
		FORCEINLINE IndexType GetIndex() const { return mIndexAndGen & indexMask; }
		FORCEINLINE GenType GetGen() const { return (mIndexAndGen >> indexMaskBits) & genMask; }
		FORCEINLINE operator bool() const { return GetIndex() != nilIndex; }
		FORCEINLINE bool operator==(const Handle& rhs) const { return mIndexAndGen == rhs.mIndexAndGen; }

		FORCEINLINE static ValueType CreateValue(ValueType index, ValueType gen)
		{
			check(index <= indexMask && gen <= genMask);
			return (gen << indexMaskBits) | index;
		}
	};

	/* THandle is used to improve type safety */
	template <typename T>
	struct THandle final : public Handle
	{
		FORCEINLINE static THandle<T> Create(u32 index, u32 gen) { return {CreateValue(index, gen)}; }
		FORCEINLINE static THandle<T> Nil() { return THandle<T>(); }
	};
} // namespace Turbo
