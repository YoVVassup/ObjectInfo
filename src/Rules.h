#pragma once

// ============================================================================
// Rules.h - INI config helpers
// ============================================================================

#include <YRPP.h>
#include <Helpers/Macro.h>
#include "DisplayList.h"

// ============================================================================
// INI Config Helpers
// ============================================================================

/// Opens and reads a CCINIClass from a file. Returns nullptr on failure.
/// Caller is responsible for calling CloseConfig() on the returned pointer.
inline CCINIClass* OpenConfig(const char* file) {
	CCINIClass* pINI = GameCreate<CCINIClass>();

	if (pINI) {
		CCFileClass* cfg = GameCreate<CCFileClass>(file);

		if (cfg) {
			if (cfg->Exists()) {
				pINI->ReadCCFile(cfg);
			}
			GameDelete(cfg);
		}
	}

	return pINI;
}

/// Safely deletes a CCINIClass created by OpenConfig and nulls the pointer.
inline void CloseConfig(CCINIClass*& pINI) {
	if (pINI) {
		GameDelete(pINI);
		pINI = nullptr;
	}
}
