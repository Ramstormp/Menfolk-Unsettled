#pragma once

// Menfolk: two more things that change the health of a colony. All of it is shown in the help of the health in the city screen.
// - A varied diet: every kind of food and drink (fruit, dairy, meat, bread, drinks, seasoning) of which enough is in the warehouse counts.
//   Two kinds give 1 health each turn, four give 2, six give 3. Nothing is used up.
// - Swamp fever: breaks out now and then in colonies of human players that have marsh or swamp around them, more often the more there is of it and
//   seldom where the diet is varied. It costs health each turn, ends sooner where a healer works, and at once when a doctor treats the colony.
class CvTownHealth
{
public:
	static int getDiet(const CvCity& kCity); // health each turn
	static int getFeverLoss(const CvCity& kCity); // health each turn
	static bool hasFever(const CvCity& kCity);
	static void endFever(CvCity& kCity);
	static void doTurn(CvCity& kCity);

	static void appendHealthHelp(CvWStringBuffer& szBuffer, const CvCity& kCity);
	static void appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity); // on the map

private:
	static int getStockNeeded(const CvCity& kCity);
	static int getKinds(const CvCity& kCity, CvWString* pszHave, CvWString* pszMissing);
	static int getSwamps(const CvCity& kCity);
	static int getFeverChance(const CvCity& kCity); // in 1/1000 each turn
	static bool isHealerAtWork(const CvCity& kCity);
};
