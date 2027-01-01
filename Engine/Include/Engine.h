#pragma once

#include "Event.h"
#include "DataStructures/Arena.h"

namespace Turbo
{
	struct GPUDevice;
	struct Graphics;
	struct Input;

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
		Input* input = nullptr;
		Clocks clocks;
		GPUDevice* gpu = nullptr;

		Graphics* graphics = nullptr;

		bool editorMode = true;
		bool shouldTick = false;

		/* API */
		void Init(void* permanent, u64 permanentSize, void* transient, u64 transientSize);
		void Shutdown();

		bool Tick();
		void TickEditor(); // TODO(SS): Move me to separate file

		void PushEvent(EEventType type, const EventData& eventData);
		bool OnEvent(EEventType type, const EventData& eventData);
	};
} // namespace Turbo
