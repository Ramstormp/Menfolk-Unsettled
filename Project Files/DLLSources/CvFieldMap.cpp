#include "CvGameCoreDLL.h"
#include "CvFieldMap.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvMap.h"
#include "CvPlot.h"
#include "CvUnit.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvDLLEngineIFaceBase.h"
#include <algorithm>
#include <iterator>

static const size_t MIN_NEWS = 5; // plots, for a message when a map comes home

static CvUnit* s_pLooking = NULL;
static bool s_bDirty = true;
static std::vector<char> s_aabField[MAX_TEAMS]; // of each plot: is it only on somebody's own map. Follows from the maps of the units, so it is not saved

static bool isActive()
{
	static const bool bAlways = GC.getDefineINT("MENFOLK_FIELD_MAP_ALWAYS") != 0;
	return bAlways || GC.getGameINLINE().isOption(GAMEOPTION_MAPS_BROUGHT_HOME);
}

static int getIndex(const CvPlot& kPlot)
{
	return GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE());
}

static std::vector<char>& getField(TeamTypes eTeam)
{
	const size_t iNumPlots = GC.getMap().numPlotsINLINE();
	if (s_bDirty || s_aabField[eTeam].size() != iNumPlots)
	{
		s_bDirty = false;
		for (int i = 0; i < MAX_TEAMS; ++i)
		{
			s_aabField[i].assign(iNumPlots, 0);
		}
		for (int i = 0; i < MAX_PLAYERS; ++i)
		{
			const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
			if (kPlayer.isAlive())
			{
				int iLoop;
				for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
				{
					const std::vector<int>& aiMap = pUnit->getFieldMap();
					for (size_t j = 0; j < aiMap.size(); ++j)
					{
						if (aiMap[j] >= 0 && aiMap[j] < static_cast<int>(iNumPlots))
						{
							s_aabField[kPlayer.getTeam()][aiMap[j]] = 1;
						}
					}
				}
			}
		}
	}
	return s_aabField[eTeam];
}

static void setColorsDirty(TeamTypes eTeam)
{
	if (eTeam == GC.getGameINLINE().getActiveTeam())
	{
		gDLL->getInterfaceIFace()->setDirty(ColoredPlots_DIRTY_BIT, true);
	}
}

static bool hasColony(TeamTypes eTeam)
{
	for (int i = 0; i < MAX_PLAYERS; ++i)
	{
		const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
		if (kPlayer.isAlive() && kPlayer.getTeam() == eTeam && kPlayer.getNumCities() > 0)
		{
			return true;
		}
	}
	return false;
}

// takes these plots (in order) from the maps of all units of the team
static void removeFromMaps(TeamTypes eTeam, const std::vector<int>& aiPlots)
{
	for (int i = 0; i < MAX_PLAYERS; ++i)
	{
		const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
		if (kPlayer.isAlive() && kPlayer.getTeam() == eTeam)
		{
			int iLoop;
			for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
			{
				std::vector<int>& aiMap = pUnit->getFieldMap();
				if (!aiMap.empty())
				{
					std::vector<int> aiRest;
					std::set_difference(aiMap.begin(), aiMap.end(), aiPlots.begin(), aiPlots.end(), std::back_inserter(aiRest));
					aiMap.swap(aiRest);
				}
			}
		}
	}
}

CvFieldMap::Look::Look(const CvUnit* pUnit, TeamTypes eTeam) : m_pBefore(s_pLooking)
{
	const bool bField = pUnit != NULL && pUnit->getDomainType() == DOMAIN_LAND && !pUnit->isCargo() && pUnit->getTeam() == eTeam && pUnit->isHuman() && isActive() && hasColony(eTeam)
		&& !(pUnit->plot() != NULL && pUnit->plot()->isCity() && pUnit->plot()->getTeam() == eTeam);
	s_pLooking = bField ? const_cast<CvUnit*>(pUnit) : NULL;
}

CvFieldMap::Look::~Look()
{
	s_pLooking = m_pBefore;
}

void CvFieldMap::setDirty()
{
	s_bDirty = true;
}

bool CvFieldMap::isLooking(TeamTypes eTeam)
{
	return s_pLooking != NULL && s_pLooking->getTeam() == eTeam;
}

bool CvFieldMap::isOnlyOnFieldMap(const CvPlot& kPlot, TeamTypes eTeam)
{
	return isActive() && getField(eTeam)[getIndex(kPlot)] != 0;
}

