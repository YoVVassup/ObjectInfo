#include "Common.h"
#include "TriggerSearch.h"
#include "TriggerListSort.h"
#include "TriggerPaging.h"
#include <WWMouseClass.h>

int TriggerDebugStartX = 10;
int TriggerDebugStartY = 180;
int HoveredTriggerIndex = -100;
int PageTriggerCount = RECT_COUNT;
int CurrentPage = 0;
CurrentMode Mode = ForceRun;
TriggerSort Sort = Raw;
int ModeIndex = -1;
int ChangedTimer = 0;
RectangleStruct TriggerDebugRect[RECT_COUNT]{0};
RectangleStruct TriggerDebugMode[ModeCount]{0};
RectangleStruct TriggerDebugPageDown{ 0 };
RectangleStruct TriggerDebugPageUp{ 0 };
RectangleStruct TriggerDebugDetailed{ 0 };
RectangleStruct TriggerDebugSort{ 0 };
RectangleStruct TriggerDebugSearch{ 0 };
RectangleStruct TriggerDebugEnableModified{ 0 };

TriggerRuntimeStore<TriggerClass*, TriggerClassExt> TriggerStore(DESTROYED_TRIGGERS_MAX);
std::vector<TriggerListEntry> SortedAllTriggers;
TriggerSort LastSortedType = Raw;
bool bTriggerCacheDirty = true;

/// Text the search box matches against: "ID (Name)". Empty when the type is incomplete.
static std::wstring GetTriggerSearchText(TriggerTypeClass* pType)
{
	if (!pType || !pType->ID || !pType->Name)
		return {};

	return A2W(Format("%s (%s)", pType->get_ID(), pType->Name).c_str());
}

void GetEventCount(TEventClass* pEvent, int& count)
{
	for (auto pCurrent = pEvent; pCurrent; pCurrent = pCurrent->NextEvent)
		++count;
}

void SortTriggerArray(TriggerSort sortType)
{
	bool needsSearchUpdate = false;

	if (bTriggerDebugEdited && !MessageListClass::Instance.HasEditFocus() && SearchPattern != MessageListClass::Instance.GetEditBuffer())
	{
		bTriggerDebugEdited = false;
		CurrentPage = 0;
		SearchPattern = MessageListClass::Instance.GetEditBuffer();
		needsSearchUpdate = true;
	}

	if (!bTriggerCacheDirty && !needsSearchUpdate && sortType == LastSortedType)
		return;

	if (needsSearchUpdate || bTriggerCacheDirty || SortedAllTriggers.empty())
	{
		SortedAllTriggers.clear();

		for (int i = 0; i < TriggerClass::Array.Count; i++)
			SortedAllTriggers.push_back(TriggerListEntry{ TriggerClass::Array.GetItem(i) });

		for (const auto& ext : TriggerStore.Destroyed())
			SortedAllTriggers.push_back(TriggerListEntry{ nullptr, ext });

		if (!SearchPattern.empty())
			SortedAllTriggers = FilterBySearch(SortedAllTriggers, SearchPattern,
				[](const TriggerListEntry& entry) { return GetTriggerSearchText(entry.GetType()); });

		bTriggerCacheDirty = false;
	}

	LastSortedType = sortType;

	switch (sortType)
	{
	case Raw:
		break;
	case ByID:
		std::sort(SortedAllTriggers.begin(), SortedAllTriggers.end(),
			[](const TriggerListEntry& lhs, const TriggerListEntry& rhs) {
				return TriggerTextLess(lhs.GetID(), rhs.GetID());
			});
		break;
	case ByName:
		std::sort(SortedAllTriggers.begin(), SortedAllTriggers.end(),
			[](const TriggerListEntry& lhs, const TriggerListEntry& rhs) {
				return TriggerTextLess(lhs.GetName(), rhs.GetName());
			});
		break;
	case ByTimeLeft:
		std::sort(SortedAllTriggers.begin(), SortedAllTriggers.end(),
			[](const TriggerListEntry& lhs, const TriggerListEntry& rhs) {
				return lhs.GetTimeLeft() < rhs.GetTimeLeft();
			});
		break;
	case ByLastExecuted:
		std::sort(SortedAllTriggers.begin(), SortedAllTriggers.end(),
			[](const TriggerListEntry& lhs, const TriggerListEntry& rhs) {
				return lhs.GetLastExecuted() > rhs.GetLastExecuted();
			});
		break;
	case ByDestroyed:
		std::sort(SortedAllTriggers.begin(), SortedAllTriggers.end(),
			[](const TriggerListEntry& lhs, const TriggerListEntry& rhs) {
				return lhs.GetDestroyedFrame() < rhs.GetDestroyedFrame();
			});
		break;
	default:
		break;
	}
}

