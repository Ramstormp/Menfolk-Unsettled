#pragma once

// Menfolk: the current of the large rivers. The game draws all water with one and the same moving surface, it does not know rivers. So a model
// with a moving texture (Art/Terrain/Features/River_Current) lies on the water of each plot of a large river, in the direction of the sea, and
// here and there a swirl. The models are features (FEATURE_RIVER_CURRENT_...) which no plot really has, only the symbols are made of them.
// MENFOLK_RIVER_CURRENT: 1 on, 0 off, -1 the other way round

class CvPlot;
class CvFeature;

class CvRiverCurrent
{
public:
	static void setDirty(); // the rivers have changed (also for each new map)
	static void update(const CvPlot& kPlot, CvFeature*& pCurrent, CvFeature*& pSwirl); // makes, changes or removes the symbols

	static void setSymbol(CvFeature*& pSymbol, int iFeature, const CvPlot& kPlot); // makes, changes or (with -1) removes one symbol

private:
	static void findWays();
	static void findWaysFrom(std::vector<int>& aiOpen, std::vector<int>& aiCost);
};
