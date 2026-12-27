#include "CvGameCoreDLL.h"
#include "CvRiverCurrent.h"
#include "CvDLLSymbolIFaceBase.h"
#include <algorithm>

namespace
{
	const int MAX_COST = MAX_INT;

	bool s_bDirty = true;
	std::vector<char> s_acWay; // of each plot: the direction the water leaves it, -1 if it has no current
	std::vector<char> s_acFrom; // the direction from which most of the water comes, -1 if it begins here
	std::vector<char> s_acFlow; // the direction in which the current is drawn
	std::vector<char> s_abMeet; // do waters meet here
	std::vector<char> s_abBend; // does the river curve here
	const int aiStepX[NUM_DIRECTION_TYPES] = { 0, 1, 1, 1, 0, -1, -1, -1 };
	const int aiStepY[NUM_DIRECTION_TYPES] = { 1, 1, 0, -1, -1, -1, 0, 1 };
	int s_aiCurrent[NUM_DIRECTION_TYPES];
	int s_aiBend[NUM_DIRECTION_TYPES];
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

	bool isRiverAt(const CvPlot& kPlot, int iWay)
	{
		return isLargeRiver(getNext(kPlot, (iWay + NUM_DIRECTION_TYPES) % NUM_DIRECTION_TYPES));
	}

	// a slanting way only where the river has no other: it would cut the corners of its bed
	int getStepCost(const CvPlot& kPlot, int iWay)
	{
		if (iWay % 2 == 0)
		{
			return 2;
		}
		return isRiverAt(kPlot, iWay - 1) || isRiverAt(kPlot, iWay + 1) ? MAX_COST : 5;
	}

	bool isMouth(const CvPlot& kPlot, int iWay, bool bLake)
	{
		const CvPlot* pNext = getNext(kPlot, iWay);
		return pNext != NULL && pNext->isWater() && !isLargeRiver(pNext) && pNext->isLakeTerrain() == bLake;
	}

	// the best direction to the sea or a lake next to the plot, -1 if there is none. A river that runs along the coast does not
	// turn aside to it at once
	int getMouth(const CvPlot& kPlot, bool bLake, int& iBestCost)
	{
		int iBest = -1;
		iBestCost = MAX_COST;
		for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
		{
			if (isMouth(kPlot, iWay, bLake))
			{
				const int iCost = (iWay % 2 == 0 ? 0 : 8) + (isRiverAt(kPlot, iWay + 2) && isRiverAt(kPlot, iWay + 6) && !isRiverAt(kPlot, iWay + 4) ? 8 : 0);
				if (iCost < iBestCost)
				{
					iBestCost = iCost;
					iBest = iWay;
				}
			}
		}
		return iBest;
	}

	// how far the main stream has come in its last steps before the plot
	void addStepsBefore(int iIndex, int iSteps, int& iX, int& iY)
	{
		for (int i = 0; i < iSteps && s_acFrom[iIndex] != -1; ++i)
		{
			const int iFrom = s_acFrom[iIndex];
			iX -= aiStepX[iFrom];
			iY -= aiStepY[iFrom];
			iIndex = getIndex(*getNext(*GC.getMap().plotByIndexINLINE(iIndex), iFrom));
		}
	}

	int getNearestWay(int iX, int iY)
	{
		int iBest = -1;
		float fBest = 0.0f;
		for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
		{
			const float fValue = (iX * aiStepX[iWay] + iY * aiStepY[iWay]) * (iWay % 2 == 0 ? 1.0f : 0.70710678f);
			if (fValue > fBest + 0.001f)
			{
				fBest = fValue;
				iBest = iWay;
			}
		}
		return iBest;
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
				const int iStep = getStepCost(kPlot, iWay);
				const int iCost = iStep == MAX_COST ? MAX_COST : aiCost[iIndex] + iStep;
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
		s_aiBend[iWay] = GC.getInfoTypeForString(CvString::format("FEATURE_RIVER_BEND_%s", aszWays[iWay]).c_str(), true);
	}
	s_aiSwirl[0] = GC.getInfoTypeForString("FEATURE_RIVER_SWIRL_LEFT", true);
	s_aiSwirl[1] = GC.getInfoTypeForString("FEATURE_RIVER_SWIRL_RIGHT", true);

	const int iNumPlots = GC.getMap().numPlotsINLINE();
	s_acWay.assign(iNumPlots, -1);
	std::vector<int> aiCost(iNumPlots, MAX_COST);
	std::vector<int> aiOpen;
	std::vector<int> aiSea(iNumPlots, -1);
	std::vector<int> aiSeaCost(iNumPlots, MAX_COST);

