#pragma once

// ============================================================================
// AITriggerRules.h - Names and house rules of the AI trigger panel
//
// The game enums live in YRpp. This header declares equal ones with the same
// values, and AITriggerDebug.cpp asserts every value, so a change in YRpp stops
// the build instead of showing a wrong name.
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

/// Same values as AITriggerCondition in GeneralDefinitions.h.
enum class AiConditionKind : int
{
	Pool = -1,
	AIOwns = 0,
	EnemyOwns = 1,
	EnemyYellowPower = 2,
	EnemyRedPower = 3,
	EnemyCashExceeds = 4,
	IronCharged = 5,
	ChronoCharged = 6,
	NeutralOwns = 7
};

/// Same values as AITriggerHouseType in GeneralDefinitions.h.
enum class AiHouseScope : int
{
	None = 0,
	Single = 1,
	Any = 2
};

/// Same values as AITriggerConditionComparatorType in AITriggerTypeClass.h.
enum class AiComparatorKind : unsigned int
{
	Less = 0,
	LessOrEqual = 1,
	Equal = 2,
	GreaterOrEqual = 3,
	Greater = 4,
	NotEqual = 5
};

/// The house a condition looks at. None means the condition is met without a
/// target; Unknown means the value is not one the panel knows.
enum class AiConditionTarget
{
	None,
	Enemy,
	Self,
	Neutral,
	Unknown
};

/// What the panel shows and checks for a condition.
struct AiConditionInfo
{
	const char* name;
	AiConditionTarget target;
};

/// Info of a condition, from the raw value of AITriggerCondition. The name and
/// the target sit in one switch, so a new condition has one place to go.
inline AiConditionInfo AiConditionInfoFor(int condition)
{
	switch (static_cast<AiConditionKind>(condition))
	{
	case AiConditionKind::Pool:             return { "Pool", AiConditionTarget::None };
	case AiConditionKind::AIOwns:           return { "Enemy Owns", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyOwns:        return { "Owner Owns", AiConditionTarget::Self };
	case AiConditionKind::EnemyYellowPower: return { "Enemy Y.Pwr", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyRedPower:    return { "Enemy R.Pwr", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyCashExceeds: return { "Enemy Cash>", AiConditionTarget::Enemy };
	case AiConditionKind::IronCharged:      return { "Iron Charged", AiConditionTarget::Self };
	case AiConditionKind::ChronoCharged:    return { "Chrono Charged", AiConditionTarget::Self };
	case AiConditionKind::NeutralOwns:      return { "Neutral Owns", AiConditionTarget::Neutral };
	default:                                return { "Unknown", AiConditionTarget::Unknown };
	}
}

/// Index in the side list for a trigger side index, or -1 when there is no such
/// entry. Side index 0 means all sides and has no list entry.
inline int AiSideArrayIndex(int sideIndex, int sideCount)
{
	if (sideIndex <= 0)
		return -1;

	const int index = sideIndex - 1;
	return index < sideCount ? index : -1;
}

/// Panel name of an owner scope, from the raw value of AITriggerHouseType.
inline const char* AiHouseScopeName(int scope)
{
	switch (static_cast<AiHouseScope>(scope))
	{
	case AiHouseScope::None:   return "Any AI";
	case AiHouseScope::Single: return "Single";
	case AiHouseScope::Any:    return "Any of Side";
	default:                   return "Unknown";
	}
}

/// Panel sign of a comparator, from the raw value of
/// AITriggerConditionComparatorType.
inline const char* AiComparatorOperator(int kind)
{
	switch (static_cast<AiComparatorKind>(kind))
	{
	case AiComparatorKind::Less:           return "<";
	case AiComparatorKind::LessOrEqual:    return "<=";
	case AiComparatorKind::Equal:          return "=";
	case AiComparatorKind::GreaterOrEqual: return ">=";
	case AiComparatorKind::Greater:        return ">";
	case AiComparatorKind::NotEqual:       return "!=";
	default:                               return "?";
	}
}

/// The facts about a house that the AI panel decides on. The caller reads them
/// from the engine object once.
struct AiHouseFacts
{
	bool present = false;
	bool defeated = false;
	bool humanControlled = false;
	bool allied = false;
	bool observer = false;
	bool multiplayPassive = false;
	bool sameHouse = false;
};

/// True when the house exists and is still in the game.
inline bool AiHouseIsAlive(const AiHouseFacts& house)
{
	return house.present && !house.defeated;
}

/// True when the AI panel lists this house.
inline bool AiHouseIsListed(const AiHouseFacts& house)
{
	return AiHouseIsAlive(house) && !house.humanControlled;
}

/// True when an enemy candidate is worth the remaining facts. These need no
/// engine call, so a caller can fill them first and stop here.
inline bool AiHouseWorthChecking(const AiHouseFacts& house)
{
	return AiHouseIsAlive(house) && !house.sameHouse;
}

/// True when this house can be the enemy of the panel's house.
inline bool AiHouseIsEnemyCandidate(const AiHouseFacts& house)
{
	return AiHouseWorthChecking(house) && !house.observer && !house.multiplayPassive && !house.allied;
}

/// True when this house is a neutral house.
inline bool AiHouseIsCivilian(const AiHouseFacts& house)
{
	return AiHouseIsAlive(house) && house.multiplayPassive;
}

/// Owner rule of an AI trigger. singleMatches means the trigger's house type is
/// the house's type; the caller resolves the engine lists. A trigger side index
/// of 0 means any side.
inline bool AiTriggerMatchesHouse(int scope, bool singleMatches, int triggerSideIndex, int houseSideIndex)
{
	switch (static_cast<AiHouseScope>(scope))
	{
	case AiHouseScope::Single: return singleMatches;
	case AiHouseScope::Any:    return triggerSideIndex == 0 || triggerSideIndex - 1 == houseSideIndex;
	default:                   return true;
	}
}

/// The filters of an AI trigger that the panel can check without the game.
/// Weight, skirmish mode, the global ignore flag, and base defense are part of
/// them; a disabled trigger fails too.
struct AiTriggerFilterFacts
{
	bool isEnabled = true;
	double weightCurrent = 0.0;
	bool isGlobal = false;
	bool ignoreGlobalAITriggers = false;
	bool nonCampaignMode = false;
	bool isForSkirmish = false;
	bool isBaseDefense = false;
	int baseDefenseTeamCount = 0;
	int minimumBaseDefenseTeamCount = 0;
};

/// True when the trigger passes the filters the panel can check on its own.
inline bool AiTriggerPassesFilters(const AiTriggerFilterFacts& facts)
{
	if (!facts.isEnabled)
		return false;
	if (facts.weightCurrent <= 0.0)
		return false;
	if (facts.isGlobal && facts.ignoreGlobalAITriggers)
		return false;
	if (facts.nonCampaignMode && !facts.isForSkirmish)
		return false;
	if (facts.isBaseDefense && facts.baseDefenseTeamCount < facts.minimumBaseDefenseTeamCount)
		return false;
	return true;
}

/// New weight after one press of the weight keys, held inside the range of the
/// trigger. Ctrl gives ten steps, Shift a tenth of one.
inline double AiWeightAfterStep(double weight, bool up, bool ctrl, bool shift, double minimum, double maximum)
{
	double step = 1.0;
	if (ctrl)
		step = 10.0;
	else if (shift)
		step = 0.1;

	const double next = up ? weight + step : weight - step;
	if (next < minimum)
		return minimum;
	if (next > maximum)
		return maximum;
	return next;
}
