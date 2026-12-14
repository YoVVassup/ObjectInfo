#include "Common.h"
#include "DisplayValues.h"

template<typename AppendFn, typename DisplayFn>
void FootFields(TechnoClass* pTechno, const std::string& name, bool allDisplay, AppendFn& append, DisplayFn& display)
{
						auto pFoot = abstract_cast<FootClass*>(pTechno);
						if (!pFoot) return;

						if (pFoot->BelongsToATeam() && pFoot->Team && pFoot->Team->Type)
						{
							auto pTeam = pFoot->Team;
							auto pTeamType = pTeam->Type;
							if (ObjectInfoDisplay::CanDisplay("aitrigger", name) || allDisplay)
							{
								bool found = false;
								for (int i = 0; i < AITriggerTypeClass::Array.Count && !found; i++)
								{
									auto pAITriggerType = AITriggerTypeClass::Array.GetItem(i);
									if (!pAITriggerType)
										continue;
									auto pTriggerTeam1Type = pAITriggerType->Team1;
									auto pTriggerTeam2Type = pAITriggerType->Team2;

									if ((pTriggerTeam1Type && pTriggerTeam1Type == pTeamType) || (pTriggerTeam2Type && pTriggerTeam2Type == pTeamType))
									{
										found = true;
										if (auto pTriggerType = AITriggerTypeClass::Array.GetItem(i))
											append("Trigger ID = %s, weights [Current, Min, Max]: %f, %f, %f", pTriggerType->ID, pTriggerType->Weight_Current, pTriggerType->Weight_Minimum, pTriggerType->Weight_Maximum);
									}
								}
								if (found)
									display();
							}
							if (ObjectInfoDisplay::CanDisplay("team", name) || allDisplay)
							{
								if (pTeam->Type && pTeam->CurrentScript && pTeam->CurrentScript->Type && pTeam->Type->TaskForce)
								{
									append("Team ID = %s, Script ID = %s, Taskforce ID = %s",
										pTeam->Type->ID, pTeam->CurrentScript->Type->get_ID(), pTeam->Type->TaskForce->ID);
									display();
								}
							}
							if (ObjectInfoDisplay::CanDisplay("currentscript", name) || allDisplay)
							{
								if (pTeam->Type && pTeam->Type->TaskForce && pTeam->CurrentScript)
								{
									int missingAmounts[TASKFORCE_MAX_ENTRIES] = { 0 };
									bool missingUnit = false;
									for (int i = 0; i < TASKFORCE_MAX_ENTRIES; ++i)
									{
										auto pEntry = pTeam->Type->TaskForce->Entries[i];
										if (pEntry.Type && pEntry.Amount > 0)
										{
											int missing = pEntry.Amount;

											for (auto pUnit = pTeam->FirstUnit; pUnit; pUnit = pUnit->NextTeamMember)
											{
												auto pUnitType = pUnit->GetTechnoType();

												if (pUnitType
													&& pUnit->IsAlive
													&& pUnit->Health > 0
													&& !pUnit->InLimbo)
												{
													if (SameId(pEntry.Type->ID, pUnitType->ID))
													{
														missing--;
													}
												}
											}

											missingAmounts[i] = missing;
											if (missing > 0)
											{
												missingUnit = true;
											}
										}
									}
									if (pTeam->CurrentScript->CurrentMission >= 0)
									{
										ScriptActionNode sNode;
										pTeam->CurrentScript->GetCurrentAction(&sNode);
										append("Current Script [Line = Action, Argument]: %d = %d, %d", pTeam->CurrentScript->CurrentMission, sNode.Action, sNode.Argument);

									}
									else if (!missingUnit)
										append("Current Script [Line = Action, Argument]: %d", pTeam->CurrentScript->CurrentMission);
									else
									{
										append("Team Missing: %d", pTeam->CurrentScript->CurrentMission);
										for (int i = 0; i < TASKFORCE_MAX_ENTRIES; ++i)
										{
																							if (missingAmounts[i] > 0)
												{
													auto pEntry = pTeam->Type->TaskForce->Entries[i];
													const char* entryId = (pEntry.Type) ? pEntry.Type->ID : "<none>";
													append("(%d, %s) ", missingAmounts[i], entryId);
												}
										}
									}
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("passenger", name) || allDisplay)
						{
							if (pFoot->Passengers.NumPassengers > 0)
							{
								FootClass* pCurrent = pFoot->Passengers.FirstPassenger;
								if (pCurrent)
								{
									auto pCurrentType = pCurrent->GetTechnoType();
									if (pCurrentType)
										append("%d Passengers: %s", pFoot->Passengers.NumPassengers, pCurrentType->ID);
									for (pCurrent = abstract_cast<FootClass*>(pCurrent->NextObject); pCurrent; pCurrent = abstract_cast<FootClass*>(pCurrent->NextObject))
									{
										auto pNextType = pCurrent->GetTechnoType();
										if (pNextType)
											append(", %s", pNextType->ID);
									}
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("destination", name) || allDisplay)
						{
							auto pDestination = abstract_cast<TechnoClass*>(pFoot->Destination);

							if (pDestination)
							{
								auto pDestType = pDestination->GetTechnoType();
								if (pDestType)
									append("Destination = %s, Distance = %d, Location = (%d, %d)", pDestType->ID, (pDestination->DistanceFrom(pFoot) / 256), pDestination->GetMapCoords().X, pDestination->GetMapCoords().Y);
								display();
							}
							else
							{
								if (pFoot->Destination)
								{
									auto destCell = CellClass::Coord2Cell(pFoot->Destination->GetCoords());
									append("Destination = (%d, %d)", destCell.X, destCell.Y);
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("focus", name) || allDisplay)
						{
							auto pFocus = abstract_cast<TechnoClass*>(pFoot->ArchiveTarget);

							if (pFocus)
							{
								auto pFocusType = pFocus->GetTechnoType();
								if (pFocusType)
									append("Focus = %s, Distance = %d, Location = (%d, %d)", pFocusType->ID, (pFocus->DistanceFrom(pFoot) / 256), pFocus->GetMapCoords().X, pFocus->GetMapCoords().Y);
								display();
							}
						}
						if (ObjectInfoDisplay::CanDisplay("megamission", name) || allDisplay)
						{
							if ((int)pFoot->MegaMission > -1)
							{
								append("Mega Mission = %d (%s)", (int)pFoot->MegaMission, GetMissionName((int)pFoot->MegaMission));
								display();
							}
						}
						if (ObjectInfoDisplay::CanDisplay("megatarget", name) || allDisplay)
						{
							auto megaTarget = (AbstractClass*)pFoot->MegaTarget;
							if (megaTarget)
							{
								auto mapCoords = CellStruct::Empty;
								auto ID = "N/A";

								if (auto const pObject = abstract_cast<ObjectClass*>(megaTarget))
								{
									mapCoords = pObject->GetMapCoords();
									if (auto const pObjectType = pObject->GetType())
										ID = pObjectType->get_ID();
								}
								else if (auto const pCell = abstract_cast<CellClass*>(megaTarget))
								{
									mapCoords = pCell->MapCoords;
									ID = "Cell";
								}

								append("Mega Target = %s, Distance = %d, Location = (%d, %d)", ID, (pFoot->DistanceFrom(megaTarget) / 256), mapCoords.X, mapCoords.Y);
								display();
							}
						}
						if (ObjectInfoDisplay::CanDisplay("megadestination", name) || allDisplay)
						{
							auto megaDestination = (AbstractClass*)pFoot->MegaDestination;
							auto pDestination = abstract_cast<TechnoClass*>(megaDestination);
							if (pDestination)
							{
																	if (auto const pDestType = pDestination->GetTechnoType())
										append("Destination = %s, Distance = %d, Location = (%d, %d)", pDestType->ID, (pDestination->DistanceFrom(pFoot) / 256), pDestination->GetMapCoords().X, pDestination->GetMapCoords().Y);
								display();
							}
							else
							{
								if (megaDestination)
								{
									auto destCell = CellClass::Coord2Cell(megaDestination->GetCoords());
									append("Mega Destination = (%d, %d)", destCell.X, destCell.Y);
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("recruit", name) || allDisplay)
						{
							append("RecruitA = %d, RecruitB = %d", (int)pFoot->RecruitableA, (int)pFoot->RecruitableB);
							display();
						}
						if (ObjectInfoDisplay::CanDisplay("tag", name) || allDisplay)
						{
							if (pFoot->AttachedTag)
							{
								if (pFoot->AttachedTag->FirstTrigger)
								{
									auto pTrigger = pFoot->AttachedTag->FirstTrigger;

									auto displayTrigger = [append, display](auto self, TriggerClass* trigger, int counter) -> void {
										if (trigger && trigger->Type) {
											append("Trigger %d = %s", counter, trigger->Type->get_ID());
											display();
											self(self, trigger->NextTrigger, counter + 1);
										}
										};
									displayTrigger(displayTrigger, pTrigger, 0);
								}
							}
						}
					
}

template<typename AppendFn, typename DisplayFn>
void BuildingFields(TechnoClass* pTechno, const std::string& name, bool allDisplay, AppendFn& append, DisplayFn& display)
{
						auto pBuilding = abstract_cast<BuildingClass*>(pTechno);
						if (!pBuilding || !pBuilding->Type) return;
						auto pType = pBuilding->GetTechnoType();

						if (ObjectInfoDisplay::CanDisplay("power", name) || allDisplay)
						{
							if (auto const pBldType = abstract_cast<BuildingTypeClass*>(pType))
							{
								const int power = PowerAtHealth(pBldType->PowerBonus - pBldType->PowerDrain,
									pBuilding->Health, pBldType->Strength);
								append("Power: %d", power);
								if (pBuilding->Owner)
									append(", Total Power Output: %d, Total Power Drain: %d", pBuilding->Owner->PowerOutput, pBuilding->Owner->PowerDrain);
								display();
							}
						}
						if (ObjectInfoDisplay::CanDisplay("factory", name) || allDisplay)
						{
							if (pBuilding->Factory && pBuilding->Factory->Object)
							{
								auto pFactoryType = pBuilding->Factory->Object->GetTechnoType();
								if (pFactoryType)
								{
									append("Production: %s (%d%%)", pFactoryType->ID, (pBuilding->Factory->GetProgress() * 100 / FACTORY_PROGRESS_MAX));
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("money", name) || allDisplay)
						{
							if (pBuilding->Owner)
							{
								append("Money: %d", pBuilding->Owner->Available_Money());
								display();
							}
						}
						if (ObjectInfoDisplay::CanDisplay("occupants", name) || allDisplay)
						{
							if (pBuilding->Occupants.Count > 0)
							{
								auto pFirst = pBuilding->Occupants.GetItem(0);
								if (pFirst && pFirst->Type)
								{
									append("%d Occupants: %s", pBuilding->Occupants.Count, pFirst->Type->ID);
									for (int i = 1; i < pBuilding->Occupants.Count; i++)
									{
										auto pOcc = pBuilding->Occupants.GetItem(i);
										if (pOcc && pOcc->Type)
											append(", %s", pOcc->Type->ID);
									}
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("enemy", name) || allDisplay)
						{
							HouseClass* pEnemyHouse = nullptr;

							if (auto pHouse = pBuilding->Owner)
							{
								int angerLevel = -1;
								if (pHouse->EnemyHouseIndex >= 0)
								{
									pEnemyHouse = HouseClass::Array.GetItem(pHouse->EnemyHouseIndex);
									if (pEnemyHouse)
									{
										for (auto pNode : pHouse->AngerNodes)
										{
											if (pNode.House == pEnemyHouse)
											{
												angerLevel = pNode.AngerLevel;
											}
										}
									}
								}
								else
								{
									for (auto pNode : pHouse->AngerNodes)
									{
										if (pNode.House
											&& pNode.House->Type
											&& !pNode.House->Type->MultiplayPassive
											&& !pNode.House->Defeated
											&& !pNode.House->IsObserver()
											&& !pHouse->IsAlliedWith(pNode.House)
											&& ((pNode.AngerLevel > angerLevel)
												|| angerLevel < 0))
										{
											angerLevel = pNode.AngerLevel;
											pEnemyHouse = pNode.House;
										}
									}
								}

								if (pEnemyHouse)
								{
									append("Enemy = %s (%s),  AngerLevel = %d", pEnemyHouse->get_ID(), pEnemyHouse->PlainName, angerLevel);
									display();
								}
							}
						}
						if (ObjectInfoDisplay::CanDisplay("upgrades", name) || allDisplay)
						{
							if (pBuilding->Type->Upgrades)
							{
								append("Upgrades (%d / %d): ", pBuilding->UpgradeLevel, pBuilding->Type->Upgrades);
								for (int i = 0; i < 3; i++)
								{
									if (i != 0)
										append(", ");

									append("Slot %d = %s", i + 1, pBuilding->Upgrades[i] ? pBuilding->Upgrades[i]->get_ID() : "<none>");
								}
								display();
							}
						}
					
}

DEFINE_HOOK(0x4F4583, GScreenClass_DrawOnTop_TheDarkSideOfTheMoon, 6)
{
	if (bObjectInfo)
	{
		if (!DSurface::Composite || !TacticalClass::Instance)
			return 0;

		const int surfH = DSurface::Composite->GetHeight();
		const int surfW = DSurface::Composite->GetWidth();

		for (auto pTechno : TechnoClass::Array)
		{
			if (!pTechno)
				continue;

			if (pTechno->IsMouseHovering || pTechno->IsSelected)
			{
				// The coord-returning overload hands back the client point directly, so
				// no pointer to a temporary and no deprecated call into the game.
				const Point2D position = TacticalClass::Instance->CoordsToClient(pTechno->GetCoords()).first;

				int offsetX = position.X + ObjectInfoDisplay::DisplayOffsetX;
				int offsetY = position.Y + ObjectInfoDisplay::DisplayOffsetY;
				bool opposite = false;
				bool draw = true;

				if (surfH - position.Y < SCREEN_BOTTOM_THRESHOLD)
				{
					opposite = true;
					offsetY = position.Y - 30;
				}
				if ((position.X < -SCREEN_EDGE_MARGIN || position.X > surfW + SCREEN_EDGE_MARGIN)
					|| (position.Y < -SCREEN_EDGE_MARGIN || position.Y > surfH + SCREEN_EDGE_MARGIN))
					draw = false;

				std::string displayBuffer;

				auto DrawText = [&opposite, &draw, surfW](const wchar_t* string, int& offsetX, int& offsetY, int color) {
					if (!draw)
						return;

					// Shift the line left when it would cross the right screen edge.
					const int exceedX = surfW - offsetX - MeasureOverlayText(string).Width;

					DrawOverlayLine(string, offsetX + (exceedX < 0 ? exceedX : 0), offsetY, color, opposite);
				};
				auto DrawToolTipText = [&opposite, &draw, surfH, surfW](const wchar_t* string, int& offsetX, int& offsetY, int color) {
					if (draw)
					{
						std::vector<std::wstring> lines;
						std::wstring input(string);
						size_t pos = 0;
						while ((pos = input.find(L'\n')) != std::wstring::npos)
						{
							lines.emplace_back(input.substr(0, pos));
							input.erase(0, pos + 1);
						}
						lines.push_back(input);

						RectangleStruct wanted = { 0, 0, 0, 0 };

						for (const auto& line : lines)
						{
							auto wanted2 = GetTextDimensionsCompat(line.c_str());
							wanted.Height += wanted2.Height + 2;
							if (wanted.Width < wanted2.Width)
								wanted.Width = wanted2.Width;
						}

						int exceedX = surfW - offsetX - wanted.Width;
						if (exceedX >= 0)
							exceedX = 0;

						RectangleStruct rect = { offsetX + exceedX + 4, offsetY , wanted.Width, wanted.Height };

						for (const auto& line : lines)
						{
							auto wanted2 = GetTextDimensionsCompat(line.c_str());
							DrawTextOutline(line.c_str(), rect.X, rect.Y, color);
							rect.Y += wanted2.Height + 2;
						}

						wanted.Height = TEXT_LINE_HEIGHT;

						if (opposite)
							offsetY -= wanted.Height;
						else
							offsetY += wanted.Height;
					}
					};

				auto append = [&displayBuffer](const char* pFormat, ...)
					{
						char buffer[APPEND_BUFFER_SIZE];
						va_list args;
						va_start(args, pFormat);
						vsnprintf(buffer, sizeof(buffer), pFormat, args);
						va_end(args);
						displayBuffer += buffer;
					};
				auto display = [&displayBuffer, &DrawText, &offsetX, &offsetY]()
					{
						auto wstr = A2W(displayBuffer.c_str());
						DrawText(wstr.c_str(), offsetX, offsetY, COLOR_WHITE);

						displayBuffer.clear();
					};
				auto displayToolTip = [&DrawToolTipText, &offsetX, &offsetY, &pTechno](const wchar_t* pFormat, ...)
					{
						std::wstring text;
						va_list args;
						va_start(args, pFormat);
						AppendFormatVW(text, pFormat, args);
						va_end(args);

											if (pTechno->Owner)
					{
						auto color = pTechno->Owner->Color;
						DrawToolTipText(text.c_str(), offsetX, offsetY, RGB8882RGB565(color.R, color.G, color.B));
					}
					};


				auto footFields = [&append, &display](TechnoClass* pTechno, const std::string& name, bool allDisplay) {
					FootFields(pTechno, name, allDisplay, append, display);
				};
				auto buildingFields = [&append, &display](TechnoClass* pTechno, const std::string& name, bool allDisplay) {
					BuildingFields(pTechno, name, allDisplay, append, display);
				};

				switch (pTechno->WhatAmI())
				{
				case AbstractType::Infantry:
				case AbstractType::Unit:
				case AbstractType::Aircraft:
					PrintObjectInfo(pTechno, append, display, displayToolTip, footFields);
					break;
				case AbstractType::Building:
					PrintObjectInfo(pTechno, append, display, displayToolTip, buildingFields);
					break;
				default:
					append("INVALID ITEM!");
					display();
					break;
				}
			}
		}
	}

	if (bTriggerDebug)
	{
		DrawTriggerDebug();
	}

	if (bAITriggerDebug)
	{
		DrawAITriggerDebug();
	}

	return 0;
}

