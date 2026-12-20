#include "String.h"

namespace Turbo
{
	// ##################################################################################
	//                                       Names
	// ##################################################################################

	struct NameDB
	{
		static constexpr u64 characterArenaSize = 16 * TE_MEBI;
		static constexpr u64 nameSlots = (1<<20); // Must be power of two

		StringBuilder characterArena;
		StringView slots[nameSlots];
	};

	NameDB* gNameDB = nullptr;

	void* String::InitNameDB(Arena& arena)
	{
		TURBO_LOG(Log, "Initializing NameDB.");

		gNameDB = arena.Allocate<NameDB>();
		gNameDB->characterArena.Init(arena, NameDB::characterArenaSize);

		return gNameDB;
	}

	void* String::InitNameDB(void* nameDB)
	{
		gNameDB = (NameDB*)nameDB;
		return gNameDB;
	}

	u64 FindOrAddName(StringView stringView)
	{
		checkf(gNameDB, "Woops, you are trying to access NameDB before it's initialization.");

		stringView.TrimNul();
		checkf(stringView.size > 0, "We don't support empty names.");

		const u64 hash = FNVHash(stringView.ToByteView());
		u64 id = hash % NameDB::nameSlots;

		StringView slotWithoutNul = gNameDB->slots[id];
		slotWithoutNul.TrimNul();

		u64 probeCount = 0;
		while (slotWithoutNul.size != 0 && StringView::Compare(stringView, slotWithoutNul) == false)
		{
			id = (id + 1) % NameDB::nameSlots;
			slotWithoutNul = gNameDB->slots[id];
			slotWithoutNul.TrimNul();

			++probeCount;
			verifyf(probeCount < 1024, "The name hashmap is too crowded. Try to increase it's size");
		}

		StringView* slot = &gNameDB->slots[id];

		/* New entry */
		if (slot->size == 0)
		{
			slot->data = gNameDB->characterArena.Top();
			slot->size = stringView.size;

			gNameDB->characterArena.AppendString(stringView);

			/* We would use that strings in Vulkan so it's safer to add 0 at the end. */
			gNameDB->characterArena.AppendNul();
		}

		return id;
	}

	Name::Name(CString cstr)
	{
		id = FindOrAddName(StringView::Create(cstr));
		stringLookUp = gNameDB->slots[id].data;
	}

	Name::Name(StringView sv) 
	{
		check(sv.size > 0);

		id = FindOrAddName(sv);
		stringLookUp = gNameDB->slots[id].data;
	}

	Name Name::None()
	{
		checkf(gNameDB, "Woops, you are trying to access NameDB before it's initialization.");
		static Name noneName = Name("None");
		return noneName;
	}

	// ##################################################################################
	//                                       String
	// ##################################################################################

	bool String::StrToUint(CString str, u64 size, u64& outInt) 
	{
		outInt = 0;
		u64 i = 0;

		/* uups the number is empty */
		if (i == size)
		{
			return false;
		}

		/* Parse number */
		while (i < size && String::IsDigit(str[i])) 
		{
			outInt = outInt * 10 + (str[i] - '0');
			++i;
		}

		return i == size;
	}

	bool String::StrToInt(CString str, u64 size, i64& outInt)
	{
		outInt = 0;

		if(size < 1)
		{
			return false;
		}

		/* Parse sign */
		i64 sign = 1;
		switch (str[0]) 
		{
			case '-': sign = -1;
			case '+': str++; size--;
		};

		/* Parse integer */
		u64 temp = 0;
		bool bResult = StrToUint(str, size, temp);
		outInt = (i64)temp * sign;

		return bResult;
	}

	bool String::StrToFloat(CString str, u64 size, fp32& outFloat) 
	{
		outFloat = 0.f;
		u64 i = 0;

		if(size < 1)
		{
			return false;
		}

		/* Parse sign */
		i32 sign = 1;
		switch (str[i]) 
		{
			case '-': sign = -1;
			case '+': ++i;
		};

		/* uups the number is empty */
		if (i == size)
		{
			return false;
		}

		/* Parse integer part */
		while (i < size && String::IsDigit(str[i])) 
		{
			outFloat = outFloat * 10 + (str[i] - '0');
			++i;
		}

		/* check is character dot */
		if (i < size && str[i] == '.')
		{
			++i;
			/* Parse factional part */
			float fractionalPower = 1.f;
			while (i < size && String::IsDigit(str[i])) 
			{
				fractionalPower *= 0.1f;
				outFloat = outFloat + (str[i] - '0') * fractionalPower;
				++i;
			}

		}

		outFloat *= sign;

		return i == size;
	}
} // namespace Turbo