void TriggerInfoClass::Execute(WWKey eInput) const
{
	auto DumpAllTrigger = [](TriggerClass* pTrigger) -> void {
		if (pTrigger) {
			Log("[Trigger Info]     Trigger: %s (%s), %s\n", pTrigger->Type->get_ID(), pTrigger->Type->Name, pTrigger->Enabled ? "Enabled" : "Disabled");
		}
		};
	auto DumpTrigger = [](auto self, TriggerClass* pTrigger, int counter) -> void {
		if (pTrigger) {
			Log("[Trigger Info]         Trigger: %s (%s), %s\n", pTrigger->Type->get_ID(), pTrigger->Type->Name, pTrigger->Enabled ? "Enabled" : "Disabled");
			self(self, pTrigger->NextTrigger, counter + 1);
		}
		};
	auto DumpTag = [DumpTrigger](TagClass* pTag) {
		if (pTag) {
			Log("[Trigger Info]     Tag: %s (%s)\n", pTag->Type->get_ID(), pTag->Type->Name);
			DumpTrigger(DumpTrigger, pTag->FirstTrigger, 0);
		}
		};
	auto DumpTags = [DumpTag](DynamicVectorClass<TagClass*>* tagArray) {
		for (int i = 0; i < tagArray->Count; i++) {
			DumpTag(tagArray->GetItem(i));
		}
		};

	Log("[Trigger Info] ================== Array_Logic ==================\n");
	DumpTags(&TagClass::Array);
	Log("[Trigger Info] ================== Array_House ==================\n");
	for (int i = 0; i < HouseClass::Array.Count; i++) {
		if (auto pHouse = HouseClass::Array.GetItem(i)) {
			if (pHouse->RelatedTags.Count > 0) {
				Log("[Trigger Info] %s (%s):\n", pHouse->get_ID(), pHouse->PlainName);
				DumpTags(&pHouse->RelatedTags);
			}
		}
	}
	Log("[Trigger Info] ================== Array_Object ==================\n");
	std::map<TagClass*, std::vector<TechnoClass*>> ObjectTags;
	for (auto pTechno : TechnoClass::Array) {
		if (pTechno->AttachedTag) {
			ObjectTags[pTechno->AttachedTag].push_back(pTechno);
		}
	}
	for (auto& objTag : ObjectTags) {
		for (auto& pTechno : objTag.second) {
			auto pType = pTechno->GetTechnoType();
			Log("[Trigger Info] %s, UID: %d", pType->ID, (int)pTechno->UniqueID);
			if (pTechno->IsOnMap && !pTechno->InLimbo && pTechno->IsAlive) {
				Log(", Location: (%d, %d):\n", (int)pTechno->GetMapCoords().X, (int)pTechno->GetMapCoords().Y);
			}
			else
				Log(":\n");
		}
		DumpTag(objTag.first);
	}
	Log("[Trigger Info] ================== Array_Cell ==================\n");
	std::map<TagClass*, std::vector<CellStruct>> CellTags;
	for (int i = 0; i < MapClass::Instance.TaggedCells.Count; i++) {
		auto mapCoord = MapClass::Instance.TaggedCells.GetItem(i);
		if (auto pCell = MapClass::Instance.TryGetCellAt(mapCoord)) {
			if (pCell->AttachedTag) {
				bool add = true;
				for (auto& mp : CellTags[pCell->AttachedTag]) {
					if (mp == pCell->MapCoords) {
						add = false;
					}
				}
				if (add) {
					CellTags[pCell->AttachedTag].push_back(pCell->MapCoords);
				}
			}
		}
	}
	for (auto& cellTag : CellTags) {
		for (auto& mapCoord : cellTag.second) {
			Log("[Trigger Info] Location: (%d, %d):\n", mapCoord.X, mapCoord.Y);
		}
		DumpTag(cellTag.first);
	}
	Log("[Trigger Info] ================== All_Triggers ==================\n");
	for (int i = 0; i < TriggerClass::Array.Count; i++) {
		if (auto trigger = TriggerClass::Array.GetItem(i)) {
			DumpAllTrigger(trigger);
		}
	}

	Message(L"Trigger Info Dumped");
}

