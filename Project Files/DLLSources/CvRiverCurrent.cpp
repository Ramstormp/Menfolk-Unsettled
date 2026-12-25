#include "CvGameCoreDLL.h"
#include "CvRiverCurrent.h"
#include "CvDLLSymbolIFaceBase.h"

namespace
{
	const int MAX_COST = MAX_INT;

	bool s_bDirty = true;
	std::vector<char> s_acWay; // of each plot: the direction the water leaves it, -1 if it has no current
	int s_aiCurrent[NUM_DIRECTION_TYPES];
	int s_aiSwirl[2];

	bool isLargeRiver(const CvPlot* pPlot)
	{
		return pPlot != NULL && pPlot->getTerrainType() == TERRAIN_LARGE_RIVERS;
	}

	CvPlot* getNext(const CvPlot& kPlot, int iWay)
	{
		return plotDirection(kPlot.getX_INLINE(), kPlot.getY_INLINE(), static_cast<DirectionTypes>(iWay));
	}

	int getIndex(const CvPlot& kPlot)
	{
		return GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE());
	}

	int getOpposite(int iWay)
	{
		return (iWay + NUM_DIRECTION_TYPES / 2) % NUM_DIRECTION_TYPES;
	}

	// the straight ways first
	int getStepCost(int iWay)
	{
		return iWay % 2 == 0 ? 2 : 3;
	}

	// the direction to the sea or a lake next to the plot, -1 if there is none
	int getMouth(const CvPlot& kPlot, bool bLake)
	{
		for (int iPass = 0; iPass < 2; ++iPass)
		{
			for (int iWay = iPass; iWay < NUM_DIRECTION_TYPES; iWay += 2)
			{
				const CvPlot* pNext = getNext(kPlot, iWay);
				if (pNext != NULL && pNext->isWater() && !isLargeRiver(pNext) && pNext->isLakeTerrain() == bLake)
				{
					return iWay;
				}
			}
		}
		return -1;
	}
}

void CvRiverCurrent::setDirty()
{
	s_bDirty = true;
}

// all plots of the river from which the open ones can be reached get their way
void CvRiverCurrent::findWaysFrom(std::vector<int>& aiOpen, std::vector<int>& aiCost)
{
	for (size_t i = 0; i < aiOpen.size(); ++i)
	{
		const int iIndex = aiOpen[i];
		const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(iIndex);
		for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
		{
			const CvPlot* pNext = getNext(kPlot, iWay);
			if (isLargeRiver(pNext))
			{
				const int iNext = getIndex(*pNext);
				const int iCost = aiCost[iIndex] + getStepCost(iWay);
				if (iCost < aiCost[iNext])
				{
					aiCost[iNext] = iCost;
					s_acWay[iNext] = static_cast<char>(getOpposite(iWay));
					aiOpen.push_back(iNext); // again if it was there before: a shorter way
				}
			}
		}
	}
	aiOpen.clear();
}

void CvRiverCurrent::findWays()
{
	s_bDirty = false;

	const char* aszWays[NUM_DIRECTION_TYPES] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
	for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
	{
		s_aiCurrent[iWay] = GC.getInfoTypeForString(CvString::format("FEATURE_RIVER_CURRENT_%s", aszWays[iWay]).c_str(), true);
	}
	s_aiSwirl[0] = GC.getInfoTypeForString("FEATURE_RIVER_SWIRL_LEFT", true);
	s_aiSwirl[1] = GC.getInfoTypeForString("FEATURE_RIVER_SWIRL_RIGHT", true);

	const int iNumPlots = GC.getMap().numPlotsINLINE();
	s_acWay.assign(iNumPlots, -1);
	std::vector<int> aiCost(iNumPlots, MAX_COST);
	std::vector<int> aiOpen;

	// to the sea, else to a lake
	for (int iLake = 0; iLake < 2; ++iLake)
	{
		for (int i = 0; i < iNumPlots; ++i)
		{
			const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(i);
			if (isLargeRiver(&kPlot) && aiCost[i] == MAX_COST)
			{
				const int iMouth = getMouth(kPlot, iLake == 1);
				if (iMouth != -1)
				{
					aiCost[i] = 0;
					s_acWay[i] = static_cast<char>(iMouth);
					aiOpen.push_back(i);
				}
			}
		}
		findWaysFrom(aiOpen, aiCost);
	}

	// neither of them: to an end of the river, else to any plot of it
	for (int iAny = 0; iAny < 2; ++iAny)
	{
		for (int i = 0; i < iNumPlots; ++i)
		{
			const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(i);
			if (isLargeRiver(&kPlot) && aiCost[i] == MAX_COST)
			{
				int iNeighbors = 0;
				int iFrom = 0;
				for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
				{
					if (isLargeRiver(getNext(kPlot, iWay)))
					{
						++iNeighbors;
						iFrom = iWay;
					}
				}
				if (iNeighbors == 1 || iAny == 1)
				{
					aiCost[i] = 0;
					s_acWay[i] = static_cast<char>(getOpposite(iFrom));
					aiOpen.push_back(i);
					findWaysFrom(aiOpen, aiCost);
				}
			}
		}
	}
}

