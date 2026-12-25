#pragma once

// Menfolk: buried treasures.
// - A treasure can be buried on land. It becomes worth more every turn, and only a buccaneer whose nation knows the place can dig it up.
// - Once in a while a treasure map shows the place to one more nation, rivals included. Pirates also bury some of their own.
// The list is kept in CvGame: for each treasure plot, gold, turn and the nations who know it.
class CvBuriedTreasure
{
public:
	static bool canBury(const CvUnit& kUnit, bool bTestVisible);
	static void bury(CvUnit& kUnit);
	static bool canDig(const CvUnit& kUnit, bool bTestVisible);
	static void dig(CvUnit& kUnit);

	static void doTurn(); // the pirates and the maps
	static bool doAI(CvUnitAI& kUnit); // returns true if it had something to do

	static void appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, CommandTypes eCommand);
	static void appendPlotHelp(CvWStringBuffer& szBuffer, const CvPlot& kPlot, PlayerTypes ePlayer);

private:
	enum
	{
		DATA_PLOT,
		DATA_GOLD,
		DATA_TURN,
		DATA_KNOWN, // player + 1
		NUM_KNOWN = 3,
		NUM_DATA = DATA_KNOWN + NUM_KNOWN
	};
	static int find(const CvPlot& kPlot, PlayerTypes ePlayer); // index of the first number of a treasure the player knows of, or -1
	static int getValue(int iIndex);
	static int getGrowth(int iIndex);
	static void add(const CvPlot& kPlot, int iGold, PlayerTypes ePlayer);
	static void reveal(int iIndex, PlayerTypes ePlayer);
	static void mark(const CvPlot& kPlot, PlayerTypes ePlayer, bool bAdd);
};
