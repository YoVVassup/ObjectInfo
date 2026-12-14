#include "Common.h"
#include "AITriggerListFilter.h"
#include "DisplayValues.h"
#include "AITriggerRules.h"
#include "AITriggerRowText.h"
#include "RulesClass.h"
#include "TriggerPaging.h"
#include <WWMouseClass.h>

// The panel names the game's AI enums through Ai* values. Every enumerator is
// compared, so a reordered value in the middle also stops the build.
constexpr bool MirroredAiEnumsAgree()
{
	return (int)AITriggerCondition::Pool == (int)AiConditionKind::Pool
		&& (int)AITriggerCondition::AIOwns == (int)AiConditionKind::AIOwns
		&& (int)AITriggerCondition::EnemyOwns == (int)AiConditionKind::EnemyOwns
		&& (int)AITriggerCondition::EnemyYellowPowe == (int)AiConditionKind::EnemyYellowPower
		&& (int)AITriggerCondition::EnemyRedPower == (int)AiConditionKind::EnemyRedPower
		&& (int)AITriggerCondition::EnemyCashExceeds == (int)AiConditionKind::EnemyCashExceeds
		&& (int)AITriggerCondition::IronCharged == (int)AiConditionKind::IronCharged
		&& (int)AITriggerCondition::ChronoCharged == (int)AiConditionKind::ChronoCharged
		&& (int)AITriggerCondition::NeutralOwns == (int)AiConditionKind::NeutralOwns
		&& (int)AITriggerHouseType::None == (int)AiHouseScope::None
		&& (int)AITriggerHouseType::Single == (int)AiHouseScope::Single
		&& (int)AITriggerHouseType::Any == (int)AiHouseScope::Any
		&& (int)AITriggerConditionComparatorType::Less == (int)AiComparatorKind::Less
		&& (int)AITriggerConditionComparatorType::LessOrEqual == (int)AiComparatorKind::LessOrEqual
		&& (int)AITriggerConditionComparatorType::Equal == (int)AiComparatorKind::Equal
		&& (int)AITriggerConditionComparatorType::GreaterOrEqual == (int)AiComparatorKind::GreaterOrEqual
		&& (int)AITriggerConditionComparatorType::Greater == (int)AiComparatorKind::Greater
		&& (int)AITriggerConditionComparatorType::NotEqual == (int)AiComparatorKind::NotEqual;
}
static_assert(MirroredAiEnumsAgree(), "AITriggerRules.h no longer matches the game enums");

bool bAITriggerDebug = false;
int AITriggerDebugHoveredRow = -1;
AITriggerButton AITriggerHoveredButton = AITriggerButton::None;
int AITriggerDebugPage = 0;
int AITriggerDebugSelectedHouse = -1;
int AITriggerDebugPageItemCount = 0;

RectangleStruct AITriggerDebugRect[AI_TRIGGER_RECT_COUNT]{0};
RectangleStruct AITriggerDebugPageUp{0};
RectangleStruct AITriggerDebugPageDown{0};
RectangleStruct AITriggerDebugHouseLeft{0};

int AITriggerDebugStartX = -780;
int AITriggerDebugStartY = 180;
static const int AITriggerDebugPerPage = 30;

// Cached filtered triggers to avoid O(N) rescan on every click
static std::vector<AITriggerTypeClass*> sFilteredTriggers;
static int sFilteredHouseIndex = AiTriggerCacheEmpty;
static int sFilteredHouseCount = -1; // house count the cache was built for

// Column widths
static const int COL_STATUS = 15;
static const int COL_ID = 90;
static constexpr int COL_ID_CHARS = 12; // how much of an ID fits the column
static const int COL_NAME = 190;
static const int COL_CONDITION = 180;
static const int COL_WEIGHT = 90;
static const int COL_TL = 30;
static const int COL_TEAM = 185;
static const int TOTAL_WIDTH = COL_STATUS + COL_ID + COL_NAME + COL_CONDITION + COL_WEIGHT + COL_TL + COL_TEAM;

// Marquee state
static const int MARQUEE_SPEED = 3;
static const int BOTTOM_MARGIN = 10;
static int AITriggerDebugMarqueeOffset = 0;
static int AITriggerDebugMarqueeTimer = 0;

