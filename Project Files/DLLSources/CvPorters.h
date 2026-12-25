#pragma once

// Menfolk: native porters. A unit in the territory of a tribe can pay the tribe to take it to our settlement nearest to its border.
// The unit is off the map for fewer turns than the walk would take. The tribe can also rob or kill it on the way: the worse it likes us, the more often.
class CvPorters
{
public:
	static bool canHire(const CvUnit& kUnit, bool bTestVisible);
	static void hire(CvUnit& kUnit);
	static void doTurn(CvPlayer& kPlayer);

	static void appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);

private:
	static PlayerTypes getTribe(const CvUnit& kUnit);
	static CvCity* findColony(const CvUnit& kUnit, PlayerTypes eTribe);
	static int getWalkTurns(const CvUnit& kUnit, const CvCity& kCity);
	static int getPorterTurns(int iWalkTurns);
	static int getPrice(const CvUnit& kUnit, PlayerTypes eTribe, int iWalkTurns);
	static int getRisk(const CvUnit& kUnit, PlayerTypes eTribe); // percent
	static void arrive(CvUnit& kUnit);
};
