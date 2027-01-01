#pragma once

#include "DataStructures/HashMap.h"
#include "DataStructures/Stack.h"
#include "Engine.h"
#include "InputHelpers.h"
#include "String.h"

namespace Turbo
{
	struct StringBuilder;

	struct ActionListEntry
	{
		Name name = Name::None();
		u32 nextIdx = 0;
	};

	/* NOTE(SS): For now, we don't support neither rebinding or removing an action */

	struct Input
	{
		TOpenHashMap<EKey, u32, 128> keyToActionsLookup;
		TStaticStack<ActionListEntry, 1024> actionList;

		/* Service API */
		static Input* Create(Engine* engine);

		void Init(Engine* engine);
		void Shutdown(Engine* engine);
		bool OnEvent(Engine* engine, EEventType type, const EventData& eventData);

		/* Public API */
		void RegisterAction(Name actionName, EKey binding);
	};
}
