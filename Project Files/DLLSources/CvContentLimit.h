#pragma once

// Menfolk: the game option GAMEOPTION_PTSD24_CONTENT limits the goods, buildings, units, professions, improvements and bonuses to those of
// PTSD 2.4, with the costs and recipes of that version. The infos themselves are changed when a game is started or loaded (and changed
// back for a game without the option), so the game and the AI need no other rules. The lists are in CvContentLimitData.h

class CvContentLimit
{
public:
	static void update(); // called when a game is started or loaded, as soon as the options are known
	static bool isYieldAllowed(YieldTypes eYield) { return !ms_bActive || eYield < 0 || eYield >= NUM_YIELD_TYPES || ms_abYield[eYield]; }
	static bool isBonusAllowed(BonusTypes eBonus);
	static bool isImprovementAllowed(ImprovementTypes eImprovement);
	static bool isEventTriggerAllowed(EventTriggerTypes eTrigger); // no quests about goods which do not exist

private:
	static void save();
	static void apply();
	static void restore();
	static void updateDomesticDemand();

	static bool ms_bActive;
	static bool ms_abYield[];
};
