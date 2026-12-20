#pragma once
#include "Words.h"

struct RunResult {
	bool cleared = false;
	float timeSec = 0.0f;
	const char* reason = "-";              // dev scenes, English only
	const Phrase* reasonWords = nullptr;   // used instead when set
	char grade = '-';
	int loudSteps = 0;
	int scanCount = 0;
	bool tileCreak = false;
	bool alerted = false;
	const char* returnScene = "DojoScene";
	float lookMiss = -1.0f;
	float parSec = 0.0f;                   // an S needs a time under this; 0 = no limit
};

class RunResultData {
	static inline RunResult m_result{};
public:
	static void Set(const RunResult& result) {
		m_result = result;
	}
	static const RunResult& Get() {
		return m_result;
	}
};
