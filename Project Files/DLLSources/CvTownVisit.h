#pragma once

// Menfolk: people who go from colony to colony.
// - The firebrand preacher: once in a while (mostly in the years of the great awakening) the preaching of an expert preacher who works in a church
//   catches fire. For some turns he moves faster and can hold an inspired sermon in every colony he comes to: many crosses at once and some more on
//   the turns after, but nobody there builds anything on that day.
// - The doctor: treats a colony. Its health recovers half of what it lacks (so more where it is worse), the ill are cured and the weak are better.
//   It costs some gold, then he has to rest for some turns, and the colony cannot be treated again for a while.
class CvTownVisit
{
public:
	// (the "calling" of a unit: turns that a firebrand has left, or that a doctor still rests)
	static bool isFirebrand(const CvUnit& kUnit);
	static bool isDoctor(const CvUnit& kUnit);
	static int getExtraMoves(const CvUnit& kUnit);

	static bool canPreach(const CvUnit& kUnit, bool bTestVisible);
	static void preach(CvUnit& kUnit);
	static bool canTreat(const CvUnit& kUnit, bool bTestVisible);
	static void treat(CvUnit& kUnit);

	static void doTurn(CvPlayer& kPlayer); // the callings, the start of a new firebrand, the doctors of the AI
	static bool doAI(CvUnitAI& kUnit); // the tour of a firebrand of the AI, returns true if he had something to do

	// the day of the sermon: called before and after the yields of the turn are made
	static void beginYields(const CvCity& kCity, std::vector<int>& aiKeep);
	static void endYields(CvCity& kCity, const std::vector<int>& aiKeep);
	static int getCrossesModifier(const CvCity& kCity);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, CommandTypes eCommand);
	static void appendBillboard(CvWStringBuffer& szBuffer, const CvCity& kCity);

private:
	static int getSermonCrosses(const CvCity& kCity);
	static int getHealthGain(const CvCity& kCity);
	static int getTreatGold(const CvCity& kCity);
	static CvCity* getOwnCity(const CvUnit& kUnit);
	static void startFirebrand(CvPlayer& kPlayer);
};