void CvFieldMap::see(const CvPlot& kPlot, TeamTypes eTeam, bool bNew)
{
	if (!isActive())
	{
		return;
	}
	const int iIndex = getIndex(kPlot);
	std::vector<char>& abField = getField(eTeam);
	if (isLooking(eTeam))
	{
		if (bNew || abField[iIndex] != 0)
		{
			abField[iIndex] = 1;
			std::vector<int>& aiMap = s_pLooking->getFieldMap();
			std::vector<int>::iterator it = std::lower_bound(aiMap.begin(), aiMap.end(), iIndex);
			if (it == aiMap.end() || *it != iIndex)
			{
				aiMap.insert(it, iIndex);
			}
		}
	}
	else if (abField[iIndex] != 0)
	{
		// a ship or a colony sees it too
		abField[iIndex] = 0;
		removeFromMaps(eTeam, std::vector<int>(1, iIndex));
		grantFatherPoints(kPlot, eTeam);
		setColorsDirty(eTeam);
	}
}

void CvFieldMap::grantFatherPoints(const CvPlot& kPlot, TeamTypes eTeam)
{
	for (int i = 0; i < GC.getNumFatherPointInfos(); ++i)
	{
		const FatherPointTypes ePointType = (FatherPointTypes)i;
		const int iGameSpeed = GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent();
		int iPoints = kPlot.isWater() ? GC.getFatherPointInfo(ePointType).getWaterTilePoints() : GC.getFatherPointInfo(ePointType).getLandTilePoints();
		iPoints *= iGameSpeed * GET_TEAM(eTeam).getBestFatherPointMultiplier() / 10000;
		GET_TEAM(eTeam).changeFatherPoints(ePointType, iPoints);
	}
}

void CvFieldMap::arrive(CvUnit& kUnit)
{
	if (kUnit.getFieldMap().empty())
	{
		return;
	}
	const UnitTravelStates eState = kUnit.getUnitTravelState();
	const bool bPort = eState == UNIT_TRAVEL_STATE_IN_EUROPE || eState == UNIT_TRAVEL_STATE_IN_AFRICA || eState == UNIT_TRAVEL_STATE_IN_PORT_ROYAL;
	if (bPort || (kUnit.plot() != NULL && kUnit.isOnMap() && kUnit.plot()->isCity() && kUnit.plot()->getTeam() == kUnit.getTeam()))
	{
		deliver(kUnit);
	}
}

void CvFieldMap::deliver(CvUnit& kUnit)
{
	if (kUnit.getFieldMap().empty())
	{
		return;
	}
	const TeamTypes eTeam = kUnit.getTeam();
	std::vector<char>& abField = getField(eTeam);
	const std::vector<int> aiMap = kUnit.getFieldMap();
	size_t iNews = 0;
	for (size_t i = 0; i < aiMap.size(); ++i)
	{
		CvPlot* const pPlot = GC.getMap().plotByIndexINLINE(aiMap[i]);
		if (pPlot != NULL && abField[aiMap[i]] != 0)
		{
			abField[aiMap[i]] = 0;
			grantFatherPoints(*pPlot, eTeam);
			++iNews;
		}
	}
	removeFromMaps(eTeam, aiMap);
	kUnit.getFieldMap().clear();
	setColorsDirty(eTeam);
	if (iNews >= MIN_NEWS)
	{
		gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_FIELD_MAP_HOME", kUnit.getNameKey()),
			kUnit.coord(), NULL, MESSAGE_TYPE_MINOR_EVENT, kUnit.getButton(), COLOR_GREEN, false, false);
	}
}

void CvFieldMap::inherit(CvUnit& kUnit, const CvUnit& kFrom)
{
	if (kFrom.getFieldMap().empty())
	{
		return;
	}
	if (kUnit.getTeam() == kFrom.getTeam())
	{
		std::vector<int> aiBoth;
		std::set_union(kUnit.getFieldMap().begin(), kUnit.getFieldMap().end(), kFrom.getFieldMap().begin(), kFrom.getFieldMap().end(), std::back_inserter(aiBoth));
		kUnit.getFieldMap().swap(aiBoth); // (kFrom keeps its own, nothing is lost if it goes now)
	}
}

