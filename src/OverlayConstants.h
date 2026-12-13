#pragma once

// ============================================================================
// OverlayConstants.h - Build, color and game logic constants for ObjectInfo
// ============================================================================

#include "DisplayList.h"

// Build Constants
// ============================================================================

#define STACK_OFFS(cur_offset, wanted_offset) STACK_OFFSET(cur_offset, -(wanted_offset))

#define RECT_COUNT 256              // Max trigger entries per page in debug overlay
#define TASKFORCE_MAX_ENTRIES 6     // Max unit types in a TaskForce definition
#define SCREEN_EDGE_MARGIN 80       // Pixels off-screen before hiding overlay
#define SCREEN_BOTTOM_THRESHOLD 150 // Min distance from bottom to flip overlay upward
#define TEXT_LINE_HEIGHT 14         // Pixel height of one text line
#define TRIGGER_PANEL_BOTTOM_MARGIN 100 // Space kept free below the trigger list
#define DESTROYED_TRIGGERS_MAX 1024 // Max expired triggers kept in memory
#define OUTLINE_RADIUS 2            // Outline thickness for DrawTextOutline
#define APPEND_BUFFER_SIZE 0x400    // 1024 bytes for append format buffer

// ============================================================================
// Color Constants (RGB565 format for game surface)
// ============================================================================

#define COLOR_TRIGGER_ENABLED    RGB8882RGB565(0, 180, 0)    // Active trigger
#define COLOR_TRIGGER_DISABLED   RGB8882RGB565(140, 140, 140) // Disabled trigger
#define COLOR_TRIGGER_DESTROYED  RGB8882RGB565(200, 60, 60)  // Expired/destroyed trigger
#define COLOR_TRIGGER_LOW_WEIGHT RGB8882RGB565(200, 200, 60)  // Weight below threshold
#define COLOR_HEADER_DIM         RGB8882RGB565(100, 100, 100) // Dimmed column headers
#define COLOR_PAGE_INFO          RGB8882RGB565(150, 150, 150) // Page indicator text

// ============================================================================
// Game Logic Constants
// ============================================================================

// Factory GetProgress() returns values up to this maximum
#define FACTORY_PROGRESS_MAX 54

// AI trigger weight that forces immediate execution
#define AI_TRIGGER_FIRE_IMMEDIATELY_WEIGHT 5000.0

// AI trigger is flagged as low weight when ratio to max is below this
#define AI_TRIGGER_LOW_WEIGHT_RATIO 0.2

// ============================================================================
