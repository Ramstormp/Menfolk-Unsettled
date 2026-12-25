#include "CvGameCoreDLL.h"
#include "CvOutpost.h"
#include "CvContentLimit.h"
#include "CvPlayerAI.h"
#include "CvGameAI.h"
#include "CvTeamAI.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	int getCartSize()
	{
		return std::max(1, GC.getDefineINT("MENFOLK_OUTPOST_CART"));
	}

	int getMaxStock()
	{
		return std::max(getCartSize(), GC.getDefineINT("MENFOLK_OUTPOST_STOCK"));
	}
}

bool CvOutpost::isOutpost(ImprovementTypes eImprovement)
{
	static const ImprovementTypes eOutpost = static_cast<ImprovementTypes>(GC.getInfoTypeForString("IMPROVEMENT_OUTPOST"));
	return eImprovement != NO_IMPROVEMENT && eImprovement == eOutpost;
}

bool CvOutpost::canBuild(const CvPlot& kPlot, BuildTypes eBuild, PlayerTypes ePlayer)
{
	if (eBuild == NO_BUILD || !isOutpost(static_cast<ImprovementTypes>(GC.getBuildInfo(eBuild).getImprovement())))
	{
		return true;
	}
	return GET_PLAYER(ePlayer).isHuman() && !kPlot.isWater() && !kPlot.isPeak() && kPlot.getPlayerCityRadiusCount(ePlayer) == 0 && getYield(kPlot) != NO_YIELD;
}

// The good the resource gives most of. Food only if there is nothing else.
YieldTypes CvOutpost::getYield(const CvPlot& kPlot)
{
	const BonusTypes eBonus = kPlot.getBonusType();
	if (eBonus == NO_BONUS)
	{
		return NO_YIELD;
	}
	const CvBonusInfo& kBonus = GC.getBonusInfo(eBonus);
	YieldTypes eBest = NO_YIELD;
	int iBest = 0;
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		if (!GC.getYieldInfo(eYield).isCargo() || kBonus.getYieldChange(eYield) <= 0 || kPlot.calculateNatureYield(eYield, NO_TEAM) <= 0)
		{
			continue;
		}
		const int iValue = kBonus.getYieldChange(eYield) * (eYield == YIELD_FOOD ? 1 : 100);
		if (iValue > iBest)
		{
			iBest = iValue;
			eBest = eYield;
		}
	}
	return eBest;
}

// What the land gives by itself and a little more, but without the farms, mines or roads of a colony. Experts gather more, as everywhere.
int CvOutpost::getRate(const CvPlot& kPlot, YieldTypes eYield, const CvUnit* pColonist)
{
	int iRate = kPlot.calculateNatureYield(eYield, NO_TEAM) + GC.getDefineINT("MENFOLK_OUTPOST_EXTRA");
	if (pColonist != NULL)
	{
		const CvUnitInfo& kUnit = pColonist->getUnitInfo();
		iRate = (iRate + kUnit.getYieldChange(eYield)) * std::max(0, 100 + kUnit.getYieldModifier(eYield)) / 100;
	}
	return std::max(1, iRate);
}

// Somebody who stays: a colonist who is asleep, fortified or on watch, not one who only passes by or builds something.
CvUnit* CvOutpost::getColonist(const CvPlot& kPlot)
{
	CvUnit* pBest = NULL;
	int iBest = 0;
	const YieldTypes eYield = getYield(kPlot);
	for (int i = 0; i < kPlot.getNumUnits(); ++i)
	{
		CvUnit* const pUnit = kPlot.getUnitByIndex(i);
		if (pUnit == NULL || eYield == NO_YIELD || pUnit->isCargo() || pUnit->isGoods() || pUnit->isDead() || pUnit->isNative()
			|| pUnit->getDomainType() != DOMAIN_LAND || pUnit->getProfession() == NO_PROFESSION || pUnit->getUnitInfo().isAnimal() || pUnit->getGroup() == NULL)
		{
			continue;
		}
		// passing foreigners do not take over an outpost in peace
		const PlayerTypes eOwner = kPlot.getOwnerINLINE();
		const PlayerTypes eUnitOwner = pUnit->getOwnerINLINE();
		if (GC.getGameINLINE().isBarbarianPlayer(eUnitOwner)
			|| (eOwner != NO_PLAYER && eOwner != eUnitOwner && !GET_TEAM(GET_PLAYER(eUnitOwner).getTeam()).isAtWar(GET_PLAYER(eOwner).getTeam())))
		{
			continue;
		}
		const ActivityTypes eActivity = pUnit->getGroup()->getActivityType();
		if (eActivity == ACTIVITY_MISSION || (eActivity == ACTIVITY_AWAKE && pUnit->getFortifyTurns() == 0))
		{
			continue;
		}
		const int iRate = getRate(kPlot, eYield, pUnit);
		if (iRate > iBest)
		{
			iBest = iRate;
			pBest = pUnit;
		}
	}
	return pBest;
}

