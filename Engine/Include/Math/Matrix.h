#pragma once

#include "Math/Math.h"
#include "Math/Vector.h"

namespace Turbo
{
	template <typename T>
	struct TMat4
	{
		/* Data */
		TVec4<T> x;
		TVec4<T> y;
		TVec4<T> z;
		TVec4<T> w;

		/* ctors */
		explicit constexpr TMat4(T val)
			 : x(val, 0, 0, 0)
			 , y(0, val, 0, 0)
			 , z(0, 0, val, 0)
			 , w(0, 0, 0, val)
		{
		}

		constexpr TMat4()
			 : TMat4(1.f)
		{
		}

		constexpr TMat4(const TVec4<T>& inX, const TVec4<T>& inY, const TVec4<T>& inZ, const TVec4<T>& inW)
			 : x(inX)
			 , y(inY)
			 , z(inZ)
			 , w(inW)
		{
		}

		template <typename OtherT>
		constexpr explicit TMat4(const TMat4<OtherT>& rhs)
			 : x(rhs.x)
			 , y(rhs.y)
			 , z(rhs.z)
			 , w(rhs.w)
		{
		}

		/* Operators */
		constexpr TMat4& operator=(const TMat4& rhs)
		{
			this->x = rhs.x;
			this->y = rhs.y;
			this->z = rhs.z;
			this->w = rhs.w;

			return *this;
		}

		constexpr bool operator==(const TMat4& rhs) const { return x == rhs.x && y == rhs.y && z == rhs.z && w == rhs.w; }
		constexpr bool operator!=(const TMat4& rhs) const { return !(*this == rhs); }

		constexpr TMat4 operator-() const { return TMat4{-x, -y, -z, -w}; }

		constexpr TMat4 operator-(const TMat4& rhs) const { return TMat4{x - rhs.x, y - rhs.y, z - rhs.z, w - rhs.w}; }
		constexpr void operator-=(const TMat4& rhs) { *this = *this - rhs; }

		constexpr TMat4 operator+(const TMat4& rhs) const { return TMat4{x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w}; }
		constexpr void operator+=(const TMat4& rhs) { *this = *this + rhs; }

		constexpr TMat4 operator*(const TMat4& rhs) const
		{
			TMat4 result = TMat4(0);
			for (u32 i = 0; i < 4; ++i)
			{
				for (u32 j = 0; j < 4; ++j)
				{
					for (u32 k = 0; k < 4; ++k)
					{
						result[i][j] += (*this)[i][k] * rhs[k][j];
					}
				}
			}

			return result;
		}
		constexpr void operator*=(const TMat4& rhs) { *this = *this * rhs; }

		constexpr TMat4 operator*(T rhs) const { return TMat4{x * rhs, y * rhs, z * rhs, w * rhs}; }
		constexpr void operator*=(T rhs) { *this = *this * rhs; }

		constexpr TMat4 operator/(T rhs) const { return TMat4{x / rhs, y / rhs, z / rhs, w / rhs}; }
		constexpr void operator/=(T rhs) { *this = *this / rhs; }

		constexpr const TVec4<T>& operator[](u32 index) const
		{
			if (std::is_constant_evaluated())
			{
				switch (index)
				{
				case 0: return x;
				case 1: return y;
				case 2: return z;
				case 3: return w;
				invalidDefaultCase;
				}
			}
			else 
			{
				check(index < 4);
				return (&x)[index];
			}
		}
		constexpr TVec4<T>& operator[](u32 index) 
		{
			if (std::is_constant_evaluated())
			{
				switch (index)
				{
				case 0: return x;
				case 1: return y;
				case 2: return z;
				case 3: return w;
				invalidDefaultCase;
				}
			}
			else 
			{
				check(index < 4);
				return (&x)[index];
			}
		}

		/* Static functions */
		constexpr TVec4<T> TransformVector(const TVec4<T>& vector) const
		{
			TVec4<T> result = {};
			for (u32 i = 0; i < 4; ++i)
			{
				result[i] = TVec4<T>::Dot(vector, (*this)[i]);
			}

			return result;
		}

		constexpr TVec3<T> TransformVector(const TVec3<T>& vector) const
		{
			return TVec3<T>(TransformVector(TVec4<T>(vector, 0.f)));
		}

		constexpr TVec3<T> TransformPosition(const TVec3<T>& vector) const
		{
			return TVec3<T>(TransformVector(TVec4<T>(vector, 1.f)));
		}

		constexpr TMat4 Transpose() const
		{
			TMat4 result;
			const TMat4& self = *this;

			for (u32 i = 0; i < 4; ++i)
			{
				for (u32 j = 0; j < 4; ++j)
				{
					result[i][j] = self[j][i];
				}
			}
			return result;
		}