static void GetAIHouses(std::vector<HouseClass*>& out);
static int GetTotalRelevantTriggers(const std::vector<HouseClass*>& aiHouses, int selectedHouse);

void AITriggerDebugClass::Execute(WWKey eInput) const
{
	bAITriggerDebug = !bAITriggerDebug;
	if (bAITriggerDebug)
	{
		AITriggerDebugPage = 0;
		AITriggerDebugSelectedHouse = -1;
		sFilteredHouseIndex = AiTriggerCacheEmpty;
		AITriggerDebugMarqueeOffset = 0;
		AITriggerDebugMarqueeTimer = 0;
	}
}

void AITriggerDebugPageUpClass::Execute(WWKey eInput) const
{
	if (bAITriggerDebug)
	{
		AITriggerDebugMarqueeOffset = 0;
		std::vector<HouseClass*> aiHouses;
		GetAIHouses(aiHouses);
		const int total = GetTotalRelevantTriggers(aiHouses, AITriggerDebugSelectedHouse);
		AITriggerDebugPage = AiPageAfterStep(AITriggerDebugPage, false, total, AITriggerDebugPerPage);
	}
}

void AITriggerDebugPageDownClass::Execute(WWKey eInput) const
{
	if (bAITriggerDebug)
	{
		AITriggerDebugMarqueeOffset = 0;
		std::vector<HouseClass*> aiHouses;
		GetAIHouses(aiHouses);
		const int total = GetTotalRelevantTriggers(aiHouses, AITriggerDebugSelectedHouse);
		AITriggerDebugPage = AiPageAfterStep(AITriggerDebugPage, true, total, AITriggerDebugPerPage);
	}
}

static const char* GetSideName(int sideIndex)
{
	if (sideIndex == 0)
		return "All";

	const int index = AiSideArrayIndex(sideIndex, SideClass::Array.Count);
	return index >= 0 ? SideClass::Array.GetItem(index)->get_ID() : "Unknown";
}

static HouseClass* FindEnemyHouse(HouseClass* pHouse)
{
	if (!pHouse || pHouse->Defeated)
		return nullptr;

	int bestAnger = -1;
	HouseClass* pBestEnemy = nullptr;

	for (int i = 0; i < HouseClass::Array.Count; i++)
	{
		auto pOther = HouseClass::Array.GetItem(i);
		AiHouseFacts facts{
			.present = pOther != nullptr,
			.defeated = pOther && pOther->Defeated,
			.sameHouse = pOther == pHouse };

		// Most houses leave here without a call into the engine.
		if (!AiHouseWorthChecking(facts))
			continue;

		// The remaining facts cost a call each, so they are read one at a time,
		// in the order the panel always used, and a rejecting fact ends the turn.
		facts.observer = pOther->IsObserver();
		if (facts.observer)
			continue;

		facts.multiplayPassive = pOther->Type && pOther->Type->MultiplayPassive;
		if (facts.multiplayPassive)
			continue;

		facts.allied = pHouse->IsAlliedWith(pOther);
		if (!AiHouseIsEnemyCandidate(facts))
			continue;

		for (auto& node : pHouse->AngerNodes)
		{
			if (node.House == pOther && node.AngerLevel > bestAnger)
			{
				bestAnger = node.AngerLevel;
				pBestEnemy = pOther;
			}
		}
	}

	return pBestEnemy;
}

static HouseClass* FindCivilianHouse()
{
	for (int i = 0; i < HouseClass::Array.Count; i++)
	{
		auto pHouse = HouseClass::Array.GetItem(i);
		if (!pHouse || pHouse->Defeated)
			continue;

		const AiHouseFacts facts{
			.present = true,
			.multiplayPassive = pHouse->Type && pHouse->Type->MultiplayPassive };

		if (AiHouseIsCivilian(facts))
			return pHouse;
	}
	return nullptr;
}

// One place for the filter facts, so the eligibility check and the detailed
// view cannot drift apart. The minimum base defense count comes from the rules
// for this house's AI difficulty (hard -> easy, like the rules list).
struct AiTriggerFilterContext
{
	int minimumBaseDefenseTeams = 0;
	AiTriggerFilterFacts facts{};
};

