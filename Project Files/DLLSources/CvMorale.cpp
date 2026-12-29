#include "CvGameCoreDLL.h"
#include "CvMorale.h"
#include "CvHeritage.h"
#include "CvSoldierPay.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvTactics.h"
#include "CvInfos.h"
#include <set>

typedef std::pair<int, int> IDInfoKey; // owner, unit

static int getDefine(const char* szName)
{
	return GC.getDefineINT(szName);
}

static bool isKin(const CvUnit& kUnit, const CvUnit& kOther)
{
	return kUnit.getHeritage() >= 0 && kUnit.getHeritage() < CvHeritage::NUM_HERITAGES && kUnit.getHeritage() == kOther.getHeritage();
}

// the other soldiers of its nation on the plot
static void getComrades(const CvUnit& kUnit, std::vector<CvUnit*>& apComrades)
{
	const CvPlot* pPlot = kUnit.plot();
	if (pPlot == NULL)
	{
		return;
	}
	CLLNode<IDInfo>* pNode = pPlot->headUnitNode();
	while (pNode != NULL)
	{
		CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = pPlot->nextUnitNode(pNode);
		if (pLoopUnit != NULL && pLoopUnit != &kUnit && pLoopUnit->getOwnerINLINE() == kUnit.getOwnerINLINE() && !pLoopUnit->isDead() && CvMorale::hasMorale(*pLoopUnit))
		{
			apComrades.push_back(pLoopUnit);
		}
	}
}

bool CvMorale::isActive()
{
	static const bool bActive = getDefine("MENFOLK_MORALE") != 0;
	return bActive;
}

bool CvMorale::hasMorale(const CvUnit& kUnit)
{
	return isActive() && kUnit.getDomainType() == DOMAIN_LAND && !kUnit.getUnitInfo().isAnimal() && kUnit.canFight() && !kUnit.isUnarmed();
}

CvMorale::StateTypes CvMorale::getState(const CvUnit& kUnit)
{
	const int iMorale = kUnit.getMorale();
	return iMorale < 20 ? STATE_BROKEN : iMorale < 35 ? STATE_WAVERING : iMorale < 50 ? STATE_SHAKEN : iMorale < 85 ? STATE_STEADY : STATE_BOLD;
}

bool CvMorale::isBroken(const CvUnit& kUnit)
{
	return hasMorale(kUnit) && getState(kUnit) == STATE_BROKEN;
}

CvWString CvMorale::getStateName(StateTypes eState)
{
	static const char* const aszKeys[] = { "BROKEN", "WAVERING", "SHAKEN", "STEADY", "BOLD" };
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_MORALE_%s", aszKeys[eState]).c_str());
}

int CvMorale::getStrengthModifier(const CvUnit& kUnit)
{
	if (!hasMorale(kUnit))
	{
		return 0;
	}
	static const int iStep = getDefine("MENFOLK_MORALE_STRENGTH");
	return (getState(kUnit) - STATE_STEADY) * iStep;
}

void CvMorale::change(CvUnit& kUnit, int iChange)
{
	kUnit.setMorale(range(kUnit.getMorale() + iChange, 0, 100));
}

void CvMorale::encourage(CvUnit& kUnit, int iMorale, int iMost)
{
	if (hasMorale(kUnit) && kUnit.getMorale() < iMost)
	{
		change(kUnit, std::min(iMorale, iMost - kUnit.getMorale()));
	}
}

