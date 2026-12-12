#pragma once

// ============================================================================
// TriggerPaging.h - Page arithmetic for the Trigger Debug list
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <algorithm>

/// Rows of one page of the Trigger Debug list.
struct TriggerPage
{
	int index = 0;      // page index after clamping
	int first = 0;      // first row of the page
	int end = 0;        // one past the last row of the page
	bool atEnd = false; // the page is the last one
};

/// Clamps pageIndex into the valid range and works out the rows it covers.
/// pageSize must be at least 1; the caller clamps it.
inline TriggerPage GetTriggerPage(int itemCount, int pageSize, int pageIndex)
{
	// A full list has no empty trailing page: 20 rows of 10 make two pages.
	const int lastPage = itemCount > 0 ? (itemCount - 1) / pageSize : 0;

	TriggerPage page;
	page.index = std::clamp(pageIndex, 0, lastPage);
	page.first = page.index * pageSize;
	page.end = std::min(itemCount, page.first + pageSize);
	page.atEnd = page.end >= itemCount;

	return page;
}
