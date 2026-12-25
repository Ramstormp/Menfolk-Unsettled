#pragma once

// Menfolk: the goods in the warehouses of Europe. Each turn
// - raw materials come in: from the fields, forests and mines of Europe and from its trade with the rest of the world
// - workshops make goods of them, with the recipes of our professions. They work as much as they have raw materials: much tobacco sold in Europe
//   means more cigars there, and without ore there are no muskets
// - people use up a part of everything (MENFOLK_EUROPE_USE_PER_MILLE of the stock)
// How much Europe usually has of a good is its iEuropeStock and changes with the years. In a war less is produced, and the armies take weapons,
// horses and provisions. The years and the wars are in CvEuropeStockData.h

class CvEuropeStock
{
public:
	static int getUsualStock(YieldTypes eYield, int iYear);
	static void doTurn(CvPlayer& kKing);
	static int getPriceChange(const CvPlayer& kKing, YieldTypes eYield); // in percent: scarce goods cost more, plentiful ones less
	static void appendYieldHelp(CvWStringBuffer& szBuffer, const CvPlayer& kKing, YieldTypes eYield);

private:
	static int getStockPercent(const CvPlayer& kKing, YieldTypes eYield);
	static int getUsualStock100(YieldTypes eYield, int iYear);
	static void getWar(CivilizationTypes eCivilization, int iYear, int& iProduction, int& iArmies);
	static void doMessages(const CvPlayer& kKing, int iLastYear, int iYear);
};