int CvMorale::getRest(const CvUnit& kUnit)
{
	int iRest = START_MORALE;
	iRest += kUnit.getLevel() >= 4 ? 10 : 0;
	iRest += kUnit.getCourage() == COURAGE_BRAVE ? 10 : kUnit.getCourage() == COURAGE_TIMID ? -10 : 0;
	iRest += kUnit.plot()->isCity(true) ? 5 : 0;
	iRest += kUnit.isNative() && CvTactics::isCover(kUnit.plot()) ? 10 : 0;
	iRest -= CvSoldierPay::getStrengthModifier(kUnit) < 0 ? 20 : 0;
	iRest -= kUnit.currHitPoints() * 2 < kUnit.maxHitPoints() ? 15 : 0;

	bool bKin = false;
	bool bLeader = kUnit.getLeaderUnitType() != NO_UNIT;
	std::vector<CvUnit*> apComrades;
	getComrades(kUnit, apComrades);
	for (uint i = 0; i < apComrades.size(); ++i)
	{
		bKin = bKin || isKin(kUnit, *apComrades[i]);
		bLeader = bLeader || apComrades[i]->getLeaderUnitType() != NO_UNIT;
	}
	return iRest + (bKin ? 10 : 0) + (bLeader ? 10 : 0);
}

void CvMorale::doTurn(CvUnit& kUnit)
{
	if (!hasMorale(kUnit) || !kUnit.isOnMap())
	{
		return;
	}
	if (kUnit.getCourage() == COURAGE_UNKNOWN)
	{
		const int iPercent = getDefine("MENFOLK_MORALE_COURAGE_PERCENT");
		const int iRand = GC.getGameINLINE().getSorenRandNum(100, "Menfolk courage");
		kUnit.setCourage(iRand < iPercent ? COURAGE_BRAVE : iRand < 2 * iPercent ? COURAGE_TIMID : COURAGE_ORDINARY);
	}
	const int iRest = getRest(kUnit);
	if (iRest == kUnit.getMorale() || (iRest > kUnit.getMorale() && kUnit.isMadeAttack()))
	{
		return;
	}
	int iStep = getDefine("MENFOLK_MORALE_TURN");
	if (iRest < kUnit.getMorale() || kUnit.hasMarchedOrFought())
	{
		iStep /= 2; // (neither high spirits nor fear are gone at once)
	}
	change(kUnit, range(iRest - kUnit.getMorale(), -iStep, iStep));
}

void CvMorale::afterCombat(CvUnit& kUnit, const CvUnit& kEnemy, const Ordeal& kOrdeal)
{
	if (!hasMorale(kUnit))
	{
		return;
	}
	std::vector<CvUnit*> apComrades;
	getComrades(kUnit, apComrades);

	if (kUnit.isDead())
	{
		CvUnit* pMourner = NULL;
		for (uint i = 0; i < apComrades.size(); ++i)
		{
			const bool bKin = isKin(kUnit, *apComrades[i]);
			const StateTypes eBefore = getState(*apComrades[i]);
			change(*apComrades[i], -getDefine(bKin ? "MENFOLK_MORALE_KIN_FALLEN" : "MENFOLK_MORALE_FALLEN"));
			if (bKin && getState(*apComrades[i]) < eBefore && (pMourner == NULL || apComrades[i]->getMorale() < pMourner->getMorale()))
			{
				pMourner = apComrades[i];
			}
		}
		if (pMourner != NULL && kUnit.isHuman())
		{
			const CvPlot* pPlot = kUnit.plot();
			const CvWString szBuffer = gDLL->getText("TXT_KEY_MENFOLK_MORALE_KIN_FELL", CvHeritage::getName(kUnit.getHeritage()).GetCString(), kUnit.getNameOrProfessionKey(),
				pMourner->getNameOrProfessionKey(), getStateName(getState(*pMourner)).GetCString());
			gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_INFO, pMourner->getButton(), COLOR_WHITE, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
		}
		return;
	}

	bool bBrave = false;
	for (uint i = 0; i < apComrades.size(); ++i)
	{
		bBrave = bBrave || apComrades[i]->getCourage() == COURAGE_BRAVE;
	}
	int iFear = kOrdeal.iLoss * getDefine("MENFOLK_MORALE_LOSS") / 100;
	iFear += kOrdeal.bShelled ? getDefine("MENFOLK_MORALE_SHELLED") * (kUnit.isNative() ? 2 : 1) : 0;
	iFear += kOrdeal.bFlanked ? getDefine("MENFOLK_MORALE_FLANKED") : 0;
	iFear += kOrdeal.bOutmaneuvered ? getDefine("MENFOLK_MORALE_OUTMANEUVERED") : 0;
	int iPercent = 100 + (kOrdeal.bCrowded ? 50 : 0) - (kOrdeal.bHelped ? 20 : 0) - (kOrdeal.bSheltered ? 25 : 0) - (bBrave ? 15 : 0);
	iPercent = iPercent * (kUnit.getCourage() == COURAGE_BRAVE ? 65 : kUnit.getCourage() == COURAGE_TIMID ? 140 : 100) / 100;
	change(kUnit, -iFear * iPercent / 100);

	if (kOrdeal.bWon)
	{
		const int iVictory = getDefine("MENFOLK_MORALE_VICTORY");
		change(kUnit, iVictory);
		for (uint i = 0; i < apComrades.size(); ++i)
		{
			change(*apComrades[i], iVictory / (isKin(kUnit, *apComrades[i]) ? 2 : 4));
		}
	}
}

