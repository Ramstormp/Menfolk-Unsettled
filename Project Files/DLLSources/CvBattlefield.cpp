#include "CvGameCoreDLL.h"
#include "CvBattlefield.h"
#include "CvTactics.h"
#include "CvMorale.h"
#include "CvFieldMap.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvInfos.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <algorithm>

CvBattlefield::Rules& CvBattlefield::getRules()
{
	static Rules kRules;
	return kRules;
}

static bool isScout(const CvUnit& kUnit)
{
	return kUnit.getProfession() != NO_PROFESSION && GC.getProfessionInfo(kUnit.getProfession()).isScout();
}

static bool isOnField(const CvUnit& kUnit)
{
	return kUnit.getDomainType() == DOMAIN_LAND && !kUnit.isCargo() && !kUnit.getUnitInfo().isAnimal() && kUnit.isOnMap();
}

// ---- overview ----

bool CvBattlefield::hasOverview(const CvUnit& kUnit)
{
	const CvPlot* const pPlot = kUnit.plot();
	if (pPlot == NULL)
	{
		return false;
	}
	const Rules& kRules = getRules();
	const TeamTypes eTeam = kUnit.getTeam();

	// where the enemy is, as far as we can see
	std::vector<const CvPlot*> apEnemies;
	const int iRange = kRules.iOverviewNear + std::max(kRules.iOverviewSight, kRules.iOverviewHill);
	for (int iDY = -iRange; iDY <= iRange; ++iDY)
	{
		for (int iDX = -iRange; iDX <= iRange; ++iDX)
		{
			const CvPlot* const pLoopPlot = plotXY(pPlot->getX_INLINE(), pPlot->getY_INLINE(), iDX, iDY);
			if (pLoopPlot == NULL || pLoopPlot->getNumUnits() == 0 || pLoopPlot->isWater() || !pLoopPlot->isVisible(eTeam, false))
			{
				continue;
			}
			for (int i = 0; i < pLoopPlot->getNumUnits(); ++i)
			{
				const CvUnit* const pLoopUnit = pLoopPlot->getUnitByIndex(i);
				if (pLoopUnit != NULL && isOnField(*pLoopUnit) && pLoopUnit->canFight() && !pLoopUnit->isUnarmed() && kUnit.isEnemy(pLoopUnit->getTeam()) && !pLoopUnit->isInvisible(eTeam, false))
				{
					apEnemies.push_back(pLoopPlot);
					break;
				}
			}
		}
	}
	if (apEnemies.empty())
	{
		return false;
	}

	for (int iDY = -kRules.iOverviewNear; iDY <= kRules.iOverviewNear; ++iDY)
	{
		for (int iDX = -kRules.iOverviewNear; iDX <= kRules.iOverviewNear; ++iDX)
		{
			const CvPlot* const pLoopPlot = plotXY(pPlot->getX_INLINE(), pPlot->getY_INLINE(), iDX, iDY);
			if (pLoopPlot == NULL || pLoopPlot->getNumUnits() == 0)
			{
				continue;
			}
			int iSight = 0;
			for (int i = 0; i < pLoopPlot->getNumUnits(); ++i)
			{
				const CvUnit* const pLoopUnit = pLoopPlot->getUnitByIndex(i);
				if (pLoopUnit != NULL && pLoopUnit->getTeam() == eTeam && isOnField(*pLoopUnit))
				{
					if (getLongSight(*pLoopUnit) > 0 || CvTactics::isLeader(*pLoopUnit))
					{
						iSight = std::max(iSight, kRules.iOverviewSight);
					}
					else if (pLoopPlot->isHills())
					{
						iSight = std::max(iSight, kRules.iOverviewHill);
					}
				}
			}
			for (uint i = 0; iSight > 0 && i < apEnemies.size(); ++i)
			{
				if (plotDistance(pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE(), apEnemies[i]->getX_INLINE(), apEnemies[i]->getY_INLINE()) <= iSight)
				{
					return true;
				}
			}
		}
	}
	return false;
}

// ---- orders ----

