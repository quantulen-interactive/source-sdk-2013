//#include "cbase.h"
//#include "hudelement.h"
//#include "hud_macros.h"
//#include "iclientmode.h"
//#include <vgui_controls/EditablePanel.h>
//#include <vgui_controls/Label.h>
//#include <vgui/IScheme.h>
//#include <vgui/ILocalize.h>
//
//using namespace vgui;
//
//class CHudObjectives : public CHudElement, public EditablePanel
//{
//    DECLARE_CLASS_SIMPLE(CHudObjectives, EditablePanel);
//
//public:
//    CHudObjectives(const char* pElementName);
//    virtual void Init();
//    virtual void VidInit();
//    virtual void OnThink();
//    virtual void Paint();
//    virtual void ApplySchemeSettings(IScheme* pScheme);
//
//    // Message handler to receive objectives from server
//    void MsgFunc_UpdateObjectives(bf_read& msg);
//
//private:
//    CUtlVector<char*> m_Objectives;
//    bool m_bVisibleByMessage;
//    float m_flFadeTime;
//
//    Label* m_pTitleLabel;
//    CUtlVector<Label*> m_pObjectiveLabels;
//
//    CPanelAnimationVar(Color, m_BgColor, "BgColor", "0 0 0 128");
//};
//
//DECLARE_HUDELEMENT(CHudObjectives);
//DECLARE_HUD_MESSAGE(CHudObjectives, UpdateObjectives);
//
//CHudObjectives::CHudObjectives(const char* pElementName) : CHudElement(pElementName), EditablePanel(NULL, "HudObjectives")
//{
//    vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFile("resource/ClientScheme.res", "ClientScheme");
//    SetScheme(scheme);
//
//    m_pTitleLabel = new Label(this, "ObjectiveTitle", "#OBJ_Title");
//    m_bVisibleByMessage = false;
//    m_flFadeTime = 0.0f;
//}
//
//void CHudObjectives::Init()
//{
//    HOOK_HUD_MESSAGE(CHudObjectives, UpdateObjectives);
//}
//
//void CHudObjectives::VidInit()
//{
//    m_Objectives.PurgeAndDeleteElements();
//}
//
//void CHudObjectives::MsgFunc_UpdateObjectives(bf_read& msg)
//{
//    // Clean up old strings
//    m_Objectives.PurgeAndDeleteElements();
//
//    int count = msg.ReadShort();
//    for (int i = 0; i < count; i++)
//    {
//        char buffer[256];
//        msg.ReadString(buffer, sizeof(buffer));
//        m_Objectives.AddToTail(深copyString(buffer)); // Helper to allocate memory
//    }
//
//    // Trigger auto-show when a new objective is added
//    m_bVisibleByMessage = true;
//    m_flFadeTime = gpGlobals->curtime + 5.0f; // Show for 5 seconds
//}
//
//void CHudObjectives::OnThink()
//{
//    // 1. Check Key Bind (e.g., 'TAB' or a custom 'OBJECTIVES' bind)
//    bool bKeyHeld = false;
//    C_BasePlayer* pPlayer = C_BasePlayer::GetLocalPlayer();
//    if (pPlayer && (pPlayer->m_nButtons & IN_SCORE)) // Reusing TAB/Scoreboard for now
//    {
//        bKeyHeld = true;
//    }
//
//    // 2. Logic for visibility
//    if (bKeyHeld || (m_bVisibleByMessage && gpGlobals->curtime < m_flFadeTime))
//    {
//        SetAlpha(255);
//    }
//    else
//    {
//        m_bVisibleByMessage = false;
//        SetAlpha(0);
//    }
//
//    // 3. Dynamic Height Calculation
//    int iLineHeight = 20;
//    int iPadding = 10;
//    int iContentHeight = iPadding + (m_Objectives.Count() + 1) * iLineHeight;
//
//    SetSize(200, iContentHeight);
//    SetPos(16, ScreenHeight() / 2 - iContentHeight / 2);
//}
//
//void CHudObjectives::Paint()
//{
//    // Draw the background box
//    DrawBox(0, 0, GetWide(), GetTall(), m_BgColor, 1.0f);
//
//    // Update Title
//    m_pTitleLabel->SetBounds(0, 5, GetWide(), 20);
//    m_pTitleLabel->SetText("#OBJ_Header");
//    m_pTitleLabel->SetContentAlignment(Label::a_center);
//
//    // Draw Objectives
//    for (int i = 0; i < m_Objectives.Count(); i++)
//    {
//        wchar_t* pLocalized = g_pVGuiLocalize->Find(m_Objectives[i]);
//        if (pLocalized)
//        {
//            surface()->DrawSetTextPos(10, 30 + (i * 20));
//            surface()->DrawPrintText(pLocalized, wcslen(pLocalized));
//        }
//    }
//}