int CvMorale::getDamagePercent(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	static const int iPercent = range(getDefine("MENFOLK_SOLDIER_DAMAGE_PERCENT"), 1, 100);
	return hasMorale(kAttacker) && hasMorale(kDefender) ? iPercent : 100;
}

static std::set<IDInfoKey> aFrightened; // this turn, by the player whose units have their turn now

void CvMorale::startTurn()
{
	aFrightened.clear();
}

void CvMorale::frighten(const CvUnit& kCrier, int iFear)
{
	const CvPlot* pPlot = kCrier.plot();
	if (!isActive() || pPlot == NULL || kCrier.isCargo())
	{
		return;
	}
	for (DirectionTypes eDirection = FIRST_DIRECTION; eDirection < NUM_DIRECTION_TYPES; ++eDirection)
	{
		const CvPlot* pLoopPlot = plotDirection(pPlot->getX_INLINE(), pPlot->getY_INLINE(), eDirection);
		if (pLoopPlot == NULL || pLoopPlot->getNumUnits() == 0)
		{
			continue;
		}
		const CvUnit* pWorst = NULL; // whom we tell the player about
		CLLNode<IDInfo>* pNode = pLoopPlot->headUnitNode();
		while (pNode != NULL)
		{
			CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pLoopPlot->nextUnitNode(pNode);
			if (pLoopUnit == NULL || !hasMorale(*pLoopUnit) || !kCrier.isEnemy(pLoopUnit->getTeam()) || pLoopUnit->isCargo()
				|| !aFrightened.insert(IDInfoKey(pLoopUnit->getOwnerINLINE(), pLoopUnit->getID())).second)
			{
				continue;
			}
			int iPercent = pLoopUnit->getCourage() == COURAGE_BRAVE ? 65 : pLoopUnit->getCourage() == COURAGE_TIMID ? 140 : 100;
			iPercent /= pLoopPlot->isCity(true) || pLoopUnit->isNative() ? 2 : 1; // (behind walls, and for those who know it)
			const StateTypes eBefore = getState(*pLoopUnit);
			change(*pLoopUnit, -iFear * iPercent / 100);
			if (pLoopUnit->isHuman() && getState(*pLoopUnit) < eBefore && (pWorst == NULL || pLoopUnit->getMorale() < pWorst->getMorale()))
			{
				pWorst = pLoopUnit;
			}
		}
		if (pWorst != NULL)
		{
			const CvWString szBuffer = gDLL->getText("TXT_KEY_MENFOLK_MORALE_WAR_CRY", GET_PLAYER(kCrier.getOwnerINLINE()).getCivilizationAdjectiveKey(), pWorst->getNameOrProfessionKey(), getStateName(getState(*pWorst)).GetCString());
			gDLL->UI().addPlayerMessage(pWorst->getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_INFO, kCrier.getButton(), COLOR_RED, pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE(), true, true);
		}
	}
}

