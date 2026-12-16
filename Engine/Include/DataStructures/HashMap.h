#pragma once

#include "BitArray.h"
#include "Hash.h"

namespace Turbo
{
	template<typename TKey, typename TValue>
	struct TKeyValueRef
	{
		TKey& key;
		TValue& value;
	};

	template<typename TKey, typename TValue, u32 capacity>
	struct TOpenHashMap
	{
		/* Data */
		TKey keys[capacity];
		TValue values[capacity];
		BitArray<capacity> usedSlots;
		u32 numElements = 0;

		constexpr static u32 invalidIdx = U32_MAX;
	
		/* Ctors */
		TOpenHashMap() { usedSlots.Clear(); }

		/* Api */
		u32 Capacity() { return capacity; }
		u32 Size() { return numElements; }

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
			for (u32 i = 0; i < capacity; ++i)
			{
				const u32 idx = (baseIdx + i) % capacity;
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
					numElements++;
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
				numElements++;
				return freeIdx;
			}

			return invalidIdx;
		}

		u32 _FindFreeIdx(const TKey& key)
		{
			u32 baseIdx = _FindBaseIdx(key);
			for (u32 i = 0; i < capacity; ++i)
			{
				const u32 idx = (baseIdx + i) % capacity;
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
			for (u32 i = 0; i < capacity; ++i)
			{
				const u32 idx = (baseIdx + i) % capacity;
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
			return IntCast<u32>(hash % capacity);
		}

		/* Iterators */
		struct Iterator
		{
			TOpenHashMap* owner = nullptr;
			u32 idx = 0;

			Iterator()
			{
				while (owner->usedSlots.Get(idx) == false || idx == owner->Capacity())
				{
					++idx;
				}
			}

			Iterator& operator++() 
			{
				do
				{
					++idx;
				} while (owner->usedSlots.Get(idx) == false || idx == owner->Capacity());
				return *this;
			}

			bool operator==(const Iterator& rhs) { return owner == rhs.owner && idx == rhs.idx; }
			bool operator!=(const Iterator& rhs) { return !(*this == rhs); }

			TKeyValueRef<TKey, TValue> operator*() { return {owner->keys[idx], owner->values[idx]}; }
		};

		Iterator begin() { return {this, 0}; };
		Iterator end() { return {this, capacity}; }
	};
}
