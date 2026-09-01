#pragma once

struct RunResult {
	bool cleared = false;
	float timeSec = 0.0f;
	const char* reason = "";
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
