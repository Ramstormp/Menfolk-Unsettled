#include "CvGameCoreDLL.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <algorithm>

// Menfolk: gold that the king asked for and that the player promised to send later ("ask for time", CvDiplomacy.py).
// It is due after MENFOLK_CROWN_DEBT_TURNS turns with MENFOLK_CROWN_DEBT_INTEREST percent on top, and can be paid sooner with a click below the gold.
// On the last day the king takes it himself. If there is not enough he takes what there is, and that is worse than to have refused at once.

static const int WARNING_TURNS = 3;

static void sendMessage(PlayerTypes ePlayer, const CvWString& szText, bool bGood)
{
	gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), szText, NULL, MESSAGE_TYPE_MAJOR_EVENT, NULL, bGood ? COLOR_GREEN : COLOR_RED);
}

static void updateInterface(PlayerTypes ePlayer)
{
	if (ePlayer == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(GameData_DIRTY_BIT, true);
	}
}

int CvPlayer::getCrownDebtInfo(int iInfo) const
{
	switch (iInfo)
	{
	case 0: return m_iCrownDebt;
	case 1: return m_iCrownDebtTurns;
	case 2: return GC.getDefineINT("MENFOLK_CROWN_DEBT_INTEREST");
	case 3: return GC.getDefineINT("MENFOLK_CROWN_DEBT_TURNS");
	case 4: return GC.getDefineINT("MENFOLK_CROWN_DEBT_BROKEN_TAX");
	default: return 0;
	}
}

void CvPlayer::startCrownDebt(int iGold)
{
	if (iGold <= 0 || m_iCrownDebt > 0)
	{
		return;
	}
	m_iCrownDebt = iGold * (100 + GC.getDefineINT("MENFOLK_CROWN_DEBT_INTEREST")) / 100;
	m_iCrownDebtTurns = std::max(1, GC.getDefineINT("MENFOLK_CROWN_DEBT_TURNS"));
	updateInterface(getID());
}

// the king leaves the player alone for as long as after any other demand
void CvPlayer::endCrownDebt()
{
	m_iCrownDebt = 0;
	m_iCrownDebtTurns = 0;
	const PlayerTypes eKing = getParent();
	if (eKing != NO_PLAYER)
	{
		CvPlayerAI& kKing = GET_PLAYER(eKing);
		const int iDelay = GC.getLeaderHeadInfo(kKing.getPersonalityType()).getContactDelay(CONTACT_DEMAND_TRIBUTE);
		kKing.AI_changeContactTimer(getID(), CONTACT_DEMAND_TRIBUTE, std::max(0, iDelay - kKing.AI_getContactTimer(getID(), CONTACT_DEMAND_TRIBUTE)));
	}
	updateInterface(getID());
}

void CvPlayer::payCrownDebt(bool bByOrder)
{
	if (m_iCrownDebt <= 0)
	{
		return;
	}
	const int iDebt = m_iCrownDebt;
	if (getGold() < iDebt)
	{
		if (bByOrder)
		{
			sendMessage(getID(), gDLL->getText("TXT_KEY_MENFOLK_CROWN_NO_GOLD", iDebt - getGold(), m_iCrownDebtTurns), false);
		}
		return;
	}
	changeGold(-iDebt);
	// (as when paid at once: what was added for the delay brings nothing more)
	doREFReduction(iDebt * 100 / (100 + GC.getDefineINT("MENFOLK_CROWN_DEBT_INTEREST")));
	NBMOD_DecreaseMaxTaxRate();
	endCrownDebt();
	sendMessage(getID(), gDLL->getText(bByOrder ? "TXT_KEY_MENFOLK_CROWN_PAID" : "TXT_KEY_MENFOLK_CROWN_TAKEN", iDebt), true);
}

void CvPlayer::doCrownDebt()
{
	if (m_iCrownDebt <= 0)
	{
		return;
	}
	if (getParent() == NO_PLAYER || !GET_PLAYER(getParent()).isAlive() || GC.getEraInfo(getCurrentEra()).isRevolution())
	{
		m_iCrownDebt = 0; // nobody left to pay
		m_iCrownDebtTurns = 0;
		updateInterface(getID());
		return;
	}
	--m_iCrownDebtTurns;
	if (m_iCrownDebtTurns > 0)
	{
		if (m_iCrownDebtTurns == WARNING_TURNS)
		{
			sendMessage(getID(), gDLL->getText("TXT_KEY_MENFOLK_CROWN_WARNING", m_iCrownDebt, m_iCrownDebtTurns), false);
		}
		updateInterface(getID());
		return;
	}
	if (getGold() >= m_iCrownDebt)
	{
		payCrownDebt(false);
		return;
	}
	const int iDebt = m_iCrownDebt;
	const int iTaken = std::max(0, getGold());
	changeGold(-iTaken);
	const int iOldMaxTax = m_iMaxTaxRate;
	m_iMaxTaxRate = std::max(m_iMaxTaxRate, std::min(GC.getMAX_TAX_RATE(), m_iMaxTaxRate + GC.getDefineINT("MENFOLK_CROWN_DEBT_BROKEN_TAX")));
	GET_PLAYER(getParent()).AI_changeMemoryCount(getID(), MEMORY_REFUSED_TAX, 2); // (a refusal: 1)
	endCrownDebt();
	sendMessage(getID(), gDLL->getText("TXT_KEY_MENFOLK_CROWN_BROKEN", iDebt, iTaken, m_iMaxTaxRate - iOldMaxTax), false);
}
