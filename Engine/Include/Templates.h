#pragma once

#include <utility>
#include <type_traits>

namespace Turbo
{
	// Common concepts
	template <typename T>
	concept IntT = std::is_integral_v<T>;

	template <typename T>
	concept UIntT = std::is_integral_v<T> && std::is_unsigned_v<T>;

	template <typename T>
	concept Scalar = std::is_scalar_v<T>;

	template <typename T>
	concept FltT = std::is_floating_point_v<T>;

	// Templates
	template <typename Function, typename... TArgs>
	constexpr auto Invoke(Function&& function, TArgs&&... args) -> decltype(((Function&&)function)((TArgs&&)args...))
	{
		return ((Function&&)function)((TArgs&&)args...);
	}

	template <typename DstT, typename SrcT>
	constexpr bool InTypeRange(SrcT a)
	{
		return std::in_range<DstT>(a);
	}
}
