#pragma once
#include <cstdio>
#include <cstring>

// Pose the shipping title applies. Defaults match the previous TitleScene constants.
// assets/title_hero.txt overrides a field when that line parses; a missing file or a
// bad line leaves the compiled value in place.
struct TitleHeroFraming {
	float heroX = 5.46f;
	float heroZ = -5.72f;
	float heroFoot = -0.23f;
	float heroYaw = 6.348f;
	float camX = -0.78f;
	float camY = 2.05f;
	float camZ = -4.83f;
	float lookatXOffset = -2.00f;
	float lookatZOffset = 0.82f;
	float lookatY = 2.38f;
	float camFovDegrees = 24.0f;
	float camDrift = 0.120f;
};

inline constexpr const char* kTitleHeroFile = "assets/title_hero.txt";

inline void ApplyTitleHeroField(TitleHeroFraming& framing, const char* key, float value)
{
	if (strcmp(key, "heroX") == 0) framing.heroX = value;
	else if (strcmp(key, "heroZ") == 0) framing.heroZ = value;
	else if (strcmp(key, "heroFoot") == 0) framing.heroFoot = value;
	else if (strcmp(key, "heroYaw") == 0) framing.heroYaw = value;
	else if (strcmp(key, "camX") == 0) framing.camX = value;
	else if (strcmp(key, "camY") == 0) framing.camY = value;
	else if (strcmp(key, "camZ") == 0) framing.camZ = value;
	else if (strcmp(key, "lookatXOffset") == 0) framing.lookatXOffset = value;
	else if (strcmp(key, "lookatZOffset") == 0) framing.lookatZOffset = value;
	else if (strcmp(key, "lookatY") == 0) framing.lookatY = value;
	else if (strcmp(key, "camFovDegrees") == 0) framing.camFovDegrees = value;
	else if (strcmp(key, "camDrift") == 0) framing.camDrift = value;
}

// Returns true when the file existed and was read. Unreadable lines are skipped.
inline bool LoadTitleHeroFraming(TitleHeroFraming& framing)
{
	framing = TitleHeroFraming{};
	FILE* file = nullptr;
	if (fopen_s(&file, kTitleHeroFile, "r") != 0 || !file) {
		return false;
	}
	char line[160];
	while (fgets(line, static_cast<int>(sizeof(line)), file)) {
		char key[64] = {};
		float value = 0.0f;
		if (sscanf_s(line, " %63s %f", key, static_cast<unsigned>(sizeof(key)), &value) != 2) {
			continue;
		}
		if (key[0] == '#') {
			continue;
		}
		ApplyTitleHeroField(framing, key, value);
	}
	fclose(file);
	return true;
}

inline bool SaveTitleHeroFraming(const TitleHeroFraming& framing)
{
	FILE* file = nullptr;
	if (fopen_s(&file, kTitleHeroFile, "w") != 0 || !file) {
		return false;
	}
	fprintf(file, "heroX %.6f\n", framing.heroX);
	fprintf(file, "heroZ %.6f\n", framing.heroZ);
	fprintf(file, "heroFoot %.6f\n", framing.heroFoot);
	fprintf(file, "heroYaw %.6f\n", framing.heroYaw);
	fprintf(file, "camX %.6f\n", framing.camX);
	fprintf(file, "camY %.6f\n", framing.camY);
	fprintf(file, "camZ %.6f\n", framing.camZ);
	fprintf(file, "lookatXOffset %.6f\n", framing.lookatXOffset);
	fprintf(file, "lookatZOffset %.6f\n", framing.lookatZOffset);
	fprintf(file, "lookatY %.6f\n", framing.lookatY);
	fprintf(file, "camFovDegrees %.6f\n", framing.camFovDegrees);
	fprintf(file, "camDrift %.6f\n", framing.camDrift);
	fclose(file);
	return true;
}
