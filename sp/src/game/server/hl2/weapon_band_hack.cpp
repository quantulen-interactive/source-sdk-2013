#include "cbase.h"
#include "ai_basenpc.h"
#include "ai_memory.h"
#include "basecombatcharacter.h"
#include "basehlcombatweapon.h"
#include "BasePropDoor.h"
#include "eventqueue.h"
#include "game.h"
#include "gamestats.h"
#include "IEffects.h"
#include "in_buttons.h"
#include "npcevent.h"
#include "player.h"
#include "props.h"
#include "rumble_shared.h"
#include "soundent.h"
#include "te_effect_dispatch.h" 
#include "weapon_band_hack.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED(WeaponBandHack, DT_WeaponBandHack)

BEGIN_NETWORK_TABLE(CWeaponBandHack, DT_WeaponBandHack)
END_NETWORK_TABLE()

BEGIN_DATADESC(CWeaponBandHack)
DEFINE_FIELD(m_bMastermindLowPowerPlayed, FIELD_BOOLEAN),
END_DATADESC()

BEGIN_PREDICTION_DATA(CWeaponBandHack)
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS(weapon_band_hack, CWeaponBandHack);
PRECACHE_WEAPON_REGISTER(weapon_band_hack);

// Constructor
CWeaponBandHack::CWeaponBandHack()
{
}

void CWeaponBandHack::Precache()
{
    BaseClass::Precache();
    PrecacheScriptSound("Band.HackSuccess");
    PrecacheScriptSound("Band.HackDenied");
    PrecacheScriptSound("k_lab.eyescanner_fail");
    //PrecacheParticleSystem("ManhackSparks");
}

void CWeaponBandHack::Spawn()
{
    BaseClass::Spawn();
    m_bMastermindLowPowerPlayed = false;
    SetModel("");
}

bool CWeaponBandHack::Deploy()
{
    return BaseClass::Deploy();
}

bool CWeaponBandHack::Holster(CBaseCombatWeapon* pSwitchingTo)
{
    return BaseClass::Holster(pSwitchingTo);
}

