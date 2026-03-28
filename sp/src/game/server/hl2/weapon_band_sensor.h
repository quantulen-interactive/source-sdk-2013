#pragma once

#include "cbase.h"
#include "basehlcombatweapon_shared.h"

#ifdef CLIENT_DLL
#define CWeaponBandSensor C_WeaponBandSensor
#endif

class CWeaponBandSensor : public CBaseHLCombatWeapon
{
public:
    DECLARE_CLASS(CWeaponBandSensor, CBaseHLCombatWeapon);
    DECLARE_NETWORKCLASS();
    DECLARE_PREDICTABLE();
    DECLARE_DATADESC();

    CWeaponBandSensor();

    int m_iBandLevel = 1;
    bool m_bMastermindLowPowerPlayed;

    virtual void Precache();
    virtual void Spawn();

    virtual bool Deploy();
    virtual bool Holster(CBaseCombatWeapon* pSwitchingTo);

    virtual void PrimaryAttack();
    virtual void SecondaryAttack();

    virtual bool HasAnyAmmo();
    virtual void ItemPostFrame();

    virtual void CheckForPowerComment();

private:
    CWeaponBandSensor(const CWeaponBandSensor&);
};