#pragma once

class CvPlayer;
class CvCity;
class CvUnit;

// Menfolk: the third workshop of a trade (textile mill, ironworks...) is not there from a year on, somebody has to invent it. Every trade
// gathers points from what the colonies do: people at work in it (masters count twice), goods made and sold, workshops, and schools in the same
// town. The points and the year (iGameYearAvailable, the year when it stops being rare) make the chance of each turn. It is higher if other
// colonies the player has met have the invention. The same rules for the AI.
// Buildings with bInvention in CIV4BuildingInfos.xml, numbers in GlobalDefinesAlt.xml (MENFOLK_INVENTION..., MENFOLK_INVENTIONS 0: by year).
class CvInventions
{
public:
	static bool isNeeded(const CvPlayer& kPlayer, BuildingTypes eBuilding); // this building has to be invented by this player
	static bool isInvented(const CvPlayer& kPlayer, BuildingTypes eBuilding);
	static int getTownBonus(const CvCity& kCity, BuildingTypes eBuilding); // percent faster in the town of the inventor

	static void doTurn(CvPlayer& kPlayer);
	static void doCityTurn(const CvCity& kCity, const int* aiProduced);
	static void onSold(CvPlayer& kPlayer, YieldTypes eYield, int iAmount);

	static CvWString getOverview(const CvPlayer& kPlayer);
	static void openOverview(PlayerTypes ePlayer);
	static CvWString getHelp(const CvPlayer& kPlayer, BuildingTypes eBuilding); // why it cannot be built

private:
	struct Trade
	{
		BuildingTypes eBuilding;
		BuildingClassTypes eWorkshop; // the building before it
		int iSpecialBuilding;
		std::vector<YieldTypes> aeGoods;
		std::vector<YieldTypes> aeRaw;
	};
	struct Work
	{
		int iWorkers;
		int iMasters;
		int iWorkshops;
		CvCity* pCity; // where most of them work
		CvUnit* pUnit; // a master if there is one
	};

	static bool isActive(const CvPlayer& kPlayer);
	static const std::vector<Trade>& getTrades();
	static bool isWorker(const CvUnit& kUnit, const Trade& kTrade, bool& bMaster);
	static bool hasWorkshop(const CvCity& kCity, const Trade& kTrade);
	static Work getWork(const CvPlayer& kPlayer, const Trade& kTrade);
	static int getSpread(const CvPlayer& kPlayer, BuildingTypes eBuilding); // other nations who have it
	static int getChance(const CvPlayer& kPlayer, const Trade& kTrade); // of 10000 each turn
	static CvWString getLikelihood(int iChance);
	static void start(CvPlayer& kPlayer);
	static void invent(CvPlayer& kPlayer, const Trade& kTrade);
};
