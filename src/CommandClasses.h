#pragma once

// ============================================================================
// CommandClasses.h - Custom hotkey command declarations for ObjectInfo
// ============================================================================

#include <YRPP.h>
#include <Helpers/Macro.h>
#include <CommandClass.h>
#include "GeneralUtils.h"

// Command Classes - Registered as hotkey commands in the game engine
// ============================================================================

/// Dumps all trigger data to debug.log for external analysis.
class TriggerInfoClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "Dump Trigger Info"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DUMP_TRIGGER_INFO", L"Dump Trigger Info");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DUMP_TRIGGER_INFO_DESC", L"Dump Trigger Info to debug.log.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Logs the frame and name of every executed trigger to debug.log.
/// Ported from Handama's commit 9f9cdbe ("add log trigger execution command").
class TriggerExecuteLogClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "Log Trigger Execute"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_EXECUTE_LOG", L"Log Trigger Execute");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_EXECUTE_LOG_DESC", L"Log each executed trigger's frame and name to debug.log.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Toggles the interactive trigger debug panel.
class TriggerDebugClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "Trigger Debug Mode"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_MODE", L"Trigger Debug Mode");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_MODE_DESC", L"Enable Trigger Debug Mode.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Scrolls the trigger debug list up one page.
class TriggerDebugPageUpClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "Trigger Debug Page Up"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_PAGEUP", L"Trigger Debug Page Up");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_PAGEUP_DESC", L"Trigger Debug Page Up.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Scrolls the trigger debug list down one page.
class TriggerDebugPageDownClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "Trigger Debug Page Down"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_PAGEDOWN", L"Trigger Debug Page Down");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_TRIGGER_DEBUG_PAGEDOWN_DESC", L"Trigger Debug Page Down.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Toggles the AI Trigger Types decision-making panel.
class AITriggerDebugClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "AI Trigger Debug Mode"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_MODE", L"AI Trigger Debug Mode");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_MODE_DESC", L"Display AI Trigger Types decision-making status for each house.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Scrolls the AI trigger debug list up one page.
class AITriggerDebugPageUpClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "AI Trigger Debug Page Up"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_PAGEUP", L"AI Trigger Debug Page Up");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_PAGEUP_DESC", L"AI Trigger Debug Page Up.");
	}
	virtual void Execute(WWKey eInput) const override;
};

/// Scrolls the AI trigger debug list down one page.
class AITriggerDebugPageDownClass : public CommandClass
{
public:
	virtual const char* GetName() const override { return "AI Trigger Debug Page Down"; }
	virtual const wchar_t* GetUIName() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_PAGEDOWN", L"AI Trigger Debug Page Down");
	}
	virtual const wchar_t* GetUICategory() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_DEVELOPMENT", L"Development");
	}
	virtual const wchar_t* GetUIDescription() const override
	{
		return GeneralUtils::LoadStringUnlessMissing("TXT_AI_TRIGGER_DEBUG_PAGEDOWN_DESC", L"AI Trigger Debug Page Down.");
	}
	virtual void Execute(WWKey eInput) const override;
};

// ============================================================================
