#pragma once

#include "DataStructures/Arena.h"

namespace Turbo
{
	struct GPUDevice;
	struct Graphics;

	enum struct EventType : u32
	{
		None,

		WindowClose,
		WindowResize,

		Sigint,
	};

	struct EventData
	{
		union {
			struct {
				UVec2 newWindowSize;
			} windowResize;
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

		void PushEvent(EventType type, const EventData& eventData);
		void OnEvent(EventType type, const EventData& eventData);
	};
} // namespace Turbo
