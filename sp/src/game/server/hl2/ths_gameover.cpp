#include "cbase.h"
#include "player.h"
#include "util.h"
#include "vscript_server.h"

void TriggerGameOver()
{
    CBasePlayer* pPlayer = UTIL_GetLocalPlayer();

    if (!pPlayer)
        return;

    color32 black = { 32,63,100,200 };
    UTIL_ScreenFade(pPlayer, black, 3, 3, FFADE_OUT);

    // Show message
    UTIL_ShowMessage("#THS_GameOver_AlarmLevel", pPlayer);

    // Freeze player
    pPlayer->AddFlag(FL_FROZEN);
}

BEGIN_SCRIPTDESC_ROOT_NAMED(CTHSScriptBindings, "THSBindings", SCRIPT_SINGLETON)
DEFINE_SCRIPTFUNC(TriggerGameOver, "Triggers the game over sequence (alarm)")
END_SCRIPTDESC();