void CvFieldMap::lose(CvUnit& kUnit)
{
	if (kUnit.getFieldMap().empty())
	{
		return;
	}
	const TeamTypes eTeam = kUnit.getTeam();
	if (!isActive() || !GET_PLAYER(kUnit.getOwnerINLINE()).isAlive() || !hasColony(eTeam))
	{
		deliver(kUnit);
		return;
	}
	std::vector<char>& abField = getField(eTeam);
	std::vector<int> aiMap;
	aiMap.swap(kUnit.getFieldMap());

	// what others have on their maps stays
	for (int i = 0; i < MAX_PLAYERS && !aiMap.empty(); ++i)
	{
		const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
		if (kPlayer.isAlive() && kPlayer.getTeam() == eTeam)
		{
			int iLoop;
			for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
			{
				if (pUnit != &kUnit && !pUnit->getFieldMap().empty())
				{
					std::vector<int> aiRest;
					std::set_difference(aiMap.begin(), aiMap.end(), pUnit->getFieldMap().begin(), pUnit->getFieldMap().end(), std::back_inserter(aiRest));
					aiMap.swap(aiRest);
				}
			}
		}
	}

	int iLost = 0;
	for (size_t i = 0; i < aiMap.size(); ++i)
	{
		CvPlot* const pPlot = GC.getMap().plotByIndexINLINE(aiMap[i]);
		if (pPlot == NULL || abField[aiMap[i]] == 0)
		{
			continue;
		}
		abField[aiMap[i]] = 0;
		if (pPlot->isVisible(eTeam, false) || pPlot->getTeam() == eTeam)
		{
			grantFatherPoints(*pPlot, eTeam);
		}
		else
		{
			pPlot->setRevealed(eTeam, false, false, NO_TEAM);
			++iLost;
		}
	}
	setColorsDirty(eTeam);
	if (iLost > 0)
	{
		gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), true, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_FIELD_MAP_LOST", kUnit.getNameKey()),
			(LPCTSTR)NULL, MESSAGE_TYPE_MAJOR_EVENT, kUnit.getButton(), COLOR_RED); // (it is no longer on the map)
	}
}

namespace
{
	int countFieldNeighbors(const std::vector<char>& abField, const CvPlot& kPlot)
	{
		int iCount = 0;
		for (int i = 0; i < NUM_CARDINALDIRECTION_TYPES; ++i)
		{
			const CvPlot* const pAdjacent = plotCardinalDirection(kPlot.getX_INLINE(), kPlot.getY_INLINE(), (CardinalDirectionTypes)i);
			if (pAdjacent != NULL && abField[GC.getMap().plotNumINLINE(pAdjacent->getX_INLINE(), pAdjacent->getY_INLINE())] != 0)
			{
				++iCount;
			}
		}
		return iCount;
	}
}

// one pale line, as on an old map, around the land that is not known at home; and a shade on every plot of it if the XML asks
// for that. The line does not go around single plots inside or outside, or it would be ragged
void CvFieldMap::showPlots()
{
	static const int iLine = GC.getDefineINT("MENFOLK_FIELD_MAP_LINE");
	static const int iShade = GC.getDefineINT("MENFOLK_FIELD_MAP_SHADE");
	const TeamTypes eTeam = GC.getGameINLINE().getActiveTeam();
	if ((iShade <= 0 && iLine <= 0) || eTeam == NO_TEAM || !isActive() || gDLL->getInterfaceIFace()->isCityScreenUp())
	{
		return;
	}
	const std::vector<char>& abField = getField(eTeam);
	const NiColorA color(0.86f, 0.77f, 0.58f, iShade / 100.0f);
	const NiColorA lineColor(0.93f, 0.82f, 0.58f, iLine / 100.0f);
	for (size_t i = 0; i < abField.size(); ++i)
	{
		const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(i);
		if (iLine > 0 && kPlot.isRevealed(eTeam, false))
		{
			const int iNeighbors = countFieldNeighbors(abField, kPlot);
			if (abField[i] != 0 ? iNeighbors > 0 : iNeighbors == NUM_CARDINALDIRECTION_TYPES)
			{
				gDLL->getEngineIFace()->fillAreaBorderPlot(kPlot.getX_INLINE(), kPlot.getY_INLINE(), lineColor, AREA_BORDER_LAYER_RANGED);
			}
		}
		if (iShade > 0 && abField[i] != 0)
		{
			gDLL->getEngineIFace()->addColoredPlot(kPlot.getX_INLINE(), kPlot.getY_INLINE(), color, PLOT_STYLE_BOX_FILL, PLOT_LANDSCAPE_LAYER_BASE);
		}
	}
}

void CvFieldMap::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (kUnit.getTeam() == GC.getGameINLINE().getActiveTeam() && kUnit.getFieldMap().size() >= MIN_NEWS)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FIELD_MAP_CARRIED"));
	}
}