static AiTriggerFilterContext MakeAiTriggerFilterContext(AITriggerTypeClass* pTrigger, HouseClass* pHouse)
{
	AiTriggerFilterContext context;

	if (pHouse && RulesClass::Instance)
	{
		const int aiDifficulty = (int)pHouse->AIDifficulty;
		const auto& minimums = RulesClass::Instance->MinimumAIDefensiveTeams;
		if (aiDifficulty >= 0 && aiDifficulty < (int)minimums.Count)
			context.minimumBaseDefenseTeams = minimums[aiDifficulty];
	}

	if (pTrigger && pHouse)
	{
		context.facts = {
			.isEnabled = pTrigger->IsEnabled,
			.weightCurrent = pTrigger->Weight_Current,
			.isGlobal = pTrigger->IsGlobal != 0,
			.ignoreGlobalAITriggers = ScenarioClass::Instance && ScenarioClass::Instance->IgnoreGlobalAITriggers,
			.nonCampaignMode = !SessionClass::IsCampaign(),
			.isForSkirmish = pTrigger->IsForSkirmish != 0,
			.isBaseDefense = pTrigger->IsForBaseDefense != 0,
			.baseDefenseTeamCount = pHouse->BaseDefenseTeamCount,
			.minimumBaseDefenseTeamCount = context.minimumBaseDefenseTeams };
	}

	return context;
}

static bool IsTriggerEligibleForHouse(AITriggerTypeClass* pTrigger, HouseClass* pHouse)
{
	if (!pTrigger || !pHouse)
		return false;

	// The target house follows the condition. A pool condition has no target;
	// the engine still applies the owner, side, tech level and difficulty
	// filters before it returns true.
	const AiConditionInfo condition = AiConditionInfoFor((int)pTrigger->ConditionType);
	HouseClass* pTargetHouse = nullptr;
	switch (condition.target)
	{
	case AiConditionTarget::None:    pTargetHouse = nullptr; break;
	case AiConditionTarget::Enemy:   pTargetHouse = FindEnemyHouse(pHouse); break;
	case AiConditionTarget::Self:    pTargetHouse = pHouse; break;
	case AiConditionTarget::Neutral: pTargetHouse = FindCivilianHouse(); break;
	default:                         return false;
	}

	// Conditions that need a house are not met when that house is missing.
	if (condition.target != AiConditionTarget::None && !pTargetHouse)
		return false;

	const AiTriggerFilterContext filterContext = MakeAiTriggerFilterContext(pTrigger, pHouse);

	if (condition.target != AiConditionTarget::None)
	{
		if (!pTargetHouse || !pTrigger->ConditionMet(pHouse, pTargetHouse, false))
			return false;
	}

	if (!AiTriggerPassesFilters(filterContext.facts))
		return false;

	return true;
}

static bool IsTriggerRelevantForHouse(AITriggerTypeClass* pTrigger, HouseClass* pHouse)
{
	// Only the Single scope reads the house type list.
	const bool single = pTrigger->OwnerHouseType == AITriggerHouseType::Single;
	const bool indexInRange = single && pTrigger->HouseIndex >= 0 && pTrigger->HouseIndex < HouseTypeClass::Array.Count;
	auto pHouseType = indexInRange ? HouseTypeClass::Array.GetItem(pTrigger->HouseIndex) : nullptr;

	return AiTriggerMatchesHouse((int)pTrigger->OwnerHouseType,
		pHouseType && pHouse->Type == pHouseType, pTrigger->SideIndex, pHouse->Type ? pHouse->Type->SideIndex : -1);
}

static bool IsHouseAIControlled(HouseClass* pHouse)
{
	if (!pHouse || pHouse->Defeated)
		return false;

	const AiHouseFacts facts{
		.present = true,
		.humanControlled = pHouse->IsControlledByHuman() };

	return AiHouseIsListed(facts);
}

