#pragma once

// ============================================================================
// AITriggerRowText.h - Text of the condition column of the AI Trigger Debug list
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers. Only the condition-column text can be tested here;
// the full AI trigger row depends on engine objects.
// ============================================================================

#include "TextFormat.h"

#include <string>

/// Builds the condition text of one AI trigger row. The comparator is shown
/// only when it is not a plain equality with zero.
inline std::string FormatAiTriggerCondition(const char* condName, const char* compOp,
    int compVal, const char* objName, bool hasComparator)
{
    if (objName)
        return Format("%s %s%d [%s]", condName ? condName : "", compOp ? compOp : "",
            compVal, objName);
    if (hasComparator)
        return Format("%s %s%d", condName ? condName : "", compOp ? compOp : "", compVal);
    return condName ? std::string(condName) : std::string();
}