bool CvBattlefield::isBearer(const CvUnit& kUnit)
{
	return isOnField(kUnit) && (isScout(kUnit) || CvTactics::isMounted(kUnit)) && !CvTactics::isLeader(kUnit) && GET_TEAM(kUnit.getTeam()).getAtWarCount() > 0;
}

bool CvBattlefield::hasLeader(const CvPlot& kPlot, const CvUnit& kUnit)
{
	for (int i = 0; i < kPlot.getNumUnits(); ++i)
	{
		const CvUnit* const pLoopUnit = kPlot.getUnitByIndex(i);
		if (pLoopUnit != NULL && pLoopUnit != &kUnit && pLoopUnit->getOwnerINLINE() == kUnit.getOwnerINLINE() && isOnField(*pLoopUnit) && CvTactics::isLeader(*pLoopUnit))
		{
			return true;
		}
	}
	return false;
}

void CvBattlefield::onMoved(CvUnit& kUnit, const CvPlot& kFrom)
{
	if (!CvTactics::isActive() || !isOnField(kUnit) || GET_TEAM(kUnit.getTeam()).getAtWarCount() == 0)
	{
		return;
	}
	if (isBearer(kUnit) && hasLeader(kFrom, kUnit))
	{
		kUnit.setOrders(getRules().iOrdersTurns);
	}
	if (kUnit.getOrders() > 0 || CvTactics::isLeader(kUnit))
	{
		bringOrders(kUnit);
	}
}

void CvBattlefield::bringOrders(CvUnit& kUnit)
{
	const CvPlot* const pPlot = kUnit.plot();
	const Rules& kRules = getRules();
	const CvUnit* pFirst = NULL;
	for (int i = 0; i < pPlot->getNumUnits(); ++i)
	{
		CvUnit* const pLoopUnit = pPlot->getUnitByIndex(i);
		// (those who ride with him have heard it already; and nobody hears it twice in a turn)
		if (pLoopUnit == NULL || pLoopUnit == &kUnit || pLoopUnit->getOwnerINLINE() != kUnit.getOwnerINLINE() || pLoopUnit->getGroup() == kUnit.getGroup() || pLoopUnit->isCargo()
			|| pLoopUnit->isLed() || CvTactics::isLeader(*pLoopUnit) || !CvMorale::hasMorale(*pLoopUnit))
		{
			continue;
		}
		pLoopUnit->setLed(true);
		CvMorale::encourage(*pLoopUnit, CvTactics::isLeader(kUnit) ? kRules.iLeaderMorale : kRules.iOrdersMorale, kRules.iOrdersMostMorale);
		pFirst = pFirst == NULL ? pLoopUnit : pFirst;
	}
	if (pFirst != NULL && kUnit.isHuman())
	{
		const CvWString szBuffer = gDLL->getText(CvTactics::isLeader(kUnit) ? "TXT_KEY_MENFOLK_ORDERS_LEADER" : "TXT_KEY_MENFOLK_ORDERS_BROUGHT", kUnit.getNameOrProfessionKey(), pFirst->getNameOrProfessionKey());
		gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_INFO, kUnit.getButton(), COLOR_WHITE, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
	}
}

void CvBattlefield::doTurn(CvUnit& kUnit)
{
	kUnit.setLed(false);
	if (kUnit.getOrders() > 0)
	{
		kUnit.setOrders(kUnit.getOrders() - 1);
	}
	updateSight(kUnit); // (we may know more land by now)
}

// ---- long sight ----

int CvBattlefield::getLongSight(const CvUnit& kUnit)
{
	if (!CvTactics::isActive() || kUnit.getDomainType() != DOMAIN_LAND || kUnit.isCargo() || kUnit.getUnitInfo().isAnimal())
	{
		return 0;
	}
	const Rules& kRules = getRules();
	int iSight = isScout(kUnit) ? kRules.iScoutSight : 0;
	for (uint i = 0; i < kRules.aiSightPromotions.size(); ++i)
	{
		if (kUnit.isHasPromotion(static_cast<PromotionTypes>(kRules.aiSightPromotions[i])))
		{
			return iSight + kRules.iPromotionSight;
		}
	}
	return iSight;
}