void TriggerExecuteLogClass::Execute(WWKey eInput) const
{
	bTriggerExecuteLog = !bTriggerExecuteLog;
}

void TriggerDebugClass::Execute(WWKey eInput) const
{
	bTriggerDebug = !bTriggerDebug;
}

void TriggerDebugPageUpClass::Execute(WWKey eInput) const
{
	if (bTriggerDebug && CurrentPage > 0)
	{
		CurrentPage--;
	}
}

void TriggerDebugPageDownClass::Execute(WWKey eInput) const
{
	if (bTriggerDebug && !bTriggerDebugPageEnd)
	{
		CurrentPage++;
	}
}

static void ProcessActions(TActionClass* pAction, TriggerClass* pTrigger, int counter)
{
	if (pAction) {
		switch (Mode)
		{
		case ForceRun:
		{
			HouseClass* pHouse = nullptr;
			if (pTrigger->Type && pTrigger->Type->House)
				pHouse = HouseClass::FindByCountryIndex(pTrigger->Type->House->ArrayIndex);
			pAction->Execute(pHouse, NULL, pTrigger, CellStruct{ 0,0 });
			break;
		}
		case Enable:
		case Disable:
		default:
			break;
		}

		ProcessActions(pAction->NextAction, pTrigger, counter + 1);
	}
}

void ProcessTriggers(TriggerClass* pTrigger)
{
	if (pTrigger) {
		switch (Mode)
		{
		case ForceRun:
		{
			if (pTrigger->Type && pTrigger->Type->House)
				ProcessActions(pTrigger->Type->FirstAction, pTrigger, 0);

			auto& ext = TriggerStore.Get(pTrigger);
			ext.LastExecutedFrame = Unsorted::CurrentFrame;
			ext.ExecutedCount++;

			if (pTrigger->Type && pTrigger->Type->Name)
				Message(L"Executed trigger <%s>", A2W(pTrigger->Type->Name).c_str());
			break;
		}
		case Enable:
		{
			pTrigger->Enable();
			auto& ext = TriggerStore.Get(pTrigger);
			if (ext.ResetTimer > -1)
			{
				pTrigger->Timer.TimeLeft = ext.ResetTimer;
				ext.ResetTimer = -1;
			}
			bTriggerCacheDirty = true;
			if (pTrigger->Type && pTrigger->Type->Name)
				Message(L"Enabled trigger <%s>", A2W(pTrigger->Type->Name).c_str());
			break;
		}
		case Disable:
			pTrigger->Disable();
			bTriggerCacheDirty = true;
			if (pTrigger->Type && pTrigger->Type->Name)
				Message(L"Disabled trigger <%s>", A2W(pTrigger->Type->Name).c_str());
			break;
		case Destroy:
			pTrigger->Destroy();
			if (pTrigger->Type && pTrigger->Type->Name)
				Message(L"Destroyed trigger <%s>", A2W(pTrigger->Type->Name).c_str());
			break;
		case ChangeTimer:
			if (pTrigger->Enabled)
			{
				int elapsed = pTrigger->Timer.TimeLeft - pTrigger->Timer.GetTimeLeft();
				pTrigger->Timer.TimeLeft = ChangedTimer + elapsed;
			}
			else
			{
				pTrigger->Timer.TimeLeft = ChangedTimer;
				TriggerStore.Get(pTrigger).ResetTimer = ChangedTimer;
			}
			if (pTrigger->Type && pTrigger->Type->Name)
				Message(L"Set trigger <%s> timer to %d", A2W(pTrigger->Type->Name).c_str(), ChangedTimer);
			break;
		default:
			break;
		}
	}
}

