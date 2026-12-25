#include "CvGameCoreDLL.h"
#include "CvSoldierPay.h"
#include "CvHeritage.h" // Menfolk
#include "CvUnitAI.h"
#include "CvCity.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <algorithm>

enum PayTypes
{
	PAY_FOOT,
	PAY_MOUNTED,
	PAY_ARTILLERY,
	PAY_ELITE,
	NUM_PAY_TYPES
};

struct SoldierClass
{
	const char* szUnitClass;
	PayTypes ePay;
};

// (looked up by name, not every class has to exist)
static const SoldierClass aSoldiers[] =
{
	{ "UNITCLASS_VETERAN", PAY_FOOT },
	{ "UNITCLASS_EUROPEAN_LINE_INFANTRY", PAY_FOOT },
	{ "UNITCLASS_ROYAL_LIGHT_INFANTRY", PAY_FOOT },
	{ "UNITCLASS_ROYAL_LINE_INFANTRY", PAY_FOOT },
	{ "UNITCLASS_RANGER", PAY_FOOT },
	{ "UNITCLASS_CONQUISTADOR", PAY_FOOT },
	{ "UNITCLASS_NATIVE_MERC", PAY_FOOT },
	{ "UNITCLASS_BUCCANNEER", PAY_FOOT },
	{ "UNITCLASS_VETERAN_DRAGOON", PAY_MOUNTED },
	{ "UNITCLASS_VETERAN_CAVALRY", PAY_MOUNTED },
	{ "UNITCLASS_ROYAL_DRAGOON", PAY_MOUNTED },
	{ "UNITCLASS_ROYAL_CAVALRY", PAY_MOUNTED },
	{ "UNITCLASS_MOUNTED_CONQUISTADOR", PAY_MOUNTED },
	{ "UNITCLASS_LIGHT_ARTILLERY", PAY_ARTILLERY },
	{ "UNITCLASS_HEAVY_ARTILLERY", PAY_ARTILLERY },
	{ "UNITCLASS_ROYAL_ARTILLERY", PAY_ARTILLERY },
	{ "UNITCLASS_MORTAR", PAY_ARTILLERY },
	{ "UNITCLASS_HESSIAN", PAY_ELITE },
	{ "UNITCLASS_CONTINENTAL_GUARD", PAY_ELITE },
};

static const int MAX_UNPAID_TURNS = 40; // (nobody writes up more than that)
static const int WARNING_TURNS = 3; // before they stop healing

int CvSoldierPay::getClassRate(UnitClassTypes eUnitClass)
{
	static std::vector<int> aiRates;
	if (aiRates.empty())
	{
		static const char* const aszDefines[NUM_PAY_TYPES] = { "MENFOLK_PAY_FOOT", "MENFOLK_PAY_MOUNTED", "MENFOLK_PAY_ARTILLERY", "MENFOLK_PAY_ELITE" };
		aiRates.resize(GC.getNumUnitClassInfos(), 0);
		for (int i = 0; i < static_cast<int>(sizeof(aSoldiers) / sizeof(aSoldiers[0])); ++i)
		{
			const int iClass = GC.getInfoTypeForString(aSoldiers[i].szUnitClass, true);
			if (iClass >= 0 && iClass < static_cast<int>(aiRates.size()))
			{
				aiRates[iClass] = std::max(0, GC.getDefineINT(aszDefines[aSoldiers[i].ePay]));
			}
		}
	}
	return eUnitClass >= 0 && eUnitClass < static_cast<int>(aiRates.size()) ? aiRates[eUnitClass] : 0;
}

int CvSoldierPay::getRate(const CvUnit& kUnit)
{
	const int iClassRate = getClassRate(kUnit.getUnitClassType());
	int iRate = iClassRate > 0 ? std::max(1, iClassRate - CvHeritage::getPayDiscount(kUnit)) : 0;
	if (iRate == 0)
	{
		// called up colonists
		if (!kUnit.isHuman() || kUnit.getDomainType() != DOMAIN_LAND || kUnit.getProfession() == NO_PROFESSION
			|| GC.getProfessionInfo(kUnit.getProfession()).getCombatChange() <= 0)
		{
			return 0;
		}
		iRate = std::max(0, GC.getDefineINT("MENFOLK_PAY_ARMED"));
	}
	const CvPlayer& kOwner = GET_PLAYER(kUnit.getOwnerINLINE());
	if (kOwner.isNative() || kOwner.isEurope() || GET_TEAM(kOwner.getTeam()).isBarbarian())
	{
		return 0;
	}
	static const int iTownGuard = GC.getInfoTypeForString("PROFESSION_TOWN_GUARD", true);
	static const int iScout = GC.getInfoTypeForString("PROFESSION_SCOUT", true);
	const ProfessionTypes eProfession = kUnit.getProfession();
	if (eProfession != NO_PROFESSION)
	{
		const CvProfessionInfo& kProfession = GC.getProfessionInfo(eProfession);
		if (kProfession.isCitizen() || kProfession.isUnarmed() || eProfession == iTownGuard || eProfession == iScout)
		{
			return 0;
		}
	}
	return kOwner.isHuman() ? iRate : (iRate * GC.getDefineINT("MENFOLK_PAY_AI_PERCENT") + 99) / 100;
}