	// to the sea, else to a lake
	for (int iLake = 0; iLake < 2; ++iLake)
	{
		for (int i = 0; i < iNumPlots; ++i)
		{
			const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(i);
			if (isLargeRiver(&kPlot) && aiCost[i] == MAX_COST)
			{
				int iMouthCost;
				const int iMouth = getMouth(kPlot, iLake == 1, iMouthCost);
				if (iMouth != -1)
				{
					aiSeaCost[i] = iMouthCost;
					aiSea[i] = iMouth;
					aiOpen.push_back(i);
				}
			}
		}
		for (size_t i = 0; i < aiOpen.size(); ++i)
		{
			aiCost[aiOpen[i]] = aiSeaCost[aiOpen[i]];
			s_acWay[aiOpen[i]] = static_cast<char>(aiSea[aiOpen[i]]);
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

	// the main stream: from the springs to the sea, each plot hands its water on
	std::vector<std::pair<int, int> > aOrder;
	for (int i = 0; i < iNumPlots; ++i)
	{
		if (s_acWay[i] != -1)
		{
			aOrder.push_back(std::make_pair(-aiCost[i], i));
		}
	}
	std::sort(aOrder.begin(), aOrder.end());
	s_acFrom.assign(iNumPlots, -1);
	s_acFlow.assign(iNumPlots, -1);
	s_abMeet.assign(iNumPlots, 0);
	std::vector<int> aiWater(iNumPlots, 1);
	std::vector<int> aiMost(iNumPlots, 0);
	for (size_t i = 0; i < aOrder.size(); ++i)
	{
		const int iIndex = aOrder[i].second;
		const CvPlot* pNext = getNext(*GC.getMap().plotByIndexINLINE(iIndex), s_acWay[iIndex]);
		if (isLargeRiver(pNext))
		{
			const int iNext = getIndex(*pNext);
			s_abMeet[iNext] = s_acFrom[iNext] != -1;
			aiWater[iNext] += aiWater[iIndex];
			if (aiWater[iIndex] > aiMost[iNext])
			{
				aiMost[iNext] = aiWater[iIndex];
				s_acFrom[iNext] = static_cast<char>(getOpposite(s_acWay[iIndex]));
			}
		}
	}

	// at the mouth: to the sea that lies ahead of the stream
	for (size_t i = 0; i < aOrder.size(); ++i)
	{
		const int iIndex = aOrder[i].second;
		const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(iIndex);
		for (int iLake = 0; iLake < 2; ++iLake)
		{
			if (isMouth(kPlot, s_acWay[iIndex], iLake == 1))
			{
				int iX = 0;
				int iY = 0;
				addStepsBefore(iIndex, 3, iX, iY);
				float fBest = 0.0f;
				for (int iWay = 0; iWay < NUM_DIRECTION_TYPES; ++iWay)
				{
					const float fValue = (iX * aiStepX[iWay] + iY * aiStepY[iWay]) * (iWay % 2 == 0 ? 1.0f : 0.7f);
					if (fValue > fBest && isMouth(kPlot, iWay, iLake == 1))
					{
						fBest = fValue;
						s_acWay[iIndex] = static_cast<char>(iWay);
					}
				}
				break;
			}
		}
	}

	// the current is drawn as the river runs from two plots before to two plots behind, so it does not waver
	for (size_t i = 0; i < aOrder.size(); ++i)
	{
		const int iIndex = aOrder[i].second;
		int iX = 0;
		int iY = 0;
		addStepsBefore(iIndex, 2, iX, iY);
		const CvPlot* pPlot = GC.getMap().plotByIndexINLINE(iIndex);
		for (int iStep = 0; iStep < 2 && isLargeRiver(pPlot) && s_acWay[getIndex(*pPlot)] != -1; ++iStep)
		{
			const int iWay = s_acWay[getIndex(*pPlot)];
			iX += aiStepX[iWay];
			iY += aiStepY[iWay];
			pPlot = getNext(*pPlot, iWay);
		}
		const int iFlow = getNearestWay(iX, iY);
		s_acFlow[iIndex] = static_cast<char>(iFlow != -1 ? iFlow : s_acWay[iIndex]);
	}

	// a bend: the water before the plot and that behind it do not flow the same way
	s_abBend.assign(iNumPlots, 0);
	for (size_t i = 0; i < aOrder.size(); ++i)
	{
		const int iIndex = aOrder[i].second;
		const int iFlow = s_acFlow[iIndex];
		const CvPlot& kPlot = *GC.getMap().plotByIndexINLINE(iIndex);
		int aiFlow[2] = { iFlow, iFlow };
		for (int iSide = 0; iSide < 2; ++iSide)
		{
			const CvPlot* pNext = getNext(kPlot, iSide == 0 ? iFlow : getOpposite(iFlow));
			if (isLargeRiver(pNext) && s_acFlow[getIndex(*pNext)] != -1)
			{
				aiFlow[iSide] = s_acFlow[getIndex(*pNext)];
			}
		}
		s_abBend[iIndex] = aiFlow[0] != aiFlow[1];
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
			const int iIndex = getIndex(kPlot);
			if (s_acWay[iIndex] != -1)
			{
				int iWay = s_acFlow[iIndex];
				if (iMode < 0)
				{
					iWay = getOpposite(iWay);
				}
				if (s_aiBend[iWay] != -1 && (s_abBend[iIndex] != 0 || s_abMeet[iIndex] != 0))
				{
					iCurrent = s_aiBend[iWay]; // full of eddies
				}
				else
				{
					iCurrent = s_aiCurrent[iWay];

					// a single eddy here and there, always at the same plots
					const unsigned int uiHash = (kPlot.getX_INLINE() * 73856093u) ^ (kPlot.getY_INLINE() * 19349663u);
					if ((uiHash >> 4) % 7 == 0)
					{
						iSwirl = s_aiSwirl[(uiHash >> 9) % 2];
					}
				}
			}
		}
	}

	setSymbol(pCurrent, iCurrent, kPlot);
	setSymbol(pSwirl, iSwirl, kPlot);
}
