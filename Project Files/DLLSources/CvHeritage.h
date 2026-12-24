#pragma once

class CvPopup;

// Menfolk: where in the mother country the colonists come from (a trial: Sweden only, see aHeritages in the .cpp for the list).
// Every European colonist has a heritage for life (CvUnit::getHeritage), a child takes after the people of the colony it is born in.
// A group that is more than half of a colony gives it a bonus, and now and then the two largest groups each want a building:
// the player promises one of them, or refuses both. Kept promises please the group, broken ones make it work less, and somebody leaves.
// The numbers and years are in GlobalDefinesAlt.xml (MENFOLK_HERITAGE_...).
class CvHeritage
{
public:
	enum HeritageTypes
	{
		NO_HERITAGE = -1,
		HERITAGE_SWEDE,
		HERITAGE_FINN,
		HERITAGE_SCANIAN,
		HERITAGE_POMERANIAN,
		NUM_HERITAGES,
	};

	enum MajorityTypes // (other values of CvCity::getHeritageMajority)
	{
		MAJORITY_MIXED = -2,
		MAJORITY_UNKNOWN = -3, // to be counted again
	};

	enum StateTypes // what a colony remembers (CvCity::getHeritageState), 0 is nothing; heritages and buildings are saved + 1
	{
		STATE_MOOD, // NUM_HERITAGES of them
		STATE_MOOD_TURNS = STATE_MOOD + NUM_HERITAGES,
		STATE_DEMAND_HERITAGE = STATE_MOOD_TURNS + NUM_HERITAGES, // 2
		STATE_DEMAND_BUILDING = STATE_DEMAND_HERITAGE + 2, // 2
		STATE_PROMISE_HERITAGE = STATE_DEMAND_BUILDING + 2,
		STATE_PROMISE_BUILDING,
		STATE_PROMISE_TURNS,
		STATE_PAUSE, // turns until somebody may want something again
		STATE_STARTED,
		NUM_STATES,
	};

	static void assign(CvUnit& kUnit, const CvPlot* pPlot); // gives it a heritage if it should have one
	static CvWString getName(int iHeritage); // the people: Finns
	static CvWString getMajorityName(const CvCity& kCity); // empty: no majority

	static int countMajority(const CvCity& kCity); // (slow, use CvCity::getHeritageMajority)
	static int getYieldModifier(const CvCity& kCity, YieldTypes eYield); // percent
	static int getTradeModifier(const CvCity& kCity); // percent, domestic market
	static int getHappiness(const CvCity& kCity, bool bUnhappy);
	static int getWorkModifier(const CvUnit& kUnit); // percent
	static int getPayDiscount(const CvUnit& kUnit); // gold per turn

	static void doPlayerTurn(PlayerTypes ePlayer);
	static void doTurn(CvCity& kCity);
	static void answer(CvCity& kCity, int iChoice); // 0 or 1: a promise to that group, 2: no to both
	static bool launchPopup(CvPopup* pPopup, const CvCity* pCity);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity);
};