static void GetAIHouses(std::vector<HouseClass*>& out)
{
	for (int i = 0; i < HouseClass::Array.Count; i++)
	{
		auto pHouse = HouseClass::Array.GetItem(i);
		if (IsHouseAIControlled(pHouse))
			out.push_back(pHouse);
	}
}

static void RebuildFilteredCache(const std::vector<HouseClass*>& aiHouses, int selectedHouse)
{
	const int houseCount = (int)aiHouses.size();
	if (AiTriggerCacheIsValid(sFilteredHouseIndex, sFilteredHouseCount, selectedHouse, houseCount))
		return;

	sFilteredTriggers.clear();
	sFilteredHouseIndex = selectedHouse;
	sFilteredHouseCount = houseCount;

	for (int i = 0; i < AITriggerTypeClass::Array.Count; i++)
	{
		auto pTrigger = AITriggerTypeClass::Array.GetItem(i);
		if (!pTrigger)
			continue;

		const bool belongs = AiTriggerBelongsToHouseList(selectedHouse, (int)aiHouses.size(),
			[&](int house) { return IsTriggerRelevantForHouse(pTrigger, aiHouses[house]); });

		if (belongs)
			sFilteredTriggers.push_back(pTrigger);
	}
}

static int GetTotalRelevantTriggers(const std::vector<HouseClass*>& aiHouses, int selectedHouse)
{
	RebuildFilteredCache(aiHouses, selectedHouse);
	return (int)sFilteredTriggers.size();
}

/// Refreshes the list and the page at once, without waiting for the panel to
/// draw. The cache key holds the new selection, so the reset of the cache state
/// before this call is not needed.
static void RefreshAfterHouseChange(AiHouseChange change, const std::vector<HouseClass*>& aiHouses)
{
	const int total = GetTotalRelevantTriggers(aiHouses, AITriggerDebugSelectedHouse);
	AITriggerDebugPage = AiPageAfterHouseChange(change, AITriggerDebugPage, total, AITriggerDebugPerPage);
}

/// The trigger under the mouse. The row is page relative, the list is not; the
/// conversion and both range checks live in PanelRowIndex.
static AITriggerTypeClass* GetHoveredAITrigger()
{
	const int index = PanelRowIndex(AITriggerDebugPage, AITriggerDebugPerPage, AITriggerDebugHoveredRow, (int)sFilteredTriggers.size());
	return index < 0 ? nullptr : sFilteredTriggers[index];
}

static int DrawTextInColumn(const wchar_t* text, int x, int y, int maxWidth, int color, bool marquee = false)
{
	if (!text || !*text || maxWidth <= 0)
		return 0;

	auto wanted = GetTextDimensionsCompat(text);
	int textWidth = wanted.Width;

	if (textWidth <= maxWidth)
	{
		DrawTextOutline(text, x, y, color);
		return textWidth;
	}

	if (!marquee)
	{
		// Truncate with ellipsis
		std::wstring truncated(text);
		while (!truncated.empty())
		{
			std::wstring test = truncated + L"...";
			if (GetTextDimensionsCompat(test.c_str()).Width <= maxWidth)
			{
				DrawTextOutline(test.c_str(), x, y, color);
				return maxWidth;
			}
			truncated.pop_back();
		}
		DrawTextOutline(text, x, y, color);
		return textWidth;
	}

	// Marquee mode - scroll text within column bounds
	int scrollPos = AITriggerDebugMarqueeOffset % (textWidth + 20);

	// Create text with padding for seamless loop
	std::wstring padded = std::wstring(text) + L"                    " + std::wstring(text);

	// Calculate visible portion
	if (scrollPos < (int)padded.size())
	{
		// Find how many characters fit
		std::wstring visible;
		int accWidth = 0;
		for (size_t i = scrollPos; i < padded.size() && accWidth < maxWidth; i++)
		{
			wchar_t buf[2] = { padded[i], 0 };
			int charW = GetTextDimensionsCompat(buf).Width;
			if (accWidth + charW > maxWidth)
				break;
			visible += padded[i];
			accWidth += charW;
		}
		if (!visible.empty())
			DrawTextOutline(visible.c_str(), x, y, color);
	}

	return maxWidth;
}

