#pragma once

struct RunResult {
	bool cleared = false;
	float timeSec = 0.0f;
	const char* reason = "";
	char grade = '-';
	int loudSteps = 0;
	int scanCount = 0;
	bool tileCreak = false;
	bool alerted = false;
	const char* returnScene = "DojoScene";
	float lookMiss = -1.0f;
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
