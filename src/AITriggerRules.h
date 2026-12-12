#pragma once

// ============================================================================
// AITriggerRules.h - Names and rules of the AI trigger panel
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
	case AiConditionKind::AIOwns:           return { "AI Owns", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyOwns:        return { "Enemy Owns", AiConditionTarget::Self };
	case AiConditionKind::EnemyYellowPower: return { "Enemy Y.Pwr", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyRedPower:    return { "Enemy R.Pwr", AiConditionTarget::Enemy };
	case AiConditionKind::EnemyCashExceeds: return { "Enemy Cash>", AiConditionTarget::Enemy };
	case AiConditionKind::IronCharged:      return { "Iron Charged", AiConditionTarget::Self };
	case AiConditionKind::ChronoCharged:    return { "Chrono Charged", AiConditionTarget::Self };
	case AiConditionKind::NeutralOwns:      return { "Neutral Owns", AiConditionTarget::Neutral };
	default:                                return { "Unknown", AiConditionTarget::Unknown };
	}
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

/// Which houses the AI trigger list is built for.
enum class AiHouseSelection
{
	All,  // every AI house
	One,  // the selected house
	None  // the selected index is past the end of the list
};

/// Selection from a selected index, where -1 means all houses.
inline AiHouseSelection AiHouseSelectionFor(int selectedHouse, int houseCount)
{
	if (selectedHouse < 0)
		return AiHouseSelection::All;
	return selectedHouse < houseCount ? AiHouseSelection::One : AiHouseSelection::None;
}

/// True when a trigger belongs to the list of this selection. matchesHouse is
/// asked about one house at a time and stops at the first match; for the All
/// selection the caller owns the list of houses. An index past the end shows
/// every trigger, as the panel did before this rule moved here.
template<typename MatchesHouse>
inline bool AiTriggerBelongsToHouseList(AiHouseSelection selection, int selectedHouse, int houseCount, MatchesHouse matchesHouse)
{
	switch (selection)
	{
	case AiHouseSelection::One:
		return matchesHouse(selectedHouse);
	case AiHouseSelection::All:
		for (int i = 0; i < houseCount; ++i)
			if (matchesHouse(i))
				return true;
		return false;
	default:
		return true;
	}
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