bool CvMorale::fallBack(CvUnit& kUnit, const CvUnit& kEnemy)
{
	const CvPlot* pPlot = kUnit.plot();
	if (!isBroken(kUnit) || kUnit.isDead() || kUnit.isCargo() || pPlot == NULL || pPlot->isWater() || pPlot->isCity(true))
	{
		return false; // (nobody runs out of the walls)
	}
	if (kUnit.getPostCombatPlot() != pPlot)
	{
		return false; // (he is on his way to a town already)
	}

	CvPlot* pBestPlot = NULL;
	int iBestValue = MIN_INT;
	for (DirectionTypes eDirection = FIRST_DIRECTION; eDirection < NUM_DIRECTION_TYPES; ++eDirection)
	{
		CvPlot* pLoopPlot = plotDirection(pPlot->getX_INLINE(), pPlot->getY_INLINE(), eDirection);
		if (pLoopPlot == NULL || pLoopPlot->isWater() || pLoopPlot->getNumVisibleEnemyDefenders(&kUnit) > 0 || (pLoopPlot->isCity() && pLoopPlot->getTeam() != kUnit.getTeam())
			|| ::plotDistance(pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE(), kEnemy.getX_INLINE(), kEnemy.getY_INLINE()) < 2 || !kUnit.canMoveInto(*pLoopPlot))
		{
			continue;
		}
		int iValue = pLoopPlot->defenseModifier(kUnit.getTeam(), false) + (pLoopPlot->isCity(true) ? 100 : 0) + (pLoopPlot->getTeam() == kUnit.getTeam() ? 20 : 0);
		for (DirectionTypes eBeside = FIRST_DIRECTION; eBeside < NUM_DIRECTION_TYPES; ++eBeside)
		{
			const CvPlot* pBeside = plotDirection(pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE(), eBeside);
			iValue -= pBeside != NULL && pBeside->getNumVisibleEnemyDefenders(&kUnit) > 0 ? 30 : 0;
		}
		if (iValue > iBestValue)
		{
			iBestValue = iValue;
			pBestPlot = pLoopPlot;
		}
	}
	if (pBestPlot == NULL)
	{
		return false; // (surrounded: he fights on)
	}
	kUnit.setFallenBack(true);
	kUnit.setPostCombatPlot(pBestPlot->coord()); // (he goes there when the battle is over, see CvUnit::setCombatUnit)

	std::vector<CvUnit*> apComrades;
	getComrades(kUnit, apComrades);
	for (uint i = 0; i < apComrades.size(); ++i)
	{
		change(*apComrades[i], -getDefine("MENFOLK_MORALE_FLIGHT") * (kUnit.getCourage() == COURAGE_TIMID ? 2 : 1)); // (panic is catching)
	}
	return true;
}

void CvMorale::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, bool bBrief)
{
	if (!hasMorale(kUnit))
	{
		return;
	}
	const bool bOurs = kUnit.getTeam() == GC.getGameINLINE().getActiveTeam();
	const StateTypes eState = getState(kUnit);
	if (eState != STATE_STEADY || (bOurs && !bBrief && GET_TEAM(kUnit.getTeam()).getAtWarCount() > 0))
	{
		szBuffer.append(NEWLINE);
		const int iModifier = getStrengthModifier(kUnit);
		szBuffer.append(iModifier == 0 ? gDLL->getText("TXT_KEY_MENFOLK_MORALE", getStateName(eState).GetCString())
			: gDLL->getText(iModifier > 0 ? "TXT_KEY_MENFOLK_MORALE_HIGH" : "TXT_KEY_MENFOLK_MORALE_LOW", getStateName(eState).GetCString(), iModifier));
	}
	if (bOurs && !bBrief && (kUnit.getCourage() == COURAGE_BRAVE || kUnit.getCourage() == COURAGE_TIMID))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText(kUnit.getCourage() == COURAGE_BRAVE ? "TXT_KEY_MENFOLK_COURAGE_BRAVE" : "TXT_KEY_MENFOLK_COURAGE_TIMID"));
	}
}
