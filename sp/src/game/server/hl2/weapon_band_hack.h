#pragma once

#include "cbase.h"
#include "basehlcombatweapon_shared.h"

#ifdef CLIENT_DLL
#define CWeaponBandHack C_WeaponBandHack
#endif

class CWeaponBandHack : public CBaseHLCombatWeapon
{
public:
    DECLARE_CLASS(CWeaponBandHack, CBaseHLCombatWeapon);
    DECLARE_NETWORKCLASS();
    DECLARE_PREDICTABLE();
    DECLARE_DATADESC();

    CWeaponBandHack();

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
    CWeaponBandHack(const CWeaponBandHack&);
};