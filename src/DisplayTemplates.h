#pragma once

// ============================================================================
// DisplayTemplates.h - Display templates for ObjectInfo
// ============================================================================

#include <YRPP.h>
#include "GeneralUtils.h"
#include "TextFormat.h"
#include "DisplayList.h"

// Display Templates
// ============================================================================

/// Prints common TechnoClass fields (ID, HP, owner, location, etc.)
/// that apply to all object types. Uses CRTP-style lambdas for append/display.
template<typename AppendFn, typename DisplayFn, typename ToolTipFn>
void PrintCommonTechnoInfo(TechnoClass* pTechno, const std::string& name, bool allDisplay,
	AppendFn& append, DisplayFn& display, ToolTipFn& displayToolTip)
{
	if (!pTechno)
		return;

	auto pType = pTechno->GetTechnoType();
	if (!pType)
		return;

	if (ObjectInfoDisplay::CanDisplay("uiname", name) || allDisplay)
	{
		auto wDefault = A2W(Format("MISSING:'%s'", pType->UINameLabel).c_str());
		displayToolTip(L"%s", GeneralUtils::LoadStringUnlessMissing(pType->UINameLabel, wDefault.c_str()));
	}
	if (ObjectInfoDisplay::CanDisplay("id", name) || allDisplay)
	{
		append("ID = %s", pType->ID);
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("uid", name) || allDisplay)
	{
		append("UID = %d", (int)pTechno->UniqueID);
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("hp", name) || allDisplay)
	{
		append("HP = (%d / %d)", pTechno->Health, pType->Strength);
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("owner", name) || allDisplay)
	{
		if (pTechno->Owner)
		{
			append("Owner = %s (%s)", pTechno->Owner->get_ID(), pTechno->Owner->PlainName);
			display();
		}
	}
	if (ObjectInfoDisplay::CanDisplay("location", name) || allDisplay)
	{
		append("Location = (%d, %d)", (int)pTechno->GetMapCoords().X, (int)pTechno->GetMapCoords().Y);
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("link", name) || allDisplay)
	{
		if (pTechno->HasAnyLink())
		{
			for (auto i = 0; i < pTechno->RadioLinks.Capacity; ++i)
			{
				if (auto const pLink = pTechno->GetNthLink(i))
				{
					auto pLinkType = pLink->GetType();
					if (!pLinkType)
						continue;
					append("Link %d: UID = %d, ID = %s, Location = (%d, %d)",
						i,
						(int)pLink->UniqueID,
						pLinkType->ID,
						(int)pLink->GetMapCoords().X, (int)pLink->GetMapCoords().Y
					);
					display();
				}
			}
		}
	}
	if (ObjectInfoDisplay::CanDisplay("target", name) || allDisplay)
	{
		if (pTechno->Target)
		{
			auto mapCoords = CellStruct::Empty;
			auto ID = "N/A";

			if (auto const pObject = abstract_cast<ObjectClass*>(pTechno->Target))
			{
				mapCoords = pObject->GetMapCoords();
				if (auto const pObjectType = pObject->GetType())
					ID = pObjectType->get_ID();
			}
			else if (auto const pCell = abstract_cast<CellClass*>(pTechno->Target))
			{
				mapCoords = pCell->MapCoords;
				ID = "Cell";
			}

			append("Target = %s, Distance = %d, Location = (%d, %d)", ID, (pTechno->DistanceFrom(pTechno->Target) / 256), mapCoords.X, mapCoords.Y);
			display();
		}
	}
	if (ObjectInfoDisplay::CanDisplay("ammo", name) || allDisplay)
	{
		if (pType->Ammo > 0)
		{
			append("Ammo = (%d / %d)", pTechno->Ammo, pType->Ammo);
			display();
		}
	}
	if (ObjectInfoDisplay::CanDisplay("currentmission", name) || allDisplay)
	{
		append("Current Mission = %d (%s)", pTechno->CurrentMission, GetMissionName((int)pTechno->CurrentMission));
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("group", name) || allDisplay)
	{
		append("Group = %d", pTechno->Group);
		display();
	}
	if (ObjectInfoDisplay::CanDisplay("veterancy", name) || allDisplay)
	{
		if (pType->Trainable)
		{
			const char* veterancy = "N/A";
			if (pTechno->Veterancy.IsRookie())
				veterancy = "Rookie";
			else if (pTechno->Veterancy.IsVeteran())
				veterancy = "Veteran";
			else if (pTechno->Veterancy.IsElite())
				veterancy = "Elite";
			double truncatedVet = floor(pTechno->Veterancy.Veterancy * 100) / 100.0;
			append("Veterancy = %s (%.2f)", veterancy, truncatedVet);
			display();
		}
	}
	if (ObjectInfoDisplay::CanDisplay("tag", name) || allDisplay)
	{
		if (pTechno->AttachedTag)
		{
			const char* tagId = pTechno->AttachedTag->Type ? pTechno->AttachedTag->Type->get_ID() : "<none>";
			append("Tag = %s, InstanceCount = %d", tagId, pTechno->AttachedTag->InstanceCount);
			display();
		}
	}
}

/// Iterates the active display preset list and calls PrintCommonTechnoInfo
/// followed by a type-specific field functor (footFields or buildingFields).
template<typename AppendFn, typename DisplayFn, typename ToolTipFn, typename TypeFn>
void PrintObjectInfo(TechnoClass* pTechno, AppendFn& append, DisplayFn& display, ToolTipFn& displayToolTip, TypeFn& typeFields)
{
	if (!pTechno)
		return;

	for (const auto& name : ObjectInfoDisplay::GetList())
	{
		bool allDisplay = (name == "NONEALL");

		PrintCommonTechnoInfo(pTechno, name, allDisplay, append, display, displayToolTip);
		typeFields(pTechno, name, allDisplay);
	}
}
