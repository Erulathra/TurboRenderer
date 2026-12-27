#pragma once

namespace Turbo
{
	struct Texture;

	extern THandle<Texture> LoadTexture(Engine* engine, const char* path);
}