void DrawAITriggerDebug()
{
	if (!bAITriggerDebug)
		return;

	const int perPage = AITriggerDebugPerPage;
	int displayX = AITriggerDebugStartX;
	int displayY = AITriggerDebugStartY;

	if (displayX < 0)
	{
		auto w = DSurface::Composite->GetWidth();
		displayX = w + displayX;
	}

	for (int i = 0; i < AI_TRIGGER_RECT_COUNT; ++i)
		AITriggerDebugRect[i] = { 0, 0, 0, 0 };

	// Update marquee timer
	AITriggerDebugMarqueeTimer++;
	if (AITriggerDebugMarqueeTimer >= MARQUEE_SPEED)
	{
		AITriggerDebugMarqueeTimer = 0;
		AITriggerDebugMarqueeOffset++;
	}

	std::vector<HouseClass*> aiHouses;
	GetAIHouses(aiHouses);

	if (aiHouses.empty())
	{
		DrawTextOutline(L"No AI houses found", displayX, displayY, COLOR_WHITE);
		return;
	}

	// House navigation
	std::wstring houseNav;
	if (AITriggerDebugSelectedHouse < 0)
	{
		houseNav = L"< All AI Houses >";
	}
	else
	{
		if (AITriggerDebugSelectedHouse < (int)aiHouses.size())
		{
			auto pHouse = aiHouses[AITriggerDebugSelectedHouse];
			const char* sideName = pHouse->Type ? GetSideName(pHouse->Type->SideIndex + 1) : "Unknown";
			const char* parentName = nullptr;
			if (pHouse->Type)
				parentName = pHouse->Type->ParentCountry;
			// A missing parent name and a parent that is the country itself both
			// leave the arrow out. SameId answers false for a null name.
			if (parentName && !SameId(parentName, pHouse->get_ID()))
				houseNav = A2W(Format("< %s [%s] (%s) -> %s >", pHouse->get_ID(), sideName, pHouse->PlainName, parentName).c_str());
			else
				houseNav = A2W(Format("< %s [%s] (%s) >", pHouse->get_ID(), sideName, pHouse->PlainName).c_str());
		}
		else
		{
			// The selected house left the game: fall back to all houses and keep
			// the page inside the new list right away.
			AITriggerDebugSelectedHouse = -1;
			RefreshAfterHouseChange(AiHouseChange::LeftGame, aiHouses);
			houseNav = L"< All AI Houses >";
		}
	}

	{
		auto wanted = GetTextDimensionsCompat(houseNav.c_str());
		wanted.Height = TEXT_LINE_HEIGHT;
		AITriggerDebugHouseLeft = { displayX, displayY, wanted.Width, wanted.Height };
		DrawTextOutline(houseNav.c_str(), displayX, displayY, COLOR_WHITE);
		displayY += wanted.Height;
	}

	// Page Up/Down
	{
		int upRight = DrawTextButton(L"Page Up", displayX, displayY, COLOR_WHITE, AITriggerDebugPageUp);
		upRight = DrawTextButton(L"Page Down", upRight + 10, displayY, COLOR_WHITE, AITriggerDebugPageDown);

		// Page indicator
		const int total = GetTotalRelevantTriggers(aiHouses, AITriggerDebugSelectedHouse);
		const int totalPages = AiPageCount(total, perPage);
		AITriggerDebugPage = AiClampPage(AITriggerDebugPage, total, perPage);
		std::wstring pageInfo = A2W(Format("Page %d/%d", AITriggerDebugPage + 1, totalPages).c_str());
		DrawTextOutline(pageInfo.c_str(), upRight + 10, displayY, COLOR_PAGE_INFO);

		displayY += TEXT_LINE_HEIGHT;
	}

	// Column header
	{
		struct ColumnDef { const wchar_t* name; int width; };
		static const ColumnDef columns[] = {
			{ L"St", COL_STATUS },
			{ L"ID", COL_ID },
			{ L"Name", COL_NAME },
			{ L"Condition", COL_CONDITION },
			{ L"Weight", COL_WEIGHT },
			{ L"TL", COL_TL },
			{ L"Team", COL_TEAM },
		};

		int colX = displayX;
		for (const auto& col : columns)
		{
			DrawTextOutline(col.name, colX + 2, displayY, COLOR_HEADER_DIM);
			colX += col.width;
		}

		displayY += TEXT_LINE_HEIGHT;
	}

	// Use cached filtered triggers
	RebuildFilteredCache(aiHouses, AITriggerDebugSelectedHouse);
	int row = 0;
	int skipped = 0;

	for (int i = 0; i < (int)sFilteredTriggers.size(); i++)
	{
		auto pTrigger = sFilteredTriggers[i];

		if (skipped < AITriggerDebugPage * perPage)
		{
			skipped++;
			continue;
		}

		if (row >= perPage)
			continue;

		auto h = DSurface::Composite->GetHeight();
		if (displayY + TEXT_LINE_HEIGHT >= h - BOTTOM_MARGIN)
			break;

		bool eligibleAny = false;
		if (AITriggerDebugSelectedHouse >= 0)
		{
			if (AITriggerDebugSelectedHouse < (int)aiHouses.size())
				eligibleAny = IsTriggerEligibleForHouse(pTrigger, aiHouses[AITriggerDebugSelectedHouse]);
		}
		else
		{
			for (auto pHouse : aiHouses)
			{
				if (IsTriggerEligibleForHouse(pTrigger, pHouse))
				{
					eligibleAny = true;
					break;
				}
			}
		}

		int color;
		const char* statusIcon;
		if (!pTrigger->IsEnabled)
		{
			color = COLOR_TRIGGER_DESTROYED;
			statusIcon = "x";
		}
		else if (eligibleAny)
		{
			color = COLOR_TRIGGER_ENABLED;
			statusIcon = "+";
		}
		else
		{
			color = COLOR_TRIGGER_DISABLED;
			statusIcon = "o";
		}

		if (pTrigger->IsEnabled && pTrigger->Weight_Maximum > 0)
		{
			double ratio = pTrigger->Weight_Current / pTrigger->Weight_Maximum;
			if (ratio < AI_TRIGGER_LOW_WEIGHT_RATIO && ratio >= 0.0)
				color = COLOR_TRIGGER_LOW_WEIGHT;
		}

		// Row rectangle (for click detection, no background)
		AITriggerDebugRect[row] = { displayX, displayY, TOTAL_WIDTH, 14 };

		// Draw each column
		int colX = displayX;

		// Status
		wchar_t statusW[2] = { (wchar_t)statusIcon[0], 0 };
		DrawTextOutline(statusW, colX + 4, displayY, color);
		colX += COL_STATUS;

		// ID, cut to the width of the column
		const std::string id = std::string(pTrigger->get_ID()).substr(0, COL_ID_CHARS);
		DrawTextInColumn(A2W(id.c_str()).c_str(), colX + 2, displayY, COL_ID - 4, color);
		colX += COL_ID;

		// Name (marquee if too long)
		std::wstring name = pTrigger->Name ? A2W(pTrigger->Name) : std::wstring(L"");
		DrawTextInColumn(name.c_str(), colX + 2, displayY, COL_NAME - 4, color, true);
		colX += COL_NAME;

		// Condition: readable format
		const char* condName = AiConditionInfoFor((int)pTrigger->ConditionType).name;
		const char* compOp = AiComparatorOperator((int)pTrigger->Conditions[0].ComparatorType);
		int compVal = pTrigger->Conditions[0].ComparatorOperand;
		const char* objName = pTrigger->ConditionObject ? pTrigger->ConditionObject->get_ID() : nullptr;

		const bool hasComparator = compVal != 0 || pTrigger->Conditions[0].ComparatorType != AITriggerConditionComparatorType::Equal;
		std::string condStr = FormatAiTriggerCondition(condName, compOp, compVal, objName, hasComparator);
		DrawTextInColumn(A2W(condStr.c_str()).c_str(), colX + 2, displayY, COL_CONDITION - 4, color, true);
		colX += COL_CONDITION;

		// Weight: min/current/max
		std::wstring weightStr;
		if (pTrigger->Weight_Current >= AI_TRIGGER_FIRE_IMMEDIATELY_WEIGHT)
			weightStr = A2W(Format("%.0f MAX!", pTrigger->Weight_Current).c_str());
		else
			weightStr = A2W(Format("%.0f/%.0f/%.0f", pTrigger->Weight_Minimum, pTrigger->Weight_Current, pTrigger->Weight_Maximum).c_str());
		DrawTextOutline(weightStr.c_str(), colX + 2, displayY, color);
		colX += COL_WEIGHT;

		// TechLevel
		std::wstring tlStr = A2W(Format("%d", pTrigger->TechLevel).c_str());
		DrawTextOutline(tlStr.c_str(), colX + 2, displayY, color);
		colX += COL_TL;

		// Team1/Team2
		std::wstring t1 = pTrigger->Team1 ? A2W(pTrigger->Team1->get_ID()) : std::wstring(L"-");
		std::wstring t2 = pTrigger->Team2 ? A2W(pTrigger->Team2->get_ID()) : std::wstring(L"-");
		std::wstring teamStr = t1 + L"/" + t2;
		DrawTextInColumn(teamStr.c_str(), colX + 2, displayY, COL_TEAM - 4, color);

		displayY += TEXT_LINE_HEIGHT;
		row++;
	}

	AITriggerDebugPageItemCount = row;

	if (row == 0)
	{
		DrawTextOutline(L"No matching AITriggerTypes", displayX, displayY, COLOR_WHITE);
	}
}

