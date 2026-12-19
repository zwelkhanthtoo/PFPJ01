#pragma once
#include <cstdio>
#include <cstring>

class GameSettings
{
public:
	bool english = false;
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
		// The language is the player's, not a tuning value. Reset keeps it.
		const bool keep = english;
		*this = GameSettings{};
		english = keep;
	}

	// Only the language is remembered between runs. A missing file means Japanese.
	void LoadLanguage()
	{
		FILE* file = nullptr;
		if (fopen_s(&file, kLanguageFile, "r") != 0 || !file) {
			return;
		}
		char code[8]{};
		if (fgets(code, sizeof(code), file)) {
			english = strncmp(code, "en", 2) == 0;
		}
		fclose(file);
	}

	void SaveLanguage() const
	{
		FILE* file = nullptr;
		if (fopen_s(&file, kLanguageFile, "w") != 0 || !file) {
			return;
		}
		fputs(english ? "en\n" : "ja\n", file);
		fclose(file);
	}

private:
	static constexpr const char* kLanguageFile = "language.txt";

	GameSettings() = default;
};