void CvRiverCurrent::setSymbol(CvFeature*& pSymbol, int iFeature, const CvPlot& kPlot)
{
	if (iFeature < 0)
	{
		if (pSymbol != NULL)
		{
			gDLL->getFeatureIFace()->destroy(pSymbol);
			pSymbol = NULL;
		}
		return;
	}
	if (pSymbol != NULL && gDLL->getFeatureIFace()->getFeature(pSymbol) == iFeature)
	{
		return;
	}
	if (pSymbol != NULL)
	{
		gDLL->getFeatureIFace()->destroy(pSymbol);
	}
	pSymbol = gDLL->getFeatureIFace()->createFeature();
	if (pSymbol != NULL)
	{
		gDLL->getFeatureIFace()->init(pSymbol, 0, 0, iFeature, const_cast<CvPlot*>(&kPlot));
		if (gDLL->getFeatureIFace()->IsHidden(pSymbol))
		{
			gDLL->getFeatureIFace()->Hide(pSymbol, false);
		}
	}
}

void CvRiverCurrent::update(const CvPlot& kPlot, CvFeature*& pCurrent, CvFeature*& pSwirl)
{
	int iCurrent = -1;
	int iSwirl = -1;

	if (isLargeRiver(&kPlot) && kPlot.isRevealed(GC.getGameINLINE().getActiveTeam(), true))
	{
		static const int iMode = GC.getDefineINT("MENFOLK_RIVER_CURRENT");
		if (iMode != 0)
		{
			if (s_bDirty)
			{
				findWays();
			}
			const int iOut = s_acWay[getIndex(kPlot)];
			if (iOut != -1)
			{
				// in a bend the current goes the way between where the water comes from and where it leaves
				int iTurn = 0;
				int iNumFrom = 0;
				for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
				{
					const CvPlot* pNext = getNext(kPlot, iWay);
					if (isLargeRiver(pNext) && s_acWay[getIndex(*pNext)] == getOpposite(iWay))
					{
						int iThisTurn = (iOut - getOpposite(iWay) + NUM_DIRECTION_TYPES) % NUM_DIRECTION_TYPES;
						if (iThisTurn > NUM_DIRECTION_TYPES / 2)
						{
							iThisTurn -= NUM_DIRECTION_TYPES;
						}
						if (iNumFrom == 0 || abs(iThisTurn) < abs(iTurn)) // the straightest one is the main river
						{
							iTurn = iThisTurn;
						}
						++iNumFrom;
					}
				}
				int iWay = (iOut - iTurn / 2 + NUM_DIRECTION_TYPES) % NUM_DIRECTION_TYPES;
				if (iMode < 0)
				{
					iWay = getOpposite(iWay);
				}
				iCurrent = s_aiCurrent[iWay];

				// always the same plots, more often in bends and where rivers meet
				const unsigned int uiHash = (kPlot.getX_INLINE() * 73856093u) ^ (kPlot.getY_INLINE() * 19349663u);
				if ((uiHash >> 4) % (abs(iTurn) >= 2 || iNumFrom > 1 ? 2 : 6) == 0)
				{
					iSwirl = s_aiSwirl[iTurn != 0 ? (iTurn > 0 ? 1 : 0) : (uiHash >> 9) % 2];
				}
			}
		}
	}

	setSymbol(pCurrent, iCurrent, kPlot);
	setSymbol(pSwirl, iSwirl, kPlot);
}
