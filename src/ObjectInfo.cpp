#include "Common.h"
#include "DisplayValues.h"
#include "GameVersion.h"
#include <windows.h>

bool bObjectInfo = false;
bool bTriggerDebug = false;
bool bPressedInButtonsLayer = false;
bool bTriggerDebugPageEnd = false;
bool bTriggerDebugDetailed = false;
bool bTriggerDebugEdited = false;
bool bTriggerDebugTimerEdited = false;
bool bTriggerExecuteLog = false;

std::wstring SearchPattern;

const char* GetMissionName(int mID)
{
	switch (mID)
	{
	case -1:  return "None";
	case 0:   return "Sleep";
	case 1:   return "Attack";
	case 2:   return "Move";
	case 3:   return "QMove";
	case 4:   return "Retreat";
	case 5:   return "Guard";
	case 6:   return "Sticky";
	case 7:   return "Enter";
	case 8:   return "Capture";
	case 9:   return "Eaten";
	case 10:  return "Harvest";
	case 11:  return "Area_Guard";
	case 12:  return "Return";
	case 13:  return "Stop";
	case 14:  return "Ambush";
	case 15:  return "Hunt";
	case 16:  return "Unload";
	case 17:  return "Sabotage";
	case 18:  return "Construction";
	case 19:  return "Selling";
	case 20:  return "Repair";
	case 21:  return "Rescue";
	case 22:  return "Missile";
	case 23:  return "Harmless";
	case 24:  return "Open";
	case 25:  return "Patrol";
	case 26:  return "ParadropApproach";
	case 27:  return "ParadropOverfly";
	case 28:  return "Wait";
	case 29:  return "AttackMove";
	case 30:  return "SpyplaneApproach";
	case 31:  return "SpyplaneOverfly";
	default:  return "INVALID_MISSION";
	}
}

class ObjectInfoClass : public CommandClass
{
public:
	virtual const char* GetName() const override
	{
		return "Display Object Info";
	}
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DISPLAY_OBJECT_INFO", L"Display Object Info");
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DISPLAY_OBJECT_INFO_DESC", L"Display objects' information along with them.");
	}

	virtual void Execute(WWKey eInput) const override
	{
		bObjectInfo = !bObjectInfo;
	}
};

class ObjectInfoChangeClass : public CommandClass
{
public:
	virtual const char* GetName() const override
	{
		return "Next Info Preset";
	}
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DISPLAY_OBJECT_INFO_NEXT", L"Next Info Preset");
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DISPLAY_OBJECT_INFO_NEXT_DESC", L"Change to next display object info preset.");
	}

	virtual void Execute(WWKey eInput) const override
	{
		ObjectInfoDisplay::ChangeNextList();
	}
};

DEFINE_HOOK(0x533066, CommandClassCallback_Register, 6)
{
	MakeCommand<ObjectInfoClass>();
	MakeCommand<ObjectInfoChangeClass>();
	MakeCommand<TriggerInfoClass>();
	MakeCommand<TriggerExecuteLogClass>();
	MakeCommand<TriggerDebugClass>();
	MakeCommand<TriggerDebugPageUpClass>();
	MakeCommand<TriggerDebugPageDownClass>();
	MakeCommand<AITriggerDebugClass>();
	MakeCommand<AITriggerDebugPageUpClass>();
	MakeCommand<AITriggerDebugPageDownClass>();

	return 0;
}

DEFINE_HOOK(0x5FACDF, _Options_LoadFromINI, 5)
{
	CCINIClass* pINI = OpenConfig("objectinfo.ini");

	if (!pINI)
		return 0;

	ObjectInfoDisplay::DisplayLists.clear();
	ObjectInfoDisplay::DisplayListIndex = 0;

	const char* section = "ObjectInfoDisplayLists";
	const int itemsCount = pINI->GetKeyCount(section);
	for (int i = 0; i < itemsCount; ++i)
	{
		char value[TEXT_BUFFER_SIZE] = { 0 };
		pINI->ReadString(section, pINI->GetKeyName(section, i), "", value);
		if (std::strlen(value) == TEXT_BUFFER_SIZE - 1)
			Log("[ObjectInfo] Warning: preset %d is longer than %d characters and was cut\n", i, (int)TEXT_BUFFER_SIZE - 1);
		ObjectInfoDisplay::DisplayLists.push_back(ParsePresetList(value));
	}

	ObjectInfoDisplay::DisplayOffsetX = pINI->ReadInteger("ObjectInfoDisplayOffset", "X", 0);
	ObjectInfoDisplay::DisplayOffsetY = pINI->ReadInteger("ObjectInfoDisplayOffset", "Y", 15);

	TriggerDebugStartX = pINI->ReadInteger("TriggerDebugPosition", "X", TriggerDebugStartX);
	TriggerDebugStartY = pINI->ReadInteger("TriggerDebugPosition", "Y", TriggerDebugStartY);

	AITriggerDebugStartX = pINI->ReadInteger("AITriggerDebugPosition", "X", AITriggerDebugStartX);
	AITriggerDebugStartY = pINI->ReadInteger("AITriggerDebugPosition", "Y", AITriggerDebugStartY);

	CloseConfig(pINI);
	return 0;
}

extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		const HMODULE hExe = GetModuleHandle(nullptr);
		if (!hExe)
			return FALSE;

		const auto* pDos = reinterpret_cast<const IMAGE_DOS_HEADER*>(hExe);
		if (!pDos || pDos->e_magic != IMAGE_DOS_SIGNATURE)
			return FALSE;

		const auto* pNt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
			reinterpret_cast<const unsigned char*>(hExe) + pDos->e_lfanew);
		if (!pNt || pNt->Signature != IMAGE_NT_SIGNATURE)
			return FALSE;

		if (!IsSupportedGameTimestamp(pNt->FileHeader.TimeDateStamp))
			return FALSE;
	}
	return TRUE;
}

DEFINE_HOOK(0x52D21F, InitRules_ForceDebugKeysEnabled, 6)
{
	CCINIClass* const pINI_RULES = CCINIClass::INI_Rules;
	if (pINI_RULES)
	{
		pINI_RULES->WriteBool("GlobalControls", "DebugKeysEnabled", true);
	}
	return 0;
}