		constexpr T Det() const
		{
			const TMat4& self = *this;
			T s0 = self[0][0] * self[1][1] - self[1][0] * self[0][1];
			T s1 = self[0][0] * self[1][2] - self[1][0] * self[0][2];
			T s2 = self[0][0] * self[1][3] - self[1][0] * self[0][3];
			T s3 = self[0][1] * self[1][2] - self[1][1] * self[0][2];
			T s4 = self[0][1] * self[1][3] - self[1][1] * self[0][3];
			T s5 = self[0][2] * self[1][3] - self[1][2] * self[0][3];

			T c5 = self[2][2] * self[3][3] - self[3][2] * self[2][3];
			T c4 = self[2][1] * self[3][3] - self[3][1] * self[2][3];
			T c3 = self[2][1] * self[3][2] - self[3][1] * self[2][2];
			T c2 = self[2][0] * self[3][3] - self[3][0] * self[2][3];
			T c1 = self[2][0] * self[3][2] - self[3][0] * self[2][2];
			T c0 = self[2][0] * self[3][1] - self[3][0] * self[2][1];

			return s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;
		}

		constexpr TMat4 Inverse() const
		{
			TMat4 result = {};

			const TMat4& self = *this;

			T s0 = self[0][0] * self[1][1] - self[1][0] * self[0][1];
			T s1 = self[0][0] * self[1][2] - self[1][0] * self[0][2];
			T s2 = self[0][0] * self[1][3] - self[1][0] * self[0][3];
			T s3 = self[0][1] * self[1][2] - self[1][1] * self[0][2];
			T s4 = self[0][1] * self[1][3] - self[1][1] * self[0][3];
			T s5 = self[0][2] * self[1][3] - self[1][2] * self[0][3];

			T c5 = self[2][2] * self[3][3] - self[3][2] * self[2][3];
			T c4 = self[2][1] * self[3][3] - self[3][1] * self[2][3];
			T c3 = self[2][1] * self[3][2] - self[3][1] * self[2][2];
			T c2 = self[2][0] * self[3][3] - self[3][0] * self[2][3];
			T c1 = self[2][0] * self[3][2] - self[3][0] * self[2][2];
			T c0 = self[2][0] * self[3][1] - self[3][0] * self[2][1];

			T det = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;

			if (Abs(det) > VERY_SMALL_NUMBER) 
			{
				T invDet = (T)1 / det;

				result[0][0] = ( self[1][1] * c5 - self[1][2] * c4 + self[1][3] * c3) * invDet;
				result[0][1] = (-self[0][1] * c5 + self[0][2] * c4 - self[0][3] * c3) * invDet;
				result[0][2] = ( self[3][1] * s5 - self[3][2] * s4 + self[3][3] * s3) * invDet;
				result[0][3] = (-self[2][1] * s5 + self[2][2] * s4 - self[2][3] * s3) * invDet;

				result[1][0] = (-self[1][0] * c5 + self[1][2] * c2 - self[1][3] * c1) * invDet;
				result[1][1] = ( self[0][0] * c5 - self[0][2] * c2 + self[0][3] * c1) * invDet;
				result[1][2] = (-self[3][0] * s5 + self[3][2] * s2 - self[3][3] * s1) * invDet;
				result[1][3] = ( self[2][0] * s5 - self[2][2] * s2 + self[2][3] * s1) * invDet;

				result[2][0] = ( self[1][0] * c4 - self[1][1] * c2 + self[1][3] * c0) * invDet;
				result[2][1] = (-self[0][0] * c4 + self[0][1] * c2 - self[0][3] * c0) * invDet;
				result[2][2] = ( self[3][0] * s4 - self[3][1] * s2 + self[3][3] * s0) * invDet;
				result[2][3] = (-self[2][0] * s4 + self[2][1] * s2 - self[2][3] * s0) * invDet;

				result[3][0] = (-self[1][0] * c3 + self[1][1] * c1 - self[1][2] * c0) * invDet;
				result[3][1] = ( self[0][0] * c3 - self[0][1] * c1 + self[0][2] * c0) * invDet;
				result[3][2] = (-self[3][0] * s3 + self[3][1] * s1 - self[3][2] * s0) * invDet;
				result[3][3] = ( self[2][0] * s3 - self[2][1] * s1 + self[2][2] * s0) * invDet;
			}

			return result;
		}
	};

	/* Additional operators */
	template <typename T>
	constexpr TMat4<T> operator/(T lhs, const TMat4<T>& rhs)
	{
		return TMat4{lhs / rhs.x, lhs / rhs.y, lhs / rhs.z, lhs / rhs.w};
	}
	template <typename T>
	constexpr TMat4<T> operator*(T lhs, const TMat4<T>& rhs)
	{
		return TMat4{lhs * rhs.x, lhs * rhs.y, lhs * rhs.z, lhs * rhs.w};
	}

	/* Typedefs */

	using Mat4 = TMat4<float>;
	using DMat4 = TMat4<double>;
} // namespace Turbo
