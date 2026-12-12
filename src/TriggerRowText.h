#pragma once

// ============================================================================
// TriggerRowText.h - Text of one row of the Trigger Debug list
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include "TextFormat.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

/// RA2 runs at 15 frames per second.
constexpr int FRAMES_PER_SECOND = 15;

/// The event mask the engine passes to TriggerClass::RegisterEvent is 32 bits
/// wide, so a trigger has at most 32 conditions the panel can show.
constexpr int TRIGGER_CONDITIONS_MAX = 32;

/// Event state count for a trigger, bounded by the mask width.
inline std::size_t TriggerConditionCount(std::size_t chainLength)
{
	return std::min(chainLength, (std::size_t)TRIGGER_CONDITIONS_MAX);
}

/// Converts a frame count to whole seconds, as the panel shows it.
inline int FramesToSeconds(int frames)
{
	return frames / FRAMES_PER_SECOND;
}

/// The values one row of the Trigger Debug list shows. The caller fills them
/// from the trigger and from its runtime data.
struct TriggerRow
{
	std::string_view id;
	std::string_view name;
	bool expired = false;

	// Detailed mode only.
	bool enabled = false;
	int framesLeft = 0;
	int resetTimer = -1;
	int lastExecutedFrame = -1;
	int executedCount = 0;
	int destroyedFrame = -1;

	// Conditions of a live, enabled trigger.
	const std::vector<bool>* pOccuredEvents = nullptr;
	std::array<int, TRIGGER_CONDITIONS_MAX> conditionKinds{};
	std::size_t conditionCount = 0;
};

/// Builds the text of one row into out, replacing what was there.
inline void BuildTriggerRowText(const TriggerRow& row, bool detailed, std::string& out)
{
	out.clear();

	if (row.expired)
		out += "<Expired> ";

	out += row.id;
	out += " (";
	out += row.name;
	out += ')';

	if (!detailed)
		return;

	if (row.expired)
	{
		if (row.lastExecutedFrame > -1)
			AppendFormat(out, ", Last Executed Frame(s): %d(%ds)", row.lastExecutedFrame, FramesToSeconds(row.lastExecutedFrame));
		if (row.executedCount > 0)
			AppendFormat(out, ", Execute Count: %d", row.executedCount);
		if (row.destroyedFrame > 0)
			AppendFormat(out, ", Expired Frame(s): %d(%ds)", row.destroyedFrame, FramesToSeconds(row.destroyedFrame));
		return;
	}

	if (row.framesLeft > 0)
	{
		AppendFormat(out, ", Frame Left(s): %d(%ds)", row.framesLeft, FramesToSeconds(row.framesLeft));
		if (row.resetTimer > -1)
			out += " (Modified)";
	}

	if (row.lastExecutedFrame > -1)
		AppendFormat(out, ", Last Executed Frame(s): %d(%ds)", row.lastExecutedFrame, FramesToSeconds(row.lastExecutedFrame));

	if (row.executedCount > 0)
		AppendFormat(out, ", Execute Count: %d", row.executedCount);

	if (!row.enabled || !row.pOccuredEvents || row.pOccuredEvents->empty())
		return;

	// Conditions are shown last first, and never past the tracked state.
	const std::size_t count = std::min(row.conditionCount, row.pOccuredEvents->size());
	out += ", Conditions:";

	for (std::size_t j = count; j > 0; --j)
		AppendFormat(out, " %d[%s]", row.conditionKinds[j - 1], (*row.pOccuredEvents)[j - 1] ? "@" : "  ");
}
