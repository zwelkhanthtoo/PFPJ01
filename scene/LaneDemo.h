#pragma once

enum class LaneDemo
{
	None = 0,
	StareFirst,
	HearRow,
	Mirror,
	BreakLamp,
	Paper,
	Chain,
};

class LaneDemoSelect
{
public:
	static LaneDemo Current()
	{
		return s_demo;
	}

	static void Set(LaneDemo demo)
	{
		s_demo = demo;
	}

	static const char* Name(LaneDemo demo)
	{
		switch (demo) {
		case LaneDemo::StareFirst: return "1  He finishes staring";
		case LaneDemo::HearRow: return "2  He hears your row";
		case LaneDemo::Mirror: return "3  Mirror floor";
		case LaneDemo::BreakLamp: return "4  Break a lamp";
		case LaneDemo::Paper: return "5  Paper screen";
		case LaneDemo::Chain: return "6  Second guard";
		default: return "Deaf Lane";
		}
	}

	static const char* Hint(LaneDemo demo)
	{
		switch (demo) {
		case LaneDemo::StareFirst:
			return "While he stares, the next shout is saved. He walks there after.";
		case LaneDemo::HearRow:
			return "Off his row, he only uses left and right. While he stares, he hears your row too.";
		case LaneDemo::Mirror:
			return "A purple floor sends him to the opposite side. Follow the orange mark.";
		case LaneDemo::BreakLamp:
			return "E breaks the lamp under you. If he stares at that spot, he lights it again.";
		case LaneDemo::Paper:
			return "Paper shortens how far he hears. If he walks that column, he tears it.";
		case LaneDemo::Chain:
			return "When the red guard starts staring, the blue guard walks to the same spot.";
		default:
			return "He hears your left and right, never your row.";
		}
	}

private:
	static inline LaneDemo s_demo = LaneDemo::None;
};
