#pragma once

class CvPopup;
class CvPopupInfo;

// Menfolk: enslaved people, convicts and prisoners of war who run away from a colony.
// - How often: happiness as before, and now also how many of the colony are not free, crime that the law does not stop, how many soldiers stand there
//   and whether a native village is near. The colonies of the AI have runaways too (fewer).
// - Where to: the nearest native village, or else hills, forest and marsh far from the colonies. Who is not caught there for some turns is free.
// - The village sends them back or takes them in, depending on how it likes the owner. A human owner can then ask for them back, or let them stay.
class CvRunaways
{
public:
	static bool isActive();
	static int getChance(const CvCity& kCity, const CvUnit& kUnit, bool bRevolt); // per turn, of 10000
	static bool escape(CvCity& kCity, const CvUnit& kUnit); // puts the runaway on the map, returns false if there is nowhere to go

	static bool doMove(CvUnitAI& kUnit); // returns false if it is not a runaway of a colony
	static void doTurn(CvPlayer& kPlayer); // of the wild player: who came to a village, who is free now

	static bool launchPopup(CvPopup* pPopup, const CvPopupInfo& kInfo);
	static void answer(PlayerTypes ePlayer, int iVillageAndChoice, int iCity, int iUnitType);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity);

private:
	static int getCauses(const CvCity& kCity); // percent
	static int getReturnChance(PlayerTypes eNative, PlayerTypes eMaster, UnitTypes eUnit);
	static void arrive(CvUnit& kUnit, CvCity& kVillage);
	static bool sendBack(UnitTypes eUnit, PlayerTypes eMaster, const CvPlot& kFrom, int iHeritage = -1);
};