void HandleAITriggerDebugClick()
{
	if (AITriggerDebugHoveredRow >= 0)
	{
		AITriggerTypeClass* pTrigger = GetHoveredAITrigger();
		if (!pTrigger)
			return;

		// Check if click is on status column
		RectangleStruct rect = AITriggerDebugRect[AITriggerDebugHoveredRow];
		int mouseX = WWMouseClass::Instance->XY1.X;

		if (AiClickOnStatusColumn(mouseX, rect.X, COL_STATUS))
		{
			pTrigger->IsEnabled = !pTrigger->IsEnabled;
			Message(L"%s: %s", A2W(pTrigger->get_ID()).c_str(),
				pTrigger->IsEnabled ? L"Enabled" : L"Disabled");
		}
		else
		{
			std::string detail = Format("=== %s (%s) ===\n", pTrigger->get_ID(), pTrigger->Name ? pTrigger->Name : "N/A");
			detail += Format("Condition: %s", AiConditionInfoFor((int)pTrigger->ConditionType).name);
			if (pTrigger->ConditionObject)
				detail += Format(" [%s]", pTrigger->ConditionObject->get_ID());
			detail += "\nConditions:";
			for (int c = 0; c < 4; c++)
				detail += Format("\n  [%d] %s %d", c, AiComparatorOperator((int)pTrigger->Conditions[c].ComparatorType), pTrigger->Conditions[c].ComparatorOperand);
			detail += "\n";
			detail += Format("Owner: %s", AiHouseScopeName((int)pTrigger->OwnerHouseType));
			if (pTrigger->OwnerHouseType == AITriggerHouseType::Single && pTrigger->HouseIndex >= 0 && pTrigger->HouseIndex < HouseTypeClass::Array.Count)
				detail += Format(" (%s)", HouseTypeClass::Array.GetItem(pTrigger->HouseIndex)->get_ID());
			detail += "\n";
			detail += Format("Side: %s (%d), TechLevel: %d\n", GetSideName(pTrigger->SideIndex), pTrigger->SideIndex, pTrigger->TechLevel);
			detail += Format("Weight: %.0f / %.0f / %.0f%s\n",
				pTrigger->Weight_Minimum, pTrigger->Weight_Current, pTrigger->Weight_Maximum,
				pTrigger->Weight_Current >= AI_TRIGGER_FIRE_IMMEDIATELY_WEIGHT ? " [OVERRIDE - FIRE IMMEDIATELY]" : "");
			if (pTrigger->Team1)
				detail += Format("Team1: %s", pTrigger->Team1->get_ID());
			if (pTrigger->Team2)
				detail += Format(", Team2: %s", pTrigger->Team2->get_ID());
			detail += "\n";
			detail += Format("Executed: %d, Completed: %d\n", pTrigger->TimesExecuted, pTrigger->TimesCompleted);
			detail += Format("Difficulty: Easy=%d Normal=%d Hard=%d, Skirmish=%d, Global=%d, BaseDefense=%d\n",
				pTrigger->Enabled_Easy, pTrigger->Enabled_Normal, pTrigger->Enabled_Hard,
				pTrigger->IsForSkirmish, pTrigger->IsGlobal, pTrigger->IsForBaseDefense);

			// Show why the trigger passes or fails the filters the panel can check.
			// The selected house is used when there is one; otherwise the first AI
			// house stands in, so the line still names a concrete reason.
			std::vector<HouseClass*> aiHouses;
			GetAIHouses(aiHouses);
			HouseClass* pDetailHouse = nullptr;
			if (AITriggerDebugSelectedHouse >= 0 && AITriggerDebugSelectedHouse < (int)aiHouses.size())
				pDetailHouse = aiHouses[AITriggerDebugSelectedHouse];
			else if (!aiHouses.empty())
				pDetailHouse = aiHouses.front();
			if (pDetailHouse)
			{
				const AiTriggerFilterContext detailContext = MakeAiTriggerFilterContext(pTrigger, pDetailHouse);
				detail += Format("Filters: %s (weight=%.0f, global=%s, skirmish=%s, baseDefense=%d/%d)\n",
					AiTriggerPassesFilters(detailContext.facts) ? "pass" : "fail",
					pTrigger->Weight_Current,
					(detailContext.facts.isGlobal && detailContext.facts.ignoreGlobalAITriggers) ? "ignored" : "ok",
					(detailContext.facts.nonCampaignMode && !detailContext.facts.isForSkirmish) ? "missing" : "ok",
					detailContext.facts.baseDefenseTeamCount, detailContext.minimumBaseDefenseTeams);
			}
			detail += "Numpad +/-: weight +/-1, Ctrl: x10, Shift: /10";

			Message(L"%s", A2W(detail.c_str()).c_str());
		}
	}
	else if (AITriggerHoveredButton != AITriggerButton::None)
	{
		switch (AITriggerHoveredButton)
		{
		case AITriggerButton::PageUp:
			// The same rule as the hotkey, over the list of the last draw.
			AITriggerDebugPage = AiPageAfterStep(AITriggerDebugPage, false, (int)sFilteredTriggers.size(), AITriggerDebugPerPage);
			break;
		case AITriggerButton::PageDown:
		{
			// The same rule as the hotkey, over the list of the last draw.
			AITriggerDebugPage = AiPageAfterStep(AITriggerDebugPage, true, (int)sFilteredTriggers.size(), AITriggerDebugPerPage);
			break;
		}
		case AITriggerButton::HouseLeft:
		{
			std::vector<HouseClass*> aiHouses;
			GetAIHouses(aiHouses);
			if (!aiHouses.empty())
			{
				AITriggerDebugSelectedHouse = AiNextHouse(AITriggerDebugSelectedHouse, (int)aiHouses.size());
				RefreshAfterHouseChange(AiHouseChange::Picked, aiHouses);
				AITriggerDebugMarqueeOffset = 0;
			}
			break;
		}
		default:
			break;
		}
	}
}

void HandleAITriggerDebugNumpad()
{
	if (!bAITriggerDebug)
		return;

	AITriggerTypeClass* pTrigger = GetHoveredAITrigger();
	if (!pTrigger)
		return;

	bool numpadPlus = GetAsyncKeyState(VK_ADD) & 1;
	bool numpadMinus = GetAsyncKeyState(VK_SUBTRACT) & 1;

	if (!numpadPlus && !numpadMinus)
		return;

	const bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
	const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

	pTrigger->Weight_Current = AiWeightAfterStep(pTrigger->Weight_Current, numpadPlus, ctrl, shift,
		pTrigger->Weight_Minimum, pTrigger->Weight_Maximum);

	Message(L"%s weight: %.1f (Numpad+/-: 1, Ctrl: 10, Shift: 0.1)", A2W(pTrigger->get_ID()).c_str(), pTrigger->Weight_Current);
}