void CvOutpost::doPlotTurn(CvPlot& kPlot)
{
	if (!isOutpost(kPlot.getImprovementType()) || kPlot.isBeingWorked())
	{
		return;
	}
	const CvUnit* const pColonist = getColonist(kPlot);
	const YieldTypes eYield = getYield(kPlot);
	if (pColonist == NULL || eYield == NO_YIELD)
	{
		return;
	}

	// Who lives there holds the land
	const PlayerTypes ePlayer = pColonist->getOwnerINLINE();
	const int iCulture = GC.getDefineINT("FREE_CITY_CULTURE");
	if (kPlot.getCulture(ePlayer) < iCulture)
	{
		kPlot.setCulture(ePlayer, iCulture, false);
	}
	if (kPlot.getOwnerINLINE() != ePlayer)
	{
		kPlot.setOwner(ePlayer, true);
	}

	kPlot.setOutpostStock(std::min(getMaxStock(), kPlot.getOutpostStock() + getRate(kPlot, eYield, pColonist)));

	if (kPlot.getOutpostStock() >= getCartSize() && !isCartWaiting(kPlot, ePlayer) && GET_PLAYER(ePlayer).AI_getPlotDanger(&kPlot, 2, false) == 0)
	{
		sendCart(kPlot, eYield, ePlayer);
	}
}

bool CvOutpost::isCart(const CvUnit& kUnit)
{
	return kUnit.getUnitClassType() == UNITCLASS_OUTPOST_CART;
}

bool CvOutpost::isCartWaiting(const CvPlot& kPlot, PlayerTypes ePlayer)
{
	for (int i = 0; i < kPlot.getNumUnits(); ++i)
	{
		const CvUnit* const pUnit = kPlot.getUnitByIndex(i);
		if (pUnit != NULL && pUnit->getOwnerINLINE() == ePlayer && isCart(*pUnit))
		{
			return true;
		}
	}
	return false;
}

void CvOutpost::sendCart(CvPlot& kPlot, YieldTypes eYield, PlayerTypes ePlayer)
{
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	const CvCivilizationInfo& kCiv = GC.getCivilizationInfo(kPlayer.getCivilizationType());
	const UnitTypes eCart = static_cast<UnitTypes>(kCiv.getCivilizationUnits(UNITCLASS_OUTPOST_CART));
	const UnitTypes eGoods = static_cast<UnitTypes>(kCiv.getCivilizationUnits(static_cast<UnitClassTypes>(GC.getYieldInfo(eYield).getUnitClass())));
	if (eCart == NO_UNIT || eGoods == NO_UNIT)
	{
		return;
	}
	const int iAmount = std::min(kPlot.getOutpostStock(), getCartSize());
	CvUnit* const pCart = kPlayer.initUnit(eCart, NO_PROFESSION, kPlot.getX_INLINE(), kPlot.getY_INLINE());
	if (pCart == NULL)
	{
		return;
	}
	CvUnit* const pGoods = kPlayer.initUnit(eGoods, static_cast<ProfessionTypes>(GC.getUnitInfo(eGoods).getDefaultProfession()), kPlot.getX_INLINE(), kPlot.getY_INLINE(),
		NO_UNITAI, NO_DIRECTION, iAmount);
	if (pGoods == NULL)
	{
		pCart->kill(false);
		return;
	}
	pGoods->setTransportUnit(pCart);
	kPlot.setOutpostStock(kPlot.getOutpostStock() - iAmount);
	OOS_LOG("CvOutpost::sendCart", iAmount);

	CvSelectionGroup* const pGroup = pCart->getGroup();
	const CvCity* pBestCity = NULL;
	int iBestTurns = MAX_INT;
	int iLoop;
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		int iTurns = 0;
		if (pCity->getArea() == kPlot.getArea() && pGroup->generatePath(&kPlot, pCity->plot(), MOVE_NO_ENEMY_TERRITORY, false, &iTurns) && iTurns < iBestTurns)
		{
			iBestTurns = iTurns;
			pBestCity = pCity;
		}
	}
	if (pBestCity != NULL)
	{
		pGroup->pushMission(MISSION_MOVE_TO, pBestCity->getX_INLINE(), pBestCity->getY_INLINE(), MOVE_NO_ENEMY_TERRITORY, false, false);
	}
	else
	{
		gDLL->UI().addPlayerMessage(ePlayer, false, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_NO_WAY", iAmount, GC.getYieldInfo(eYield).getChar()),
			kPlot.coord(), "AS2D_POSITIVE_DINK", MESSAGE_TYPE_MINOR_EVENT, pCart->getButton(), COLOR_WHITE, true, true);
	}
}

