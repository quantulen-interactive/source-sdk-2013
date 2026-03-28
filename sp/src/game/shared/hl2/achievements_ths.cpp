#include "cbase.h"

#if GAME_DLL

#include "achievementmgr.h"
#include "baseachievement.h"

CAchievementMgr g_AchievementMgrTHS; // Global achievement manager for The Heist Source.

#define ACHIEVEMENT_THS_COMPLETE_GROUND_FLOOR 1

DECLARE_MAP_EVENT_ACHIEVEMENT(ACHIEVEMENT_THS_COMPLETE_GROUND_FLOOR, "THS_COMPLETE_GROUND_FLOOR", 1);

#endif // GAME_DLL