bool CvSoldierPay::isRefusingToHeal(const CvUnit& kUnit)
{
	// (the AI would wait for ever for its soldiers to heal, it only gets the loss of strength)
	return kUnit.getUnpaidTurns() > 0 && kUnit.isHuman() && kUnit.getUnpaidTurns() >= GC.getDefineINT("MENFOLK_PAY_NO_HEAL_TURNS");
}

int CvSoldierPay::getStrengthModifier(const CvUnit& kUnit)
{
	if (kUnit.getUnpaidTurns() <= 0)
	{
		return 0;
	}
	const int iTurns = kUnit.getUnpaidTurns() - GC.getDefineINT("MENFOLK_PAY_WEAK_TURNS");
	return iTurns < 0 ? 0 : -std::min(40, 10 + 2 * iTurns);
}

// all who may be owed something: the units on the map and at sea, and those who work in the colonies
static void getPeople(const CvPlayer& kPlayer, std::vector<CvUnit*>& apUnits)
{
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		apUnits.push_back(pUnit);
	}
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			CvUnit* pUnit = pCity->getPopulationUnitByIndex(i);
			if (pUnit != NULL)
			{
				apUnits.push_back(pUnit);
			}
		}
	}
}

// the bill comes when enough gold is owed, and not sooner than after some turns of pay; then it stays until it is paid
static bool isBillDue(const std::vector<CvUnit*>& apUnits)
{
	int iOwed = 0;
	int iPerTurn = 0;
	bool bWaiting = false;
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		iOwed += apUnits[i]->getBackPay();
		iPerTurn += CvSoldierPay::getRate(*apUnits[i]);
		bWaiting = bWaiting || apUnits[i]->getUnpaidTurns() > 0;
	}
	return iOwed > 0 && iOwed >= GC.getDefineINT("MENFOLK_PAY_BILL_GOLD") && (bWaiting || iOwed >= iPerTurn * GC.getDefineINT("MENFOLK_PAY_BILL_TURNS"));
}

static bool isWaitingLonger(const CvUnit* pFirst, const CvUnit* pSecond)
{
	return pFirst->getUnpaidTurns() > pSecond->getUnpaidTurns();
}

int CvSoldierPay::pay(PlayerTypes ePlayer, int iBudget)
{
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	std::vector<CvUnit*> apUnits;
	getPeople(kPlayer, apUnits);
	std::stable_sort(apUnits.begin(), apUnits.end(), isWaitingLonger);

	int iPaid = 0;
	int iGold = 0;
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		if (kUnit.getBackPay() > 0 && iGold + kUnit.getBackPay() <= iBudget)
		{
			iGold += kUnit.getBackPay();
			kUnit.setBackPay(0, 0);
			++iPaid;
		}
	}
	if (iGold > 0)
	{
		kPlayer.changeGold(-iGold);
	}
	return iPaid;
}

void CvSoldierPay::payByOrder(PlayerTypes ePlayer)
{
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	const int iGoldBefore = kPlayer.getGold();
	if (getInfo(ePlayer, INFO_OWED) <= 0)
	{
		return;
	}
	const int iPaid = pay(ePlayer, iGoldBefore);
	const int iOwed = getInfo(ePlayer, INFO_OWED);
	CvWString szBuffer;
	if (iPaid == 0)
	{
		szBuffer = gDLL->getText("TXT_KEY_MENFOLK_PAY_NO_GOLD");
	}
	else if (iOwed > 0)
	{
		szBuffer = gDLL->getText("TXT_KEY_MENFOLK_PAY_PARTLY", iPaid, iGoldBefore - kPlayer.getGold(), iOwed);
	}
	else
	{
		szBuffer = gDLL->getText("TXT_KEY_MENFOLK_PAY_DONE", iPaid, iGoldBefore - kPlayer.getGold());
	}
	gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_MINOR_EVENT);
	if (ePlayer == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(GameData_DIRTY_BIT, true);
		gDLL->getInterfaceIFace()->setDirty(InfoPane_DIRTY_BIT, true);
		gDLL->getInterfaceIFace()->setDirty(SelectionButtons_DIRTY_BIT, true);
	}
}

