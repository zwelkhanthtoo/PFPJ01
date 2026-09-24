#pragma once

class GameSettings
{
public:
	bool vsync = true;
	bool showHints = true;
	bool invertMouseY = false;
	float mouseSensitivity = 1.0f;
	float scanCooldown = 10.0f;
	float scanMaxRadius = 22.0f;

	static GameSettings& Get()
	{
		static GameSettings instance;
		return instance;
	}

	void Reset()
	{
		*this = GameSettings{};
	}

private:
	GameSettings() = default;
};
