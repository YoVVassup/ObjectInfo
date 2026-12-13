#pragma once

// ============================================================================
// GameVersion.h - Target game version check
//
// ObjectInfo targets Yuri's Revenge 1.001 only. This helper keeps that rule in
// one testable place.
// ============================================================================


// gamemd.exe 1.001 has no version resource that can be read safely under the
// loader lock, and its Syringe checksum is not published. Its PE time stamp is
// the stable build identifier, so it is the check used here.
constexpr unsigned SupportedGameTimestamp = 0x3BDF544Eu;

/// True when the executable time stamp matches gamemd.exe 1.001.
inline bool IsSupportedGameTimestamp(unsigned timestamp)
{
	return timestamp == SupportedGameTimestamp;
}