int CvSoldierPay::getInfo(PlayerTypes ePlayer, int iInfo)
{
	switch (iInfo)
	{
	case INFO_NO_HEAL_TURNS: return GC.getDefineINT("MENFOLK_PAY_NO_HEAL_TURNS");
	case INFO_WEAK_TURNS: return GC.getDefineINT("MENFOLK_PAY_WEAK_TURNS");
	}

	std::vector<CvUnit*> apUnits;
	getPeople(GET_PLAYER(ePlayer), apUnits);
	if (iInfo == INFO_BILL)
	{
		if (!isBillDue(apUnits))
		{
			return 0;
		}
		iInfo = INFO_OWED;
	}
	int iValue = 0;
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		const CvUnit& kUnit = *apUnits[i];
		switch (iInfo)
		{
		case INFO_OWED: iValue += kUnit.getBackPay(); break;
		case INFO_PER_TURN: iValue += getRate(kUnit); break;
		case INFO_SOLDIERS: iValue += getRate(kUnit) > 0 ? 1 : 0; break;
		case INFO_LONGEST_WAIT: iValue = std::max(iValue, kUnit.getUnpaidTurns()); break;
		}
	}
	return iValue;
}

void CvSoldierPay::doTurn(PlayerTypes ePlayer)
{
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	if (kPlayer.isNative() || kPlayer.isEurope() || GET_TEAM(kPlayer.getTeam()).isBarbarian())
	{
		return;
	}

	bool bLonger = false;
	int iLongest = 0;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		const int iRate = getRate(*pUnit);
		if (iRate <= 0 || pUnit->getUnpaidTurns() >= MAX_UNPAID_TURNS)
		{
			continue;
		}
		pUnit->setBackPay(pUnit->getBackPay() + iRate, pUnit->getUnpaidTurns());
	}

	// the turns without pay only count while the bill is there
	std::vector<CvUnit*> apUnits;
	getPeople(kPlayer, apUnits);
	const bool bDue = isBillDue(apUnits);
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		if (!bDue)
		{
			if (kUnit.getUnpaidTurns() > 0)
			{
				kUnit.setBackPay(kUnit.getBackPay(), 0);
			}
		}
		else if (getRate(kUnit) > 0 && kUnit.getBackPay() > 0 && kUnit.getUnpaidTurns() < MAX_UNPAID_TURNS)
		{
			kUnit.setBackPay(kUnit.getBackPay(), kUnit.getUnpaidTurns() + 1);
			if (kUnit.getUnpaidTurns() > iLongest)
			{
				iLongest = kUnit.getUnpaidTurns();
				bLonger = true;
			}
		}
	}
	if (ePlayer == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(GameData_DIRTY_BIT, true);
	}
	if (!bLonger)
	{
		return;
	}

	if (!kPlayer.isHuman())
	{
		// it pays every few turns and keeps half of its gold for other things, unless the soldiers have waited too long
		const int iNoHeal = GC.getDefineINT("MENFOLK_PAY_NO_HEAL_TURNS");
		if (iLongest >= iNoHeal / 2)
		{
			pay(ePlayer, iLongest >= iNoHeal ? kPlayer.getGold() : kPlayer.getGold() / 2);
		}
		return;
	}

	// (only for those who have waited longest: one set of messages between two payments)
	const char* szKey = NULL;
	if (iLongest == GC.getDefineINT("MENFOLK_PAY_WEAK_TURNS"))
	{
		szKey = "TXT_KEY_MENFOLK_PAY_WEAK";
	}
	else if (iLongest == GC.getDefineINT("MENFOLK_PAY_NO_HEAL_TURNS"))
	{
		szKey = "TXT_KEY_MENFOLK_PAY_NO_HEAL";
	}
	else if (iLongest == GC.getDefineINT("MENFOLK_PAY_NO_HEAL_TURNS") - WARNING_TURNS)
	{
		szKey = "TXT_KEY_MENFOLK_PAY_WARNING";
	}
	if (szKey != NULL)
	{
		gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), gDLL->getText(szKey, getInfo(ePlayer, INFO_OWED), WARNING_TURNS), NULL, MESSAGE_TYPE_MAJOR_EVENT);
	}
}

void CvSoldierPay::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const int iRate = getRate(kUnit);
	if (kUnit.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer() || (iRate == 0 && kUnit.getBackPay() == 0))
	{
		return;
	}
	szBuffer.append(NEWLINE);
	if (kUnit.getBackPay() > 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PAY_UNIT_OWED", iRate, kUnit.getBackPay()));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PAY_UNIT", iRate));
	}
	if (isRefusingToHeal(kUnit))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PAY_UNIT_NO_HEAL"));
	}
}