bool CvOutpost::doCartTurn(CvUnit& kUnit)
{
	if (!isCart(kUnit) || !kUnit.isOnMap())
	{
		return false;
	}
	const CvPlot* const pPlot = kUnit.plot();
	const CvCity* const pCity = pPlot != NULL ? pPlot->getPlotCity() : NULL;
	if (pCity == NULL || pCity->getOwnerINLINE() != kUnit.getOwnerINLINE())
	{
		return false;
	}

	if (kUnit.hasCargo())
	{
		int iAmount = 0;
		YieldTypes eYield = NO_YIELD;
		for (int i = 0; i < pPlot->getNumUnits(); ++i)
		{
			const CvUnit* const pGoods = pPlot->getUnitByIndex(i);
			if (pGoods != NULL && pGoods->getTransportUnit() == &kUnit && pGoods->isGoods())
			{
				eYield = pGoods->getYield();
				iAmount += pGoods->getYieldStored();
			}
		}
		kUnit.unloadAll();
		if (kUnit.hasCargo())
		{
			return false;
		}
		if (eYield != NO_YIELD && iAmount > 0)
		{
			gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(),
				gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_ARRIVED", iAmount, GC.getYieldInfo(eYield).getChar(), pCity->getNameKey()),
				pCity->coord(), NULL, MESSAGE_TYPE_MINOR_EVENT, kUnit.getButton(), COLOR_WHITE, true, true);
		}
	}
	kUnit.kill(true);
	return true;
}

int CvOutpost::getLoot(const CvPlot& kPlot)
{
	const YieldTypes eYield = getYield(kPlot);
	if (!isOutpost(kPlot.getImprovementType()) || eYield == NO_YIELD)
	{
		return 0;
	}
	return kPlot.getOutpostStock() * std::max(1, GC.getYieldInfo(eYield).getNativeSellPrice()) / 2;
}

void CvOutpost::appendPlotHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot)
{
	const TeamTypes eTeam = GC.getGameINLINE().getActiveTeam();
	const YieldTypes eYield = getYield(kPlot);
	if (!isOutpost(kPlot.getImprovementType()) || eYield == NO_YIELD || eTeam == NO_TEAM || !kPlot.isVisible(eTeam, false))
	{
		return;
	}
	if (kPlot.getTeam() != NO_TEAM && kPlot.getTeam() != eTeam)
	{
		return;
	}
	const int cYield = GC.getYieldInfo(eYield).getChar();
	const CvUnit* const pColonist = getColonist(kPlot);
	szBuffer.append(NEWLINE);
	if (kPlot.isBeingWorked())
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_IN_TOWN"));
	}
	else if (pColonist == NULL)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_EMPTY", getRate(kPlot, eYield, NULL), cYield));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_RATE", getRate(kPlot, eYield, pColonist), cYield));
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_STOCK", kPlot.getOutpostStock(), getCartSize(), cYield));
	if (kPlot.getOutpostStock() >= getCartSize())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_HELD"));
	}
}

void CvOutpost::appendBuildHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot, ImprovementTypes eImprovement, PlayerTypes ePlayer)
{
	const YieldTypes eYield = getYield(kPlot);
	if (isOutpost(eImprovement) && eYield != NO_YIELD)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_OUTPOST_BUILD", getRate(kPlot, eYield, NULL), GC.getYieldInfo(eYield).getChar(), getCartSize()));
	}
}