void DrawTriggerDebug()
{
	// Draws one trigger row and stores its click rectangle. The page size below
	// already guarantees that every row of the page fits on the screen.
	auto DrawText = [](const wchar_t* string, int offsetX, int& offsetY, int color, int index) {
		TriggerDebugRect[index] = DrawOverlayLine(string, offsetX, offsetY, color);
	};

	SortTriggerArray(Sort);
	int DisplayX = TriggerDebugStartX;
	int DisplayY = TriggerDebugStartY;

	if (DisplayX < 0)
	{
		auto w = DSurface::Composite->GetWidth();
		DisplayX = w + DisplayX;
	}
	if (DisplayY < 0)
	{
		auto h = DSurface::Composite->GetHeight();
		DisplayY = h + DisplayY;
	}

	for (int i = 0; i < RECT_COUNT; ++i)
	{
		TriggerDebugRect[i] = { 0,0,0,0 };
	}

	if (bTriggerDebugTimerEdited && !MessageListClass::Instance.HasEditFocus())
	{
		bTriggerDebugTimerEdited = false;
		ChangedTimer = _wtoi(MessageListClass::Instance.GetEditBuffer());
	}

	const wchar_t* pageUp = L"Page Up";
	const wchar_t* pageDown = L"Page Down";
	const wchar_t* Detail = L"Details";
	std::wstring SortType = L"Sort: ";
	switch (Sort)
	{
	case Raw:
		SortType += L"Raw";
		break;
	case ByID:
		SortType += L"ID";
		break;
	case ByName:
		SortType += L"Name";
		break;
	case ByTimeLeft:
		SortType += L"Frame Left";
		break;
	case ByLastExecuted:
		SortType += L"Last Executed";
		break;
	case ByDestroyed:
		SortType += L"Expired";
		break;
	default:
		break;
	}
	const wchar_t* Search = L"Search";
	const wchar_t* EnableChanged = L"Enable Timer-modified";
	int upRight = 0;

	upRight = DrawTextButton(pageUp, DisplayX, DisplayY, COLOR_WHITE, TriggerDebugPageUp);
	upRight = DrawTextButton(pageDown, upRight + 10, DisplayY, COLOR_WHITE, TriggerDebugPageDown);
	upRight = DrawTextButton(Detail, upRight + 10, DisplayY,
		bTriggerDebugDetailed ? COLOR_RED : COLOR_WHITE, TriggerDebugDetailed);
	upRight = DrawTextButton(SortType.c_str(), upRight + 10, DisplayY, COLOR_WHITE, TriggerDebugSort);
	upRight = DrawTextButton(Search, upRight + 10, DisplayY, COLOR_WHITE, TriggerDebugSearch);
	upRight = DrawTextButton(EnableChanged, upRight + 10, DisplayY, COLOR_WHITE, TriggerDebugEnableModified);

	const wchar_t* Modes[ModeCount] =
	{
		L"Run", L"Enable", L"Disable", L"Destroy", L"Set Timer"
	};
	int modeY = DisplayY + TEXT_LINE_HEIGHT;
	int modesRight = DisplayX;
	for (int i = 0; i < ModeCount; ++i)
	{
		int color = ((int)Mode == i) ? COLOR_RED : COLOR_WHITE;
		modesRight = DrawTextButton(Modes[i], (i > 0) ? modesRight + 10 : DisplayX, modeY, color, TriggerDebugMode[i]);
	}

	DisplayY += TEXT_LINE_HEIGHT * 2;

	// Rows per page depend on the screen height and on the panel position, so
	// they are recomputed every frame. A fixed capacity would page for the
	// wrong number of entries.
	const int surfH = DSurface::Composite->GetHeight();
	PageTriggerCount = std::clamp((surfH - DisplayY - TRIGGER_PANEL_BOTTOM_MARGIN) / TEXT_LINE_HEIGHT, 1, RECT_COUNT);

	const TriggerPage page = GetTriggerPage((int)SortedAllTriggers.size(), PageTriggerCount, CurrentPage);
	CurrentPage = page.index;
	bTriggerDebugPageEnd = page.atEnd;

	// One text and one wide buffer for the whole list: clear keeps their
	// storage, so a row stops allocating after the first frames.
	std::string text;
	std::wstring wtext;

	for (int i = page.first; i < page.end; i++) {
		text.clear();
		bool enabled = false;
		auto& obj = SortedAllTriggers[i];
		if (auto trigger = obj.pTrigger)
		{
			// Read only: drawing must not add an entry to the map. An untracked
			// trigger shows the default values of TriggerClassExt.
			const TriggerClassExt noExt;
			const auto* pExt = TriggerStore.Find(trigger);
			const auto& ext = pExt ? *pExt : noExt;
			enabled = trigger->Enabled;
			AppendFormat(text, "%s (%s)", trigger->Type->get_ID(), trigger->Type->Name);
			if (bTriggerDebugDetailed)
			{
				int timeLeft = trigger->Enabled ? trigger->Timer.GetTimeLeft() : trigger->Timer.TimeLeft;
				if (timeLeft > 0)
				{
					AppendFormat(text, ", Frame Left(s): %d(%ds)", timeLeft, FRAMES_TO_SECONDS(timeLeft));
					if (ext.ResetTimer > -1)
						text += " (Modified)";
				}
				int lastExecutedFrame = ext.LastExecutedFrame;
				if (lastExecutedFrame > -1)
				{
					AppendFormat(text, ", Last Executed Frame(s): %d(%ds)", lastExecutedFrame, FRAMES_TO_SECONDS(lastExecutedFrame));
				}
				int executedCount = ext.ExecutedCount;
				if (executedCount > 0)
				{
					AppendFormat(text, ", Execute Count: %d", executedCount);
				}
				if (trigger->Enabled && !ext.OccuredEvents.empty())
				{
					// The event mask is 32 bits wide, so a trigger has at most 32
					// conditions. They are shown last first, so collect them first.
					std::array<int, 32> kinds{};
					size_t kindCount = 0;

					for (auto pEvent = trigger->Type->FirstEvent; pEvent && kindCount < kinds.size(); pEvent = pEvent->NextEvent)
						kinds[kindCount++] = (int)pEvent->EventKind;

					// Never read past the tracked state.
					kindCount = std::min(kindCount, ext.OccuredEvents.size());

					text += ", Conditions:";
					for (size_t j = kindCount; j > 0; --j)
						AppendFormat(text, " %d[%s]", kinds[j - 1], ext.OccuredEvents[j - 1] ? "@" : "  ");
				}
			}
		}
		else
		{
			const auto& ext = obj.destroyed;
			AppendFormat(text, "<Expired> %s (%s)", ext.Type->get_ID(), ext.Type->Name);
			if (bTriggerDebugDetailed)
			{
				int lastExecutedFrame = ext.LastExecutedFrame;
				if (lastExecutedFrame > -1)
				{
					AppendFormat(text, ", Last Executed Frame(s): %d(%ds)", lastExecutedFrame, FRAMES_TO_SECONDS(lastExecutedFrame));
				}
				int executedCount = ext.ExecutedCount;
				if (executedCount > 0)
				{
					AppendFormat(text, ", Execute Count: %d", executedCount);
				}
				int destroyedFrame = ext.DestroyedFrame;
				if (destroyedFrame > 0)
				{
					AppendFormat(text, ", Expired Frame(s): %d(%ds)", destroyedFrame, FRAMES_TO_SECONDS(destroyedFrame));
				}
			}
		}

		ToWide(text.c_str(), wtext);
		int textColor;
		if (!obj.IsActive())
		{
			textColor = COLOR_TRIGGER_DESTROYED;
		}
		else if (enabled)
		{
			textColor = COLOR_TRIGGER_ENABLED;
		}
		else
		{
			textColor = COLOR_TRIGGER_DISABLED;
		}
		DrawText(wtext.c_str(), DisplayX, DisplayY, textColor, i - page.first);
	}
}

