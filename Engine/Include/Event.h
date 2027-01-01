#pragma once

#include "InputHelpers.h"
#include "String.h"

namespace Turbo
{
	enum struct EEventType : u32
	{
		None,

		Key,
		MouseMove,
		Scroll,
		InputAction,

		WindowClose,
		WindowResize,

		Sigint,
	};

	struct EventData
	{
		union
		{
			struct
			{
				UVec2 newWindowSize;
			} windowResize;
			struct
			{
				EKey key;
				EKeyAction action;
				EKeyMod modifier;
			} key;
			struct
			{
				Name name;
				EKeyAction action;
				EKeyMod modifier;
			} inputAction;
			struct
			{
				Vec2 position;
				Vec2 delta;
			} mouse;
			struct
			{
				Vec2 delta;
			} scroll;
		};
	};

}