#pragma once

// Menfolk: what the colonies of the other nations offer to a human player. Every colony has a count of what it sells and buys in Europe
// (the numbers fade with the years). Now and then a colony of the AI
// - sells a limited amount of a good of which it ships a lot home, for less than Europe pays
// - or wants a limited amount of a good which it often buys or which its people miss, for more than Europe pays
// The player sails to the town and trades with the usual trade window. The AI does not have to keep the goods: what is missing in the town is added
// when they are sold. As long as the offer stands, and some turns longer, the transports of the player may enter without open borders.
// The numbers are in GlobalDefinesAlt.xml (MENFOLK_COLONY_OFFER_...).
class CvColonyOffers
{
public:
	static void count(CvPlayer& kColony, YieldTypes eYield, int iSold); // sold in Europe, or bought there if it is negative
	static void doTurn(PlayerTypes eColony);

	static bool isInvited(PlayerTypes eVisitor, PlayerTypes eColony);
	static int getAmount(PlayerTypes eColony, PlayerTypes eVisitor, YieldTypes eYield, bool bColonySells); // what is left of the offer
	static int getGold(PlayerTypes eColony, PlayerTypes eVisitor); // which the colony wants to spend for it
	static int getTradeValue(PlayerTypes eSeller, PlayerTypes eBuyer, PlayerTypes eColony, YieldTypes eYield, int iAmount, int iUsualValue);
	static void beforeDeal(CvCity& kCity, PlayerTypes eVisitor, YieldTypes eYield, int iAmount);
	static void onDeal(const CvCity& kCity, PlayerTypes eSeller, PlayerTypes eBuyer, YieldTypes eYield, int iAmount);

	static void appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity);
	static void appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield);

private:
	enum OfferData // (saved: new ones at the end)
	{
		OFFER_VISITOR,
		OFFER_SELLS,
		OFFER_YIELD,
		OFFER_AMOUNT, // 0: over, but the visitor may still leave
		OFFER_PRICE, // of one, in hundredths
		OFFER_LAST_TURN,
		OFFER_CITY,
		NUM_OFFER_DATA
	};

	static bool hasOffer(const CvPlayer& kColony);
	static void makeOffer(CvPlayerAI& kColony);
	static void message(const CvPlayer& kColony, const char* szKey);
	static CvWString getText(const CvPlayer& kColony, const char* szKey);
	static CvCity* findTown(const CvPlayer& kColony, const CvPlayer& kVisitor, int& iDistance);
};
