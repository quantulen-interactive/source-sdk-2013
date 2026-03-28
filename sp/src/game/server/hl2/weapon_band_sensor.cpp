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
#include "weapon_band_sensor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED(WeaponBandSensor, DT_WeaponBandSensor)

BEGIN_NETWORK_TABLE(CWeaponBandSensor, DT_WeaponBandSensor)
END_NETWORK_TABLE()

BEGIN_DATADESC(CWeaponBandSensor)
DEFINE_FIELD(m_bMastermindLowPowerPlayed, FIELD_BOOLEAN),
END_DATADESC()

BEGIN_PREDICTION_DATA(CWeaponBandSensor)
END_PREDICTION_DATA()

LINK_ENTITY_TO_CLASS(weapon_band_sensor, CWeaponBandSensor);
PRECACHE_WEAPON_REGISTER(weapon_band_sensor);

// Constructor
CWeaponBandSensor::CWeaponBandSensor()
{}

void CWeaponBandSensor::Precache()
{
    BaseClass::Precache();
    PrecacheScriptSound("Band.HackSuccess");
    PrecacheScriptSound("Band.HackDenied");
    PrecacheScriptSound("k_lab.eyescanner_fail");
    //PrecacheParticleSystem("ManhackSparks");
}

void CWeaponBandSensor::Spawn()
{
    BaseClass::Spawn();
    m_bMastermindLowPowerPlayed = false;
    SetModel("");
}

bool CWeaponBandSensor::Deploy()
{
    return BaseClass::Deploy();
}

bool CWeaponBandSensor::Holster(CBaseCombatWeapon* pSwitchingTo)
{
    return BaseClass::Holster(pSwitchingTo);
}

void CWeaponBandSensor::PrimaryAttack()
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

    char* hintIntent = "Kill";
    if (bIsAlarm) hintIntent = "EndHint";

    if (bIsButton && (bIsCam || bIsAlarm || bIsMail)) {
        pOwner->SetArmorValue(pOwner->ArmorValue() - 15); // Deplete power
        pOwner->EmitSound("Band.HackSuccess");

        // Prepare base name
        char szBaseName[256];
        Q_strncpy(szBaseName, szName, sizeof(szBaseName));
        char* pSuffix = strstr(szBaseName, "_button");
        if (pSuffix) *pSuffix = '\0'; // Strip "_button"

        g_EventQueue.AddEvent(UTIL_VarArgs("%s_hint", szBaseName), hintIntent, variant_t(), 0.0f, pOwner, pOwner);
        pEnt->AcceptInput("Press", pOwner, pOwner, variant_t(), 0);

        if (bIsAlarm) // touching an alarm_button
        {
            variant_t varOriginalSkin; varOriginalSkin.SetInt(5);
            variant_t varBlueScreenSkin; varBlueScreenSkin.SetInt(4);

            pOwner->SetHealth(100);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor", szBaseName), "Skin", varOriginalSkin, 0.0f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor", szBaseName), "Skin", varBlueScreenSkin, 9.75f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_hint", szBaseName), "ShowHint", variant_t(), 9.75f, pOwner, pOwner);
            UTIL_ShowMessage("ALARM_RESET", pOwner);
        }

        else if (bIsCam) // touching a cam_button
        {
            variant_t varZero; varZero.SetFloat(0.0f);

            // Directly kill npc_metropolice
            CBaseEntity* pNPC = gEntList.FindEntityByName(NULL, UTIL_VarArgs("%s_npc", szBaseName));
            if (pNPC) pNPC->AcceptInput("Kill", pOwner, pOwner, variant_t(), 0);

            g_EventQueue.AddEvent(UTIL_VarArgs("%s_viewport", szBaseName), "Kill", variant_t(), 0.1f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor", szBaseName), "SetCamera", variant_t(), 0.0f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_monitor_preview", szBaseName), "SetCamera", variant_t(), 0.0f, pOwner, pOwner);
            g_EventQueue.AddEvent(UTIL_VarArgs("%s_model", szBaseName), "SetPlaybackRate", varZero, 0.0f, pOwner, pOwner);
            g_EventQueue.AddEvent(szName, "Kill", variant_t(), 0.2f, pOwner, pOwner);
            UTIL_ShowMessage("CAM_OVERRIDE", pOwner);
        }

        else if (bIsMail) // touching a mail_button
        {
            g_EventQueue.AddEvent(szName, "Kill", variant_t(), 0.2f, pOwner, pOwner);
            UTIL_ShowMessage(V_strupr(szBaseName), pOwner);
        }

        CheckForPowerComment();
    }
    else EmitSound("Band.HackDenied");
}

void CWeaponBandSensor::SecondaryAttack()
{
    // intentionally empty
}

bool CWeaponBandSensor::HasAnyAmmo()
{
    return true;
}

void CWeaponBandSensor::ItemPostFrame()
{
    CBasePlayer* pOwner = ToBasePlayer(GetOwner());
    if (!pOwner)
        return;

    // Only fire after cooldown expires
    if ((pOwner->m_nButtons & IN_ATTACK) && (m_flNextPrimaryAttack <= gpGlobals->curtime))
        PrimaryAttack();

    BaseClass::ItemPostFrame();
}

void CWeaponBandSensor::CheckForPowerComment()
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