void CvBattlefield::collectSight(const CvUnit& kUnit, const CvPlot& kPlot, std::vector<int>& aiPlots)
{
	const int iMore = getLongSight(kUnit);
	if (iMore <= 0)
	{
		return;
	}
	const TeamTypes eTeam = kUnit.getTeam();
	const int iUsual = std::max(0, kUnit.visibilityRange());
	const int iRange = iUsual + iMore;
	for (int iDY = -iRange; iDY <= iRange; ++iDY)
	{
		for (int iDX = -iRange; iDX <= iRange; ++iDX)
		{
			if (std::max(abs(iDX), abs(iDY)) <= iUsual)
			{
				continue;
			}
			const CvPlot* const pLoopPlot = plotXY(kPlot.getX_INLINE(), kPlot.getY_INLINE(), iDX, iDY);
			if (pLoopPlot != NULL && pLoopPlot->isRevealed(eTeam, false)
				&& (CvFieldMap::isLooking(eTeam) || !CvFieldMap::isOnlyOnFieldMap(*pLoopPlot, eTeam)) // (nobody brings home the map of another by looking from afar)
				&& kPlot.canSeeDisplacementPlot(eTeam, iDX, iDY, iDX, iDY, true, false))
			{
				aiPlots.push_back(GC.getMap().plotNumINLINE(pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE()));
			}
		}
	}
}

void CvBattlefield::changeCounts(const CvUnit& kUnit, const std::vector<int>& aiPlots, int iChange)
{
	for (uint i = 0; i < aiPlots.size(); ++i)
	{
		GC.getMap().plotByIndexINLINE(aiPlots[i])->changeVisibilityCount(kUnit.getTeam(), iChange, NO_INVISIBLE);
	}
}

// The unit remembers which plots it has lifted the fog from, so that it takes back exactly these, whatever has changed meanwhile.
// (not saved: the sight of everybody is counted anew when a game is loaded)
void CvBattlefield::changeSight(CvUnit& kUnit, const CvPlot& kPlot, bool bIncrement)
{
	std::vector<int>& aiPlots = kUnit.getLongSightPlots();
	std::vector<int> aiOld;
	aiOld.swap(aiPlots);
	if (bIncrement)
	{
		collectSight(kUnit, kPlot, aiPlots);
		changeCounts(kUnit, aiPlots, 1);
	}
	changeCounts(kUnit, aiOld, -1);
}

void CvBattlefield::updateSight(CvUnit& kUnit)
{
	if (GAME_IS_STARTING_UP || kUnit.plot() == NULL || !kUnit.isOnMap() || (kUnit.getLongSightPlots().empty() && getLongSight(kUnit) <= 0))
	{
		return;
	}
	const CvFieldMap::Look kLook(&kUnit, kUnit.getTeam());
	changeSight(kUnit, *kUnit.plot(), true);
}

// ---- texts ----

void CvBattlefield::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (!CvTactics::isActive() || kUnit.getTeam() != GC.getGameINLINE().getActiveTeam())
	{
		return;
	}
	const int iSight = getLongSight(kUnit);
	if (iSight > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LONG_SIGHT", iSight));
	}
	if (kUnit.plot() != NULL && isBearer(kUnit))
	{
		if (hasLeader(*kUnit.plot(), kUnit))
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_ORDERS_READY"));
		}
		else if (kUnit.getOrders() > 0)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_ORDERS_BORNE", kUnit.getOrders()));
		}
	}
}

void CvBattlefield::appendPromotionHelp(CvWStringBuffer& szBuffer, PromotionTypes ePromotion)
{
	const std::vector<int>& aiPromotions = getRules().aiSightPromotions;
	if (std::find(aiPromotions.begin(), aiPromotions.end(), static_cast<int>(ePromotion)) != aiPromotions.end())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LONG_SIGHT", getRules().iPromotionSight));
	}
}
