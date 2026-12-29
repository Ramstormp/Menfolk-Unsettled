#pragma once

class CvUnit;

// Menfolk: the morale of soldiers on land, an idea of Ramstormp's. Most of them ran before they were killed.
// - Wounds cost morale, more so if they were crowded, taken in the flank, outmaneuvered or shelled; trenches, tactics that help each other
//   and a brave comrade make it easier to bear. Victory lifts it, for the comrades on the plot as well.
// - Who sees a comrade fall loses heart, and the more so if it was one of his own people (CvHeritage).
// - Who breaks falls back a plot and has to form anew, unless he stands in a city or a fort. Morale also changes the strength in battle.
// - Each turn it comes closer to where it is at rest: that depends on experience, pay, wounds, a leader and countrymen beside him.
// - The war cry of the natives (Tactics.xml, iWarCry) frightens the enemies next to them. They themselves are at ease in the woods, and fear artillery.
// - Some are brave and some are timid, for life.
// The numbers are in GlobalDefinesAlt.xml (MENFOLK_MORALE_...).
class CvMorale
{
public:
	enum StateTypes
	{
		STATE_BROKEN,
		STATE_WAVERING,
		STATE_SHAKEN,
		STATE_STEADY,
		STATE_BOLD,
	};

	enum CourageTypes // (saved)
	{
		COURAGE_UNKNOWN,
		COURAGE_ORDINARY,
		COURAGE_BRAVE,
		COURAGE_TIMID,
	};

	enum
	{
		START_MORALE = 70, // (saved as nothing)
	};

	struct Ordeal // what one side has gone through in a battle
	{
		int iLoss; // health (percent)
		bool bWon; // the enemy fell
		bool bShelled;
		bool bFlanked;
		bool bOutmaneuvered;
		bool bCrowded;
		bool bHelped; // by the tactics beside it
		bool bSheltered; // artillery does not break up its tactic
	};

	static bool isActive();
	static bool hasMorale(const CvUnit& kUnit);
	static StateTypes getState(const CvUnit& kUnit);
	static bool isBroken(const CvUnit& kUnit);
	static CvWString getStateName(StateTypes eState);
	static int getStrengthModifier(const CvUnit& kUnit); // percent

	static void doTurn(CvUnit& kUnit);
	static void afterCombat(CvUnit& kUnit, const CvUnit& kEnemy, const Ordeal& kOrdeal);
	static void startTurn(); // before the units of a player have theirs
	static void frighten(const CvUnit& kCrier, int iFear); // the enemies next to it, each of them once a turn
	static int getDamagePercent(const CvUnit& kAttacker, const CvUnit& kDefender); // of the usual damage
	static bool fallBack(CvUnit& kUnit, const CvUnit& kEnemy); // if it has just broken, and there is a way out

	static void encourage(CvUnit& kUnit, int iMorale, int iMost); // up to iMost

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, bool bBrief = false);

private:
	static int getRest(const CvUnit& kUnit); // where it comes to
	static void change(CvUnit& kUnit, int iChange);
};