DEFINE_HOOK(0x69300B, ScrollClass_MouseUpdate_SkipMouseActionUpdate, 6)
{
	if (!bTriggerDebug && !bAITriggerDebug)
		return 0;

	enum { SkipGameCode = 0x69301A };
	const Point2D mousePosition = WWMouseClass::Instance->XY1;

	// Handle numpad +/- for weight adjustment
	if (bAITriggerDebug)
		HandleAITriggerDebugNumpad();

	auto isInRect = [&](const RectangleStruct& rect)
		{
			return rect.X <= mousePosition.X && mousePosition.X <= rect.X + rect.Width &&
				rect.Y <= mousePosition.Y && mousePosition.Y <= rect.Y + rect.Height;
		};

	if (bTriggerDebug)
	{
		HoveredTriggerIndex = -100;
		ModeIndex = -1;
		for (int i = 0; i < PageTriggerCount; ++i)
		{
			if (isInRect(TriggerDebugRect[i]))
			{
				HoveredTriggerIndex = i + CurrentPage * PageTriggerCount;
				R->Stack(STACK_OFFS(0x30, -0x24), 0);
				R->EAX(Action::None);
				return SkipGameCode;
			}
		}
		if (isInRect(TriggerDebugPageUp))
		{
			HoveredTriggerIndex = -1;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(TriggerDebugPageDown))
		{
			HoveredTriggerIndex = -2;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(TriggerDebugDetailed))
		{
			HoveredTriggerIndex = -3;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(TriggerDebugSort))
		{
			HoveredTriggerIndex = -4;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(TriggerDebugSearch))
		{
			HoveredTriggerIndex = -5;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(TriggerDebugEnableModified))
		{
			HoveredTriggerIndex = -6;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		for (int i = 0; i < ModeCount; ++i)
		{
			if (isInRect(TriggerDebugMode[i]))
			{
				ModeIndex = i;
				R->Stack(STACK_OFFS(0x30, -0x24), 0);
				R->EAX(Action::None);
				return SkipGameCode;
			}
		}
	}

	if (bAITriggerDebug)
	{
		AITriggerDebugHoveredIndex = -100;
		for (int i = 0; i < AITriggerDebugPageItemCount; ++i)
		{
			if (isInRect(AITriggerDebugRect[i]))
			{
				AITriggerDebugHoveredIndex = i;
				R->Stack(STACK_OFFS(0x30, -0x24), 0);
				R->EAX(Action::None);
				return SkipGameCode;
			}
		}
		if (isInRect(AITriggerDebugPageUp))
		{
			AITriggerDebugHoveredIndex = -1;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(AITriggerDebugPageDown))
		{
			AITriggerDebugHoveredIndex = -2;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		if (isInRect(AITriggerDebugHouseLeft))
		{
			AITriggerDebugHoveredIndex = -3;
			R->Stack(STACK_OFFS(0x30, -0x24), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
	}

	return 0;
}

DEFINE_HOOK(0x6931A5, ScrollClass_WindowsProcedure_PressLeftMouseButton, 6)
{
	enum { SkipGameCode = 0x6931B4 };

	if (bTriggerDebug)
	{
		if (HoveredTriggerIndex >= 0)
		{
			if (HoveredTriggerIndex < (int)SortedAllTriggers.size())
			{
				auto& obj = SortedAllTriggers[HoveredTriggerIndex];
				if (auto pTrigger = obj.pTrigger)
				{
					ProcessTriggers(pTrigger);
				}
				else
				{
					const auto& ext = obj.destroyed;
					if (ext.Type)
					{
						switch (Mode)
						{
						case ForceRun:
						{
							auto newTrigger = TriggerClass::GetInstance(ext.Type);
							if (newTrigger)
							{
								ProcessTriggers(newTrigger);
								newTrigger->Destroy();
							}
							break;
						}
						case Enable:
						case Disable:
						case Destroy:
						case ChangeTimer:
						default:
							break;
						}
					}
				}
			}
			bPressedInButtonsLayer = true;
			R->Stack(STACK_OFFS(0x28, 0x8), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
		else if (HoveredTriggerIndex > -100)
		{
			switch (HoveredTriggerIndex)
			{
			case -1:
			{
				if (CurrentPage > 0)
				{
					CurrentPage--;
				}
				break;
			}
			case -2:
			{
				if (!bTriggerDebugPageEnd)
				{
					CurrentPage++;
				}
				break;
			}
			case -3:
			{
				bTriggerDebugDetailed = !bTriggerDebugDetailed;
				break;
			}
			case -4:
			{
				Sort = TriggerSort(Sort + 1);
				if (Sort == end)
					Sort = Raw;
				break;
			}
			case -5:
			{
				if (!MessageListClass::Instance.HasEditFocus())
				{
					MessageListClass::Instance.RemoveEdit();
					MessageListClass::Instance.AddEdit(0, TextPrintType::BrightColor, L"");
					bTriggerDebugEdited = true;
				}
				break;
			}
			case -6:
			{
				for (int i = 0; i < TriggerClass::Array.Count; i++) {
					auto pTrigger = TriggerClass::Array.GetItem(i);
					auto& ext = TriggerStore.Get(pTrigger);
					if (ext.ResetTimer > -1)
					{
						pTrigger->Enable();
						pTrigger->Timer.TimeLeft = ext.ResetTimer;
						ext.ResetTimer = -1;
					}
				}
				Message(L"Enabled all triggers with modified timer");
				break;
			}
			default:
				break;
			}
			bPressedInButtonsLayer = true;
			R->Stack(STACK_OFFS(0x28, 0x8), 0);
			R->EAX(Action::None);
		}
		else if (ModeIndex > -1)
		{
			Mode = CurrentMode(ModeIndex);
			bPressedInButtonsLayer = true;
			if (Mode == ChangeTimer && !MessageListClass::Instance.HasEditFocus())
			{
				MessageListClass::Instance.RemoveEdit();
				MessageListClass::Instance.AddEdit(0, TextPrintType::BrightColor, L"");
				bTriggerDebugTimerEdited = true;
			}
			R->Stack(STACK_OFFS(0x28, 0x8), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
	}

	if (bAITriggerDebug)
	{
		if (AITriggerDebugHoveredIndex != -100)
		{
			HandleAITriggerDebugClick();
			bPressedInButtonsLayer = true;
			R->Stack(STACK_OFFS(0x28, 0x8), 0);
			R->EAX(Action::None);
			return SkipGameCode;
		}
	}

	return 0;
}

DEFINE_HOOK(0x693268, ScrollClass_WindowsProcedure_ReleaseLeftMouseButton, 5)
{
	enum { SkipGameCode = 0x693276 };

	if (bPressedInButtonsLayer)
	{
		bPressedInButtonsLayer = false;
		R->Stack(STACK_OFFS(0x28, 0x8), 0);
		R->EAX(Action::None);
		return SkipGameCode;
	}

	return 0;
}

DEFINE_HOOK(0x692F85, ScrollClass_MouseUpdate_SkipMouseLongPress, 7)
{
	enum { CheckMousePress = 0x692F8E, CheckMouseNoPress = 0x692FDC };

	GET(ScrollClass*, pThis, EBX);

	return (pThis->unknown_byte_554A && !bPressedInButtonsLayer) ? CheckMousePress : CheckMouseNoPress;
}

DEFINE_HOOK(0x6851F0, Logic_Init, 5)
{
	CurrentPage = 0;
	PageTriggerCount = RECT_COUNT;
	TriggerStore.Clear();
	SortedAllTriggers.clear();
	bTriggerCacheDirty = true;
	LastSortedType = Raw;
	return 0;
}

DEFINE_HOOK(0x7265D1, TriggerClass_FireActions, 5)
{
	GET(TriggerClass*, pTrigger, EDI);
	auto& ext = TriggerStore.Get(pTrigger);
	ext.LastExecutedFrame = Unsorted::CurrentFrame;
	ext.ExecutedCount++;

	if (bTriggerExecuteLog && pTrigger->Type)
	{
		Log("[Trigger Execute] Frame: %d, Trigger: %s (%s)\n",
			Unsorted::CurrentFrame, pTrigger->Type->get_ID(), pTrigger->Type->Name);
	}

	return 0;
}

DEFINE_HOOK(0x7264C0, TriggerClass_RegisterEvent_Clear, 7)
{
	GET(TriggerClass*, pThis, ECX);
	auto& events = TriggerStore.Get(pThis).OccuredEvents;
	events.clear();

	int count = 0;
	GetEventCount(pThis->Type->FirstEvent, count);
	events.resize(count);
	return 0;
}

DEFINE_HOOK(0x726564, TriggerClass_RegisterEvent_Record, 6)
{
	GET(TriggerClass*, pThis, ESI);
	const unsigned int eventBit = (unsigned int)R->EBP();
	if (eventBit == 0)
		return 0;

	// Lowest set bit: a mask with several bits set still maps to one condition.
	const unsigned int index = std::countr_zero(eventBit);
	auto& events = TriggerStore.Get(pThis).OccuredEvents;
	if (index < events.size())
		events[index] = true;

	return 0;
}

DEFINE_HOOK(0x726720, TriggerClass_Destroy, 7)
{
	GET(TriggerClass*, pThis, ECX);

	// The engine frees the TriggerClass right after this hook. Move the runtime
	// data out, then drop the entry so no key points to freed memory. A trigger
	// can be destroyed without ever being tracked; Take handles that case.
	TriggerClassExt data;
	TriggerStore.Take(pThis, data);

	data.DestroyedFrame = Unsorted::CurrentFrame;
	data.Type = pThis->Type;
	TriggerStore.PushDestroyed(std::move(data));

	bTriggerCacheDirty = true;
	return 0;
}
