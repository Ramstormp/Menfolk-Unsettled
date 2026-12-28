#pragma once

// Menfolk: the game option GAMEOPTION_PTSD24_CONTENT limits the goods, buildings, units, professions, improvements and bonuses to those of
// PTSD 2.4, with the costs and recipes of that version. The infos themselves are changed when a game is started or loaded (and changed
// back for a game without the option), so the game and the AI need no other rules.
// With GAMEOPTION_RANDOM_GOODS too some of the goods are exchanged for others, not the same in every game (CvContentSwapData.h). The lists are in CvContentLimitData.h
// The buildings of a victory always exist, also those of a nation

class CvContentLimit
{
public:
	static void update(int iSwaps); // called when a game is started or loaded, as soon as the options are known
	static int chooseSwaps(unsigned int uiSeed); // the exchanges of a new game: a bit for each of CONTENT_SWAPS
	static bool isYieldAllowed(YieldTypes eYield) { return !ms_bActive || eYield < 0 || eYield >= NUM_YIELD_TYPES || ms_abYield[eYield]; }
	static bool isUnitAllowed(UnitTypes eUnit);
	static bool isBonusAllowed(BonusTypes eBonus);
	static bool isImprovementAllowed(ImprovementTypes eImprovement);
	static bool isEventTriggerAllowed(EventTriggerTypes eTrigger); // no quests about goods which do not exist

private:
	static void save();
	static void updateLists();
	static void apply();
	static void restore();
	static void updateDomesticDemand();
	static void saveBlades();
	static void setBlades(bool bBlades);
	static void setNames(CvInfoBase& kInfo, const CvWString& szDescription, const CvWString& szStrategy);

	static bool ms_bActive;
	static int ms_iSwaps;
	static bool ms_abYield[];
};
