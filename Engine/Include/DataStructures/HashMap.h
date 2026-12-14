#pragma once

#include "BitArray.h"
#include "Hash.h"

namespace Turbo
{
	template<typename TKey, typename TValue, u32 size>
	struct TOpenHashMap
	{
		/* Data */
		TKey keys[size];
		TValue values[size];
		BitArray<size> usedSlots;

		constexpr static u32 invalidIdx = U32_MAX;
	
		/* Ctors */
		TOpenHashMap() { usedSlots.Clear(); }

		/* Api */
		bool Add(const TKey& key, const TValue& value)
		{
			const u32 freeIdx = _AddInt(key);
			if (freeIdx != invalidIdx)
			{
				values[freeIdx] = value;
				return true;
			}

			return false;
		}

		bool Add(const TKey& key)
		{
			return _AddInt(key) != invalidIdx;
		}

		TValue& FindOrAdd(const TKey& key)
		{
			u32 baseIdx = _FindBaseIdx(key);
			for (u32 i = 0; i < size; ++i)
			{
				const u32 idx = (baseIdx + i) % size;
				if (usedSlots.Get(idx))
				{
					if (key == keys[idx])
					{
						return values[idx];
					}
				}
				else
				{
					keys[idx] = key;
					usedSlots.Set(idx, true);
					return values[idx];
				}
			}

			verify(false);
		}

		TValue* Find(const TKey& key)
		{
			if (u32 foundIdx = _FindIdx(key);
			    foundIdx != invalidIdx)
			{
				return &values[foundIdx];
			}
			return nullptr;
		}

		TValue& operator[](const TKey& key)
		{
			const u32 foundIdx = _FindIdx(key);
			verify(foundIdx != invalidIdx);

			return values[foundIdx];
		}

		/* Internal helpers */

		u32 _AddInt(const TKey& key)
		{
			if (const u32 freeIdx = _FindFreeIdx(key);
			    freeIdx != invalidIdx)
			{
				keys[freeIdx] = key;
				usedSlots.Set(freeIdx, true);
				return freeIdx;
			}

			return invalidIdx;
		}

		u32 _FindFreeIdx(const TKey& key)
		{
			u32 baseIdx = _FindBaseIdx(key);
			for (u32 i = 0; i < size; ++i)
			{
				const u32 idx = (baseIdx + i) % size;
				if (usedSlots.Get(idx) == false)
				{
					return idx;
				}
				else if (keys[idx] == key)
				{
					return invalidIdx;
				}
			}

			return invalidIdx;
		}

		u32 _FindIdx(const TKey& key)
		{
			u32 baseIdx = _FindBaseIdx(key);
			for (u32 i = 0; i < size; ++i)
			{
				const u32 idx = (baseIdx + i) % size;
				if (usedSlots.Get(idx))
				{
					if (key == keys[idx])
					{
						return idx;
					}
				}
				else
				{
					return invalidIdx;
				}
			}

			return invalidIdx;
		}

		u32 _FindBaseIdx(const TKey& key)
		{
			const u64 hash = Hash<TKey>(key);
			return IntCast<u32>(hash % size);
		}
	};
}