void CWeaponBandHack::PrimaryAttack()
{
    // Get player, return if NULL
    CBasePlayer* pOwner = ToBasePlayer(GetOwner());

    if (!pOwner || pOwner->ArmorValue() < 15) {
        EmitSound("Band.HackDenied"); return;
    }

    // Set cooldown to prevent spam
    m_flNextPrimaryAttack = gpGlobals->curtime + 0.5f;

    // TraceLine
    trace_t tr;
    Vector vecSrc = pOwner->EyePosition();
    Vector vecDir;
    pOwner->EyeVectors(&vecDir);
    Vector vecEnd = vecSrc + vecDir * 120.0f;

    UTIL_TraceLine(vecSrc, vecEnd, MASK_SHOT, pOwner, COLLISION_GROUP_NONE, &tr);

    // Did we hit anything? Return if we didn't
    if (!tr.m_pEnt) return;

    // Define entity, check if entity is prop_door_rotating
    CBaseEntity* pEnt = tr.m_pEnt;
    CBasePropDoor* pDoor = dynamic_cast<CBasePropDoor*>(pEnt);

    if (pDoor && pDoor->IsDoorLocked())
    {
        if (m_iBandLevel < pDoor->GetMinBandLevel()) {
            UTIL_ShowMessage("COMPLEX_CONSOLE", pOwner);
            EmitSound("k_lab.eyescanner_fail");
            return;
        }

        Vector vecKeypadPos;
        int iAttachment = pDoor->LookupAttachment("panel");

        if (iAttachment > 0)
            pDoor->GetAttachment(iAttachment, vecKeypadPos);
        else
        {
            Vector vForward, vRight, vUp;
            pDoor->GetVectors(&vForward, &vRight, &vUp);
            vecKeypadPos = pDoor->GetAbsOrigin() + (vRight * 44.0f) + (vUp * 48.0f) + (vForward * 2.0f);
        }

        g_pEffects->Sparks(vecKeypadPos);

        pDoor->AcceptInput("Unlock", pOwner, pOwner, variant_t(), 0);
        pDoor->AcceptInput("Open", pOwner, pOwner, variant_t(), 0);
        pDoor->EmitSound("Band.HackSuccess");
        pOwner->SetArmorValue(pOwner->ArmorValue() - 15);

        CheckForPowerComment();
        return;
    }

    // Define full targetname, return if NULL
    const char* szName = pEnt->GetEntityName().ToCStr();
    if (!(szName && szName[0] != '\0')) return;

    bool bIsAlarm = strstr(szName, "alarm") != NULL;
    bool bIsButton = strstr(szName, "button") != NULL;
    bool bIsCam = strstr(szName, "cam") != NULL;
    bool bIsMail = strstr(szName, "mail") != NULL;

    if (bIsButton && (bIsCam || bIsAlarm || bIsMail)) {
        pOwner->SetArmorValue(pOwner->ArmorValue() - 15); // Deplete power
        pOwner->EmitSound("Band.HackSuccess");

        // Prepare base name
        char szBase[128];
        Q_strncpy(szBase, szName, sizeof(szBase));
        char* pSuffix = Q_stristr(szBase, "_button");
        if (pSuffix) *pSuffix = '\0'; // Strip "_button"

        g_EventQueue.AddEvent(UTIL_VarArgs("%s_hint", szBase), "Kill", variant_t(), 0.0f, pOwner, pOwner);
        g_EventQueue.AddEvent(szName, "Kill", variant_t(), 0.1f, pOwner, pOwner);
        pEnt->AcceptInput("Press", pOwner, pOwner, variant_t(), 0);

        if (bIsAlarm) // touching an alarm_button
        {
            variant_t varBlueScreenSkin;
            varBlueScreenSkin.SetInt(4);

            pOwner->SetHealth(100);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor", szBase), "Skin", varBlueScreenSkin, 0.0f, pOwner, pOwner);
            UTIL_ShowMessage("ALARM_RESET", pOwner);
        }

        else if (bIsCam) // touching a cam_button
        {
            // Directly kill npc_metropolice
            CBaseEntity* pNPC = gEntList.FindEntityByName(NULL, UTIL_VarArgs("%s_npc", szBase));
            if (pNPC) UTIL_Remove(pNPC);

            g_EventQueue.AddEvent(UTIL_VarArgs("%s_viewport", szBase), "Kill", variant_t(), 0.1f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor", szBase), "SetCamera", variant_t(), 0.0f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor_preview", szBase), "SetCamera", variant_t(), 0.0f, pOwner, pOwner);

            variant_t varZero; varZero.SetFloat(0.0f);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_model", szBase), "SetPlaybackRate", varZero, 0.0f, pOwner, pOwner);

            UTIL_ShowMessage("CAM_OVERRIDE", pOwner);
        }

        else if (bIsMail) // touching a mail_button
            UTIL_ShowMessage(V_strupr(szBase), pOwner);

        CheckForPowerComment();
    }
    else EmitSound("Band.HackDenied");
}

void CWeaponBandHack::SecondaryAttack()
{
    // intentionally empty
}

bool CWeaponBandHack::HasAnyAmmo()
{
    return true;
}

void CWeaponBandHack::ItemPostFrame()
{
    CBasePlayer* pOwner = ToBasePlayer(GetOwner());
    if (!pOwner)
        return;

    // Only fire after cooldown expires
    if ((pOwner->m_nButtons & IN_ATTACK) && (m_flNextPrimaryAttack <= gpGlobals->curtime))
        PrimaryAttack();

    BaseClass::ItemPostFrame();
}

void CWeaponBandHack::CheckForPowerComment()
{
    CBasePlayer* pOwner = ToBasePlayer(GetOwner());

    // Check if power is now low and we haven't played the line yet
    if (pOwner->ArmorValue() < 15 && !m_bMastermindLowPowerPlayed)
    {
        
        if (FStrEq(STRING(gpGlobals->mapname), "heist_ground_01"))
        {
            engine->ClientCommand(pOwner->edict(), "playgamesound Mastermind.Ground.08\n");
            m_bMastermindLowPowerPlayed = true; // Mark as played in savefile so it never plays again
            return;
        } 
    }
}