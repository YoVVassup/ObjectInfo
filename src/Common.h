#pragma once

// ============================================================================
// Common.h - Shared types, globals, utilities, and templates for ObjectInfo
// ============================================================================

#include <YRPP.h>
#include <Helpers/Macro.h>
#include <TagTypeClass.h>
#include <TriggerTypeClass.h>
#include <AITriggerTypeClass.h>
#include <HouseClass.h>
#include "GeneralUtils.h"
#include "Rules.h"
#include "TextFormat.h"
#include "TriggerRuntimeStore.h"
#include "command.h"
#include "OverlayConstants.h"
#include "DrawingUtils.h"
#include "CommandClasses.h"
#include "DisplayTemplates.h"
#include <map>
#include <bit>
#include <cmath>
#include <string>
#include <string_view>
#include <cwchar>
#include <algorithm>
#include <array>
#include <vector>
#include <utility>
#include <cstdarg>
#include <cstdio>
#include <cstring>

// ============================================================================
// Enums
// ============================================================================

/// Action modes for the Trigger Debug panel.
enum CurrentMode : int
{
	ForceRun = 0,   // Execute trigger actions immediately
	Enable,         // Re-enable a disabled trigger
	Disable,        // Disable a trigger
	Destroy,        // Permanently destroy a trigger
	ChangeTimer,    // Set a new timer value
	ModeCount
};

/// Sort modes for the Trigger Debug panel.
enum TriggerSort : int
{
	Raw = 0,        // Default game order
	ByID,           // Ascending by Type ID
	ByName,         // Ascending alphabetical
	ByTimeLeft,     // Ascending by remaining time
	ByLastExecuted, // Descending by last execution frame
	ByDestroyed,    // Ascending by destruction frame
	end
};

// ============================================================================
// Extended Trigger Data
// ============================================================================

/// Runtime extension data tracked per TriggerClass instance.
/// Stores execution history, event states, and destruction info that the
/// engine does not expose natively.
class TriggerClassExt
{
public:
	int LastExecutedFrame = -1;    // Frame number of last execution (-1 = never)
	int ExecutedCount = 0;         // Total number of times executed
	std::vector<bool> OccuredEvents; // Per-condition satisfied state
	int DestroyedFrame = -1;       // Frame when destroyed (-1 = not destroyed)
	TriggerTypeClass* Type = nullptr; // Back-pointer to type (for destroyed triggers)
	int ResetTimer = -1;           // Original timer value before manual edit (-1 = unmodified)
};

// ============================================================================
// Global State Declarations
// ============================================================================

// --- Overlay toggle flags ---
extern bool bObjectInfo;              // Object info overlay enabled
extern bool bTriggerDebug;            // Trigger debug panel enabled
extern bool bPressedInButtonsLayer;   // Mouse click was consumed by a UI button
extern bool bTriggerDebugPageEnd;     // Reached last page of trigger list
extern bool bTriggerDebugDetailed;    // Show detailed trigger info
extern bool bTriggerDebugEdited;      // Search input was just submitted
extern bool bTriggerDebugTimerEdited; // Timer input was just submitted
extern bool bTriggerExecuteLog;       // Log every trigger execution to debug.log

// --- Search state ---
extern std::wstring SearchPattern;    // Current trigger search/filter string

// --- Overlay positions (configurable via INI) ---
extern int TriggerDebugStartX;
extern int TriggerDebugStartY;
extern int AITriggerDebugStartX;
extern int AITriggerDebugStartY;

// --- Trigger debug panel state ---
/// Button of the Trigger Debug panel under the mouse.
enum class TriggerButton
{
	None,
	PageUp,
	PageDown,
	Details,
	Sort,
	Search,
	EnableModified
};

extern int HoveredTriggerRow;         // Row of the page under mouse (-1 = none)
extern TriggerButton HoveredButton;   // Button under mouse
extern int PageTriggerCount;          // Actual number of triggers shown per page
extern int CurrentPage;               // Current page index
extern CurrentMode Mode;              // Active action mode
extern TriggerSort Sort;              // Active sort mode
extern int ModeIndex;                 // Index of mode button under mouse
extern int ChangedTimer;              // Timer value entered by user

// --- Click detection rectangles (one per trigger row) ---
extern RectangleStruct TriggerDebugRect[RECT_COUNT];
extern RectangleStruct TriggerDebugMode[ModeCount];
extern RectangleStruct TriggerDebugPageDown;
extern RectangleStruct TriggerDebugPageUp;
extern RectangleStruct TriggerDebugDetailed;
extern RectangleStruct TriggerDebugSort;
extern RectangleStruct TriggerDebugSearch;
extern RectangleStruct TriggerDebugEnableModified;

#define AI_TRIGGER_RECT_COUNT 256

// --- AI Trigger debug panel state ---
/// Button of the AI Trigger Debug panel under the mouse.
enum class AITriggerButton
{
	None,
	PageUp,
	PageDown,
	HouseLeft
};

extern bool bAITriggerDebug;
extern int AITriggerDebugHoveredRow;      // Row of the page under mouse (-1 = none)
extern AITriggerButton AITriggerHoveredButton; // Button under mouse
extern int AITriggerDebugPage;
extern int AITriggerDebugSelectedHouse;
extern int AITriggerDebugPageItemCount;
extern RectangleStruct AITriggerDebugRect[AI_TRIGGER_RECT_COUNT];
extern RectangleStruct AITriggerDebugPageUp;
extern RectangleStruct AITriggerDebugPageDown;
extern RectangleStruct AITriggerDebugHouseLeft;

// --- Trigger sorting and extension storage ---
extern TriggerRuntimeStore<TriggerClass*, TriggerClassExt> TriggerStore;

// ============================================================================
// TriggerListEntry - One row of the Trigger Debug list
// ============================================================================

/// One row: a live trigger, or the saved data of a destroyed trigger.
/// The pointer is the engine's own trigger pointer and never points into a
/// vector element, so rebuilding the list cannot invalidate it.
struct TriggerListEntry {
	TriggerClass* pTrigger = nullptr;  // nullptr for a destroyed trigger
	TriggerClassExt destroyed;        // valid only when pTrigger is nullptr

	/// True for a live trigger, false for a destroyed trigger's data.
	bool IsActive() const { return pTrigger != nullptr; }

	/// Trigger type, which holds the name and the ID.
	TriggerTypeClass* GetType() const { return IsActive() ? pTrigger->Type : destroyed.Type; }

	/// Display name from the type.
	std::string_view GetName() const { return GetType()->Name; }

	/// String ID from the type.
	std::string_view GetID() const { return GetType()->ID; }

	/// Remaining time in frames. Destroyed triggers sort last.
	int GetTimeLeft() const {
		if (!IsActive())
			return INT_MAX;

		const int timeLeft = pTrigger->Enabled ? pTrigger->Timer.GetTimeLeft() : pTrigger->Timer.TimeLeft;
		return timeLeft > 0 ? timeLeft : INT_MAX;
	}

	/// Frame when the trigger was last executed, or -1.
	int GetLastExecuted() const {
		if (!IsActive())
			return destroyed.LastExecutedFrame;

		const auto* pExt = TriggerStore.Find(pTrigger);
		return pExt ? pExt->LastExecutedFrame : -1;
	}

	/// Frame when the trigger was destroyed, or -1 if it is still alive.
	int GetDestroyedFrame() const { return IsActive() ? -1 : destroyed.DestroyedFrame; }
};

extern std::vector<TriggerListEntry> SortedAllTriggers;
extern TriggerSort LastSortedType;
extern bool bTriggerCacheDirty;

// ============================================================================
// Forward Declarations
// ============================================================================

void GetEventCount(TEventClass* pEvent, int& count);
void SortTriggerArray(TriggerSort sortType);
const char* GetMissionName(int mID);
void DrawTriggerDebug();
void DrawAITriggerDebug();
void HandleAITriggerDebugClick();
void HandleAITriggerDebugNumpad();

class TriggerInfoClass;
void ProcessTriggers(TriggerClass* pTrigger);

class TriggerDebugClass;
class TriggerDebugPageUpClass;
class TriggerDebugPageDownClass;

// ============================================================================
