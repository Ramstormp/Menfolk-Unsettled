#pragma once

// Menfolk: the game option GAMEOPTION_DISEASE_AND_HARDSHIP. The health of people is that of the unit (100 less its damage).
// - An ocean crossing on a ship of a human player costs health: slaves suffer more than colonists, less on a slave ship that is not crowded.
//   Food and provisions on board are eaten and halve the loss. A slave ship has some slots that only slaves can use.
// - Weak people produce less, and recover slowly in a settlement, faster with a hospital and a healer. Very weak ones can die without a healer.
// - Native slaves and converted natives catch a disease easily in their first time in a colony (also those of the AI): then they die, or
//   recover and are immune. A healer in the settlement halves the deaths.
class CvHardship
{
public:
	enum DiseaseStates
	{
		DISEASE_NONE,
		DISEASE_ILL,
		DISEASE_IMMUNE,
	};
	enum VoyageTypes
	{
		VOYAGE_CROSSING,
		VOYAGE_PORT_ROYAL,
	};

	static bool isActive();

	static bool isBoundByWounds(const CvUnit& kUnit); // a wounded soldier of the player keeps the arms until healed, or the healing would be free
	static bool isKeptInCalling(const CvUnit& kUnit); // by wounds, or by the battle of this turn
	static void showKeptInCalling(const CvUnit& kUnit, const CvCity& kCity); // tells the player why, when he tries to give the unit another
	static bool isPatient(const CvUnit& kUnit); // heals by the rules here, and for free
	static int getHealRate(const CvUnit& kUnit, const CvPlot* pPlot);
	static int getOutput(const CvUnit* pUnit, int iOutput); // what is left of the production of a weak worker
	static void onHealthChanged(CvUnit& kUnit);

	static void doVoyage(CvUnit& kShip, VoyageTypes eVoyage);
	static void doTurn(CvPlayer& kPlayer);
	static int treat(CvCity& kCity, bool bTest); // by a doctor (CvTownVisit), returns how many were ill or weak

	static int getExtraSlaveSlots(const CvUnit& kShip);
	static int getUsedSlots(const CvUnit& kShip); // without those that only slaves can use
	static int getFreeSlots(const CvUnit& kShip, const CvUnit& kPassenger);

	static void appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit);
	static void appendShipHelp(CvWStringBuffer& szBuffer, const CvUnit& kShip);

private:
	static bool isPerson(const CvUnit& kUnit);
	static bool isSlave(const CvUnit& kUnit);
	static bool isHealerIn(const CvCity* pCity);
	static int getOutputPercent(const CvUnit& kUnit);
	static int getCatchChance(const CvUnit& kUnit);
	static int countSlaves(const CvUnit& kShip);
	static void getOnBoard(const CvUnit& kShip, std::vector<CvUnit*>& apPeople, std::vector<CvUnit*>& apFood);
	static int eat(const std::vector<CvUnit*>& apFood, int iPeople, VoyageTypes eVoyage, bool bTest);
	static int getLoss(const CvUnit& kShip, bool bSlave, int iFedPercent, VoyageTypes eVoyage);
	static void doPerson(CvUnit& kUnit, CvCity* pCity, int iIllHere);
	static void die(CvUnit& kUnit, CvCity* pCity, const char* szKey);
	static void message(const CvUnit& kUnit, const CvWString& szText, bool bBad);
};
