#include "cbase.h"

class CLogicObjectiveManager : public CLogicalEntity
{
public:
	DECLARE_CLASS(CLogicObjectiveManager, CLogicalEntity);

	void InputAddObjective(inputdata_t& inputdata);
	void InputCompleteObjective(inputdata_t& inputdata);
	//void InputRemoveObjective(inputdata_t& inputdata);
	//void InputClearAll(inputdata_t& inputdata);
	//void InputShowObjectives(inputdata_t& inputdata);

	DECLARE_DATADESC();

private:
	CUtlVector<string_t> m_ActiveObjectives;
	//void RefreshObjectiveDisplay(CBasePlayer* pPlayer);
};

BEGIN_DATADESC(CLogicObjectiveManager)

DEFINE_INPUTFUNC(FIELD_STRING, "AddObjective", InputAddObjective),
DEFINE_INPUTFUNC(FIELD_STRING, "CompleteObjective", InputCompleteObjective),
//DEFINE_INPUTFUNC(FIELD_STRING, "RemoveObjective", InputRemoveObjective),
//DEFINE_INPUTFUNC(FIELD_VOID, "ClearAllObjectives", InputClearAll),
//DEFINE_INPUTFUNC(FIELD_VOID, "ShowObjectives", InputShowObjectives),
END_DATADESC()

LINK_ENTITY_TO_CLASS(logic_objective_manager, CLogicObjectiveManager);

void CLogicObjectiveManager::InputAddObjective(inputdata_t &inputdata)
{
    string_t szObj = inputdata.value.StringID();
    if (szObj == NULL_STRING) return;

    // Prevent internal duplicates
    for (int i = 0; i < m_ActiveObjectives.Count(); i++)
    {
        if (m_ActiveObjectives[i] == szObj) return;
    }

    m_ActiveObjectives.AddToTail(szObj);

    // Display objective on screen
    CBasePlayer *pPlayer = UTIL_PlayerByIndex(1);
    if (pPlayer)
        UTIL_ShowMessage(STRING(szObj), pPlayer);

    //RefreshObjectiveDisplay(pPlayer);
}

void CLogicObjectiveManager::InputCompleteObjective(inputdata_t& inputdata)
{
	string_t szObj = inputdata.value.StringID();
	if (szObj == NULL_STRING) return;

	// Remove from the internal list
	for (int i = 0; i < m_ActiveObjectives.Count(); i++)
	{
		if (m_ActiveObjectives[i] == szObj) {
			m_ActiveObjectives.Remove(i);
			break;
		}
	}

	CBasePlayer* pPlayer = UTIL_PlayerByIndex(1);
	if (pPlayer)
	{
		const char *pszOriginal = STRING(szObj);
		const char *pszSuffix = "_COMPLETED";
		
		bool bHasSuffix = false;
		size_t nLen = strlen(pszOriginal);
		size_t nSuffixLen = strlen(pszSuffix);

		if (nLen >= nSuffixLen && Q_stricmp(pszOriginal + (nLen - nSuffixLen), pszSuffix) == 0)
			bHasSuffix = true;

		// Don't bother appending _COMPLETED if it's there already (duh)
		if (bHasSuffix)
			UTIL_ShowMessage(pszOriginal, pPlayer);
		else
		{
			// Doesn't have it, append it into a buffer
			char szBuffer[256];
			Q_snprintf(szBuffer, sizeof(szBuffer), "%s%s", pszOriginal, pszSuffix);
			UTIL_ShowMessage(szBuffer, pPlayer);
		}

		pPlayer->EmitSound("HL2Player.TrainBeaconTick");
	}
	
	//RefreshObjectiveDisplay(pPlayer);
}
//
//// InputRemoveObjective remains silent as requested
//void CLogicObjectiveManager::InputRemoveObjective(inputdata_t& inputdata)
//{
//	string_t szObj = inputdata.value.StringID();
//	for (int i = 0; i < m_ActiveObjectives.Count(); i++)
//	{
//		if (FStrEq(STRING(m_ActiveObjectives[i]), STRING(szObj)))
//		{
//			m_ActiveObjectives.Remove(i);
//			break;
//		}
//	}
//
//	CBasePlayer* pPlayer = UTIL_PlayerByIndex(1);
//	RefreshObjectiveDisplay(pPlayer);
//}
//
//// Fixed: This function was declared but not defined!
//void CLogicObjectiveManager::InputClearAll(inputdata_t& inputdata)
//{
//	m_ActiveObjectives.Purge();
//	InputShowObjectives(inputdata);
//}
//
//void CLogicObjectiveManager::InputShowObjectives(inputdata_t& inputdata)
//{
//	CBasePlayer* pPlayer = UTIL_PlayerByIndex(1);
//	if (pPlayer) RefreshObjectiveDisplay(pPlayer);
//}
//
//void CLogicObjectiveManager::RefreshObjectiveDisplay(CBasePlayer* pPlayer)
//{
//	// Construct the menu string
//	char szMenuString[512];
//
//	if (m_ActiveObjectives.Count() == 0)
//	{
//		// Send an empty string to clear the hud_menu
//		Q_strncpy(szMenuString, "", sizeof(szMenuString));
//	}
//	else
//	{
//		Q_strncpy(szMenuString, "CURRENT OBJECTIVES\n------------------\n", sizeof(szMenuString));
//
//		for (int i = 0; i < m_ActiveObjectives.Count(); i++)
//		{
//			char szLine[128];
//			// Using • for a clean list look
//			Q_snprintf(szLine, sizeof(szLine), "• %s\n", STRING(m_ActiveObjectives[i]));
//			Q_strncat(szMenuString, szLine, sizeof(szMenuString), COPY_ALL_CHARACTERS);
//		}
//	}
//
//	// Send to hud_menu
//	CSingleUserRecipientFilter user(pPlayer);
//	user.MakeReliable();
//
//	UserMessageBegin(user, "ShowMenu");
//	WRITE_SHORT(0x0000); // No slots (prevents number keys from interfering)
//	WRITE_CHAR(-1);      // -1 means it stays on screen
//	WRITE_BYTE(false);
//	WRITE_STRING(szMenuString);
//	MessageEnd();
//}