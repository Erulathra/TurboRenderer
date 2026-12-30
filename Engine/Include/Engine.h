#pragma once

#include "DataStructures/Arena.h"
#include "Input.h"

namespace Turbo
{
	struct GPUDevice;
	struct Graphics;

	enum struct EEventType : u32
	{
		None,

		Key,
		Mouse,
		Scroll,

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
				Vec2 position;
				Vec2 delta;
			} mouse;
			struct
			{
				Vec2 delta;
			} scroll;
		};
	};

	struct Clocks
	{
		constexpr static float smoothingFactor = 0.9f;

		u64 engineStart = 0;
		u64 lastTick = 0;

		fp64 unscaledTimeSeconds = 0.; 
		fp32 unscaledDeltaTime = 0.f; 
		fp32 unscaledSmoothDeltaTime = 0.f; 

		fp64 timeSeconds = 0.; 
		fp32 deltaTime = 0.f;
		fp32 smoothDeltaTime = 0.f; 

		void Init(Engine* engine);
		void Tick(Engine* engine);
	};

	struct Engine
	{
		/* Data */
		Arena persistentMemory = {};
		Arena transientMemory = {};
		Arena scratchArena = {};

		void* nameDB = nullptr;
		Platform* platform = nullptr;
		GPUDevice* gpu = nullptr;

		Clocks clocks;
		Graphics* graphics = nullptr;

		bool editorMode = true;
		bool shouldTick = false;

		/* API */
		void Init(void* permanent, u64 permanentSize, void* transient, u64 transientSize);
		void Shutdown();

		bool Tick();
		void TickEditor(); // TODO(SS): Move me to separate file

		void PushEvent(EEventType type, const EventData& eventData);
		void OnEvent(EEventType type, const EventData& eventData);
	};
} // namespace Turbo
