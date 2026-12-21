#pragma once

#include "Math/Math.h"
#include "Math/Vector.h"
#include "Math/Quaternion.h"

namespace Turbo
{
	template <typename T>
	struct alignas(16) TMat4
	{
		/* Data */
		TVec4<T> x;
		TVec4<T> y;
		TVec4<T> z;
		TVec4<T> w;

		/* ctors */
		explicit constexpr TMat4(T val)
			 : x(val, 0, 0, 0) , y(0, val, 0, 0) , z(0, 0, val, 0) , w(0, 0, 0, val)
		{
		}

		constexpr TMat4()
			 : TMat4(1.f)
		{
		}

		constexpr TMat4(const TVec4<T>& inX, const TVec4<T>& inY, const TVec4<T>& inZ, const TVec4<T>& inW)
			 : x(inX) , y(inY) , z(inZ) , w(inW)
		{
		}

		template <typename OtherT>
		constexpr explicit TMat4(const TMat4<OtherT>& rhs)
			 : x(rhs.x) , y(rhs.y) , z(rhs.z) , w(rhs.w)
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
						result[i][j] += (*this)[k][j] * rhs[i][k];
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
				return *((const TVec4<T>*)this + index);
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
				return *((TVec4<T>*)this + index);
			}
		}

		/* Static functions */
		constexpr TVec4<T> TransformVector(const TVec4<T>& vector) const
		{
			TVec4<T> result = {};
			const TMat4& self = *this;
			
			for (u32 j = 0; j < 4; ++j)
			{
				for (u32 i = 0; i < 4; ++i)
				{
					result[i] += self[j][i] * vector[j];
				}
			}

			return result;
		}

		constexpr TVec3<T> TransformVector(const TVec3<T>& vector) const
		{
			return TVec3<T>(TransformVector(TVec4<T>(vector, 0.f)));
		}

		constexpr TVec3<T> TransformPosition(const TVec3<T>& vector) const
		{
			const TVec4 transformedVector = TransformVector(TVec4<T>(vector, 1.f));
			check(transformedVector.w > SMALL_NUMBER);

			return TVec3<T>(transformedVector) / transformedVector.w;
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

		/* Static functions */
		constexpr static TMat4 Identity() { return TMat4<T>((T)1); }

		constexpr static TMat4 Translation(const TVec3<T>& translation)
		{
			TMat4<T> result(1);
			result[3] = TVec4<T>(translation, 1);

			return result;
		}

		constexpr static TMat4 Rotation(const TQuat<T>& q)
		{
			check(TQuat<T>::IsNormalized(q));

			TMat4<T> result(1);

			const T x = q.v.x;
			const T y = q.v.y;
			const T z = q.v.z;
			const T w = q.w;

			const T twoXSq = 2 * x * x;
			const T twoYSq = 2 * y * y;
			const T twoZSq = 2 * z * z;

			result[0] = {1 - twoYSq - twoZSq, 2 * x * y + 2 * w * z, 2 * x * z - 2 * w * y, 0};
			result[1] = {2 * x * y - 2 * w * z, 1 - twoXSq - twoZSq, 2 * y * z + 2 * w * x, 0};
			result[2] = {2 * x * z + 2 * w * y, 2 * y * z - 2 * w * x, 1 - twoXSq - twoYSq, 0};

			return result;
		}

		constexpr static TMat4 Scale(const TVec3<T>& scale)
		{
			TMat4<T> result(1);
			result[0][0] = scale.x;
			result[1][1] = scale.y;
			result[2][2] = scale.z;

			return result;
		}	
		
		constexpr static TMat4 Perspective(T near, T far, T fov, T aspectRatio)
		{
			check(near > VERY_SMALL_NUMBER && far > near && aspectRatio > VERY_SMALL_NUMBER);
			check(fov > VERY_SMALL_NUMBER && fov < (TE_PI - VERY_SMALL_NUMBER));

			TMat4<T> result(0);
			const T tanHalfFov = Tan(fov / (T)2);

			result[0][0] = 1 / (aspectRatio * tanHalfFov);
			result[1][2] = far / (far - near);
			result[1][3] = 1;
			result[2][1] = 1 / tanHalfFov;
			result[3][2] = -(far * near) / (far - near);

			return result;
		}	

		constexpr static TMat4 Ortho(T near, T far, T width, T aspectRatio)
		{
			check(far > near && width > VERY_SMALL_NUMBER && aspectRatio > VERY_SMALL_NUMBER);

			TMat4<T> result(0);
			const T height = width / aspectRatio;

			result[0][0] = 2 / width;
			result[1][2] = 1 / (far - near);
			result[2][1] = 2 / height;
			result[3][2] = -near / (far - near);
			result[3][3] = 1;

			return result;
		}

		constexpr static TMat4 LookAt(TVec3<T> eye, TVec3<T> center, TVec3<T> up)
		{
			check(TVec3<T>::IsNormalized(up));

			TMat4<T> result(0);

			const TVec3<T> forward = TVec3<T>::Normalize(center - eye);
			const TVec3<T> right = TVec3<T>::Normalize(TVec3<T>::Cross(forward, up));
			const TVec3<T> camUp = TVec3<T>::Cross(right, forward);

			const TVec3<T> negEye = -eye;
			
			result[0] = TVec4(right.x, forward.x, camUp.x, (T)0);
			result[1] = TVec4(right.y, forward.y, camUp.y, (T)0);
			result[2] = TVec4(right.z, forward.z, camUp.z, (T)0);
			result[3] = TVec4(
				TVec3<T>::Dot(negEye, right),
				TVec3<T>::Dot(negEye, forward),
				TVec3<T>::Dot(negEye, camUp),
				(T)1
			);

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

	using Mat4 = TMat4<fp32>;
	using DMat4 = TMat4<fp64>;
} // namespace Turbo
