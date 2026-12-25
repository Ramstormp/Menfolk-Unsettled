#include "CvGameCoreDLL.h"
#include "CvColonyOffers.h"
#include "CvContentLimit.h"
#include "CvCity.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	const int KEEP_PERCENT = 98; // of the counts each turn
	const int MIN_SOLD = 60;
	const int MIN_BOUGHT = 30;
	const int MIN_AMOUNT = 10;
	const int MAX_AMOUNT = 100;
	const int MAX_WEIGHT = 400;
	const int MAX_EUROPE_VALUE = 1000; // of what a colony sells at once
	const int LEAVE_TURNS = 10; // to sail home after the offer
	const int REMIND_TURNS = 5;

	bool isArms(YieldTypes eYield)
	{
		return eYield == YIELD_BLADES || eYield == YIELD_MUSKETS || eYield == YIELD_CANNONS || eYield == YIELD_BLACK_POWDER || eYield == YIELD_HORSES;
	}

	YieldTypes choose(const std::vector< std::pair<int, YieldTypes> >& aGoods)
	{
		int iTotal = 0;
		for (size_t i = 0; i < aGoods.size(); ++i)
		{
			iTotal += aGoods[i].first;
		}
		int iRand = iTotal > 0 ? GC.getGameINLINE().getSorenRandNum(iTotal, "Colony offer good") : 0;
		for (size_t i = 0; i < aGoods.size(); ++i)
		{
			iRand -= aGoods[i].first;
			if (iRand < 0)
			{
				return aGoods[i].second;
			}
		}
		return NO_YIELD;
	}
}

void CvColonyOffers::count(CvPlayer& kColony, YieldTypes eYield, int iSold)
{
	if (iSold > 0)
	{
		kColony.m_em_iColonySold.add(eYield, iSold);
	}
	else if (iSold < 0)
	{
		kColony.m_em_iColonyBought.add(eYield, -iSold);
	}
}

bool CvColonyOffers::hasOffer(const CvPlayer& kColony)
{
	return kColony.m_aiColonyOffer.size() == NUM_OFFER_DATA && kColony.m_aiColonyOffer[OFFER_AMOUNT] > 0;
}

void CvColonyOffers::doTurn(PlayerTypes eColony)
{
	CvPlayerAI& kColony = GET_PLAYER(eColony);
	if (!kColony.isAlive() || !kColony.is(CIV_CATEGORY_COLONIAL))
	{
		return;
	}

	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_CARGO_YIELD_TYPES; ++eYield)
	{
		const int iSold = kColony.m_em_iColonySold.get(eYield);
		const int iBought = kColony.m_em_iColonyBought.get(eYield);
		if (iSold > 0)
		{
			kColony.m_em_iColonySold.set(eYield, iSold * KEEP_PERCENT / 100);
		}
		if (iBought > 0)
		{
			kColony.m_em_iColonyBought.set(eYield, iBought * KEEP_PERCENT / 100);
		}
	}

	if (kColony.isHuman())
	{
		kColony.m_aiColonyOffer.clear();
		return;
	}

	std::vector<int>& aiOffer = kColony.m_aiColonyOffer;
	if (aiOffer.size() != NUM_OFFER_DATA)
	{
		aiOffer.clear();
		const int iSpeed = std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent());
		if (GC.getGameINLINE().getSorenRandNum(100 * iSpeed, "Colony offer") < GC.getDefineINT("MENFOLK_COLONY_OFFER_CHANCE") * 100)
		{
			makeOffer(kColony);
		}
		return;
	}

	const CvPlayer& kVisitor = GET_PLAYER(static_cast<PlayerTypes>(aiOffer[OFFER_VISITOR]));
	const int iTurnsLeft = aiOffer[OFFER_LAST_TURN] - GC.getGameINLINE().getGameTurn();
	if (!kVisitor.isAlive() || !kVisitor.isHuman() || atWar(kColony.getTeam(), kVisitor.getTeam()) || iTurnsLeft < -LEAVE_TURNS)
	{
		aiOffer.clear();
	}
	else if (hasOffer(kColony))
	{
		const CvCity* const pCity = kColony.getCity(aiOffer[OFFER_CITY]);
		if (pCity == NULL)
		{
			aiOffer[OFFER_AMOUNT] = 0;
		}
		else if (iTurnsLeft < 0)
		{
			message(kColony, aiOffer[OFFER_SELLS] ? "TXT_KEY_MENFOLK_OFFER_SELLS_OVER" : "TXT_KEY_MENFOLK_OFFER_BUYS_OVER");
			aiOffer[OFFER_AMOUNT] = 0;
		}
		else if (iTurnsLeft == REMIND_TURNS)
		{
			message(kColony, aiOffer[OFFER_SELLS] ? "TXT_KEY_MENFOLK_OFFER_SELLS" : "TXT_KEY_MENFOLK_OFFER_BUYS");
		}
	}
}

// the harbour which the visitor knows and which is closest to one of his colonies
CvCity* CvColonyOffers::findTown(const CvPlayer& kColony, const CvPlayer& kVisitor, int& iDistance)
{
	CvCity* pBest = NULL;
	iDistance = MAX_INT;
	int iLoop;
	for (CvCity* pCity = kColony.firstCity(&iLoop); pCity != NULL; pCity = kColony.nextCity(&iLoop))
	{
		if (pCity->getPopulation() <= 0 || !pCity->isCoastal(GC.getMIN_WATER_SIZE_FOR_OCEAN()) || !pCity->plot()->isRevealed(kVisitor.getTeam(), false))
		{
			continue;
		}
		int iLoopHome;
		for (CvCity* pHome = kVisitor.firstCity(&iLoopHome); pHome != NULL; pHome = kVisitor.nextCity(&iLoopHome))
		{
			const int iLoopDistance = plotDistance(pCity->getX_INLINE(), pCity->getY_INLINE(), pHome->getX_INLINE(), pHome->getY_INLINE());
			if (iLoopDistance < iDistance && pHome->isCoastal(GC.getMIN_WATER_SIZE_FOR_OCEAN()))
			{
				iDistance = iLoopDistance;
				pBest = pCity;
			}
		}
	}
	return pBest;
}

void CvColonyOffers::makeOffer(CvPlayerAI& kColony)
{
	CvGame& kGame = GC.getGameINLINE();
	if (kColony.getParent() == NO_PLAYER || !kColony.canTradeWithEurope())
	{
		return;
	}

	std::vector<PlayerTypes> aeVisitors;
	for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
	{
		const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
		if (kPlayer.isAlive() && kPlayer.isHuman() && kPlayer.is(CIV_CATEGORY_COLONIAL) && kPlayer.getParent() != NO_PLAYER && kPlayer.getTeam() != kColony.getTeam()
			&& GET_TEAM(kColony.getTeam()).isHasMet(kPlayer.getTeam()) && !atWar(kColony.getTeam(), kPlayer.getTeam())
			&& kColony.AI_getAttitude(ePlayer) >= ATTITUDE_CAUTIOUS)
		{
			aeVisitors.push_back(ePlayer);
		}
	}
	if (aeVisitors.empty())
	{
		return;
	}
	const PlayerTypes eVisitor = aeVisitors[kGame.getSorenRandNum(aeVisitors.size(), "Colony offer player")];
	const CvPlayer& kVisitor = GET_PLAYER(eVisitor);
	const CvPlayer& kKing = GET_PLAYER(kVisitor.getParent());

	int iDistance;
	const CvCity* const pTown = findTown(kColony, kVisitor, iDistance);
	if (pTown == NULL)
	{
		return;
	}

	// what the people of the colony ask for
	std::vector<int> aiDemand(NUM_CARGO_YIELD_TYPES, 0);
	int iLoop;
	for (CvCity* pCity = kColony.firstCity(&iLoop); pCity != NULL; pCity = kColony.nextCity(&iLoop))
	{
		YieldCargoArray<int> aiCityDemand;
		pCity->getYieldDemands(aiCityDemand);
		for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_CARGO_YIELD_TYPES; ++eYield)
		{
			aiDemand[eYield] += aiCityDemand.get(eYield);
		}
	}

	std::vector< std::pair<int, YieldTypes> > aSells;
	std::vector< std::pair<int, YieldTypes> > aBuys;
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_CARGO_YIELD_TYPES; ++eYield)
	{
		if (!GC.getYieldInfo(eYield).isCargo() || !CvContentLimit::isYieldAllowed(eYield) || kKing.getYieldBuyPrice(eYield) < 2)
		{
			continue;
		}
		const int iSold = kColony.m_em_iColonySold.get(eYield);
		const int iBought = kColony.m_em_iColonyBought.get(eYield);
		if (iSold >= MIN_SOLD && iSold > 2 * iBought)
		{
			if (!isArms(eYield))
			{
				aSells.push_back(std::make_pair(std::min(iSold, MAX_WEIGHT), eYield));
			}
		}
		else if (iBought >= MIN_BOUGHT && iBought > 2 * iSold)
		{
			aBuys.push_back(std::make_pair(std::min(2 * iBought, MAX_WEIGHT), eYield));
		}
		else if (iSold == 0 && aiDemand[eYield] > 0)
		{
			aBuys.push_back(std::make_pair(std::min(30 + 10 * aiDemand[eYield], 100), eYield));
		}
	}

	const bool bSells = aBuys.empty() || (!aSells.empty() && kGame.getSorenRandNum(2, "Colony offer sells") == 0);
	const YieldTypes eYield = choose(bSells ? aSells : aBuys);
	if (eYield == NO_YIELD)
	{
		return;
	}

	const int iEuropePrice = kKing.getYieldBuyPrice(eYield);
	int iPercent;
	int iAmount;
	if (bSells)
	{
		iPercent = GC.getDefineINT("MENFOLK_COLONY_OFFER_SELL_PERCENT") - 5 + kGame.getSorenRandNum(11, "Colony offer price");
		iAmount = std::min(kColony.m_em_iColonySold.get(eYield) / 3, MAX_EUROPE_VALUE / iEuropePrice);
	}
	else
	{
		iPercent = GC.getDefineINT("MENFOLK_COLONY_OFFER_BUY_PERCENT") - 10 + kGame.getSorenRandNum(21, "Colony offer price");
		iAmount = std::max(kColony.m_em_iColonyBought.get(eYield) / 2, 10 * aiDemand[eYield]);
	}
	const int iPrice = std::max(100, iEuropePrice * iPercent);
	iAmount = std::min(std::max(iAmount, 2 * MIN_AMOUNT), MAX_AMOUNT);
	if (!bSells)
	{
		iAmount = std::min(iAmount, kColony.getGold() / 3 * 100 / iPrice); // what it can pay
	}
	iAmount -= iAmount % 10;
	if (iAmount < MIN_AMOUNT)
	{
		return;
	}

	std::vector<int> aiOffer(NUM_OFFER_DATA, 0);
	aiOffer[OFFER_VISITOR] = eVisitor;
	aiOffer[OFFER_SELLS] = bSells ? 1 : 0;
	aiOffer[OFFER_YIELD] = eYield;
	aiOffer[OFFER_AMOUNT] = iAmount;
	aiOffer[OFFER_PRICE] = iPrice;
	aiOffer[OFFER_LAST_TURN] = kGame.getGameTurn() + GC.getDefineINT("MENFOLK_COLONY_OFFER_TURNS") + std::min(iDistance / 3, 15);
	aiOffer[OFFER_CITY] = pTown->getID();
	kColony.m_aiColonyOffer = aiOffer;

	message(kColony, bSells ? "TXT_KEY_MENFOLK_OFFER_SELLS" : "TXT_KEY_MENFOLK_OFFER_BUYS");
}

CvWString CvColonyOffers::getText(const CvPlayer& kColony, const char* szKey)
{
	const std::vector<int>& aiOffer = kColony.m_aiColonyOffer;
	const YieldTypes eYield = static_cast<YieldTypes>(aiOffer[OFFER_YIELD]);
	const CvPlayer& kVisitor = GET_PLAYER(static_cast<PlayerTypes>(aiOffer[OFFER_VISITOR]));
	const CvCity* const pCity = kColony.getCity(aiOffer[OFFER_CITY]);
	if (pCity == NULL || kVisitor.getParent() == NO_PLAYER)
	{
		return CvWString();
	}
	const int iAmount = aiOffer[OFFER_AMOUNT];
	return gDLL->getText(szKey, kColony.getCivilizationShortDescriptionKey(), GC.getYieldInfo(eYield).getTextKeyWide(), pCity->getNameKey(),
		std::max(0, aiOffer[OFFER_LAST_TURN] - GC.getGameINLINE().getGameTurn()), iAmount, iAmount * aiOffer[OFFER_PRICE] / 100,
		iAmount * GET_PLAYER(kVisitor.getParent()).getYieldBuyPrice(eYield));
}

void CvColonyOffers::message(const CvPlayer& kColony, const char* szKey)
{
	const std::vector<int>& aiOffer = kColony.m_aiColonyOffer;
	const CvCity* const pCity = kColony.getCity(aiOffer[OFFER_CITY]);
	const CvWString szText = getText(kColony, szKey);
	if (pCity != NULL && !szText.empty())
	{
		gDLL->UI().addPlayerMessage(static_cast<PlayerTypes>(aiOffer[OFFER_VISITOR]), false, GC.getEVENT_MESSAGE_TIME(), szText, pCity->coord(), "AS2D_POSITIVE_DINK",
			MESSAGE_TYPE_MINOR_EVENT, GC.getYieldInfo(static_cast<YieldTypes>(aiOffer[OFFER_YIELD])).getButton(), COLOR_WHITE, true, true);
	}
}

bool CvColonyOffers::isInvited(PlayerTypes eVisitor, PlayerTypes eColony)
{
	const std::vector<int>& aiOffer = GET_PLAYER(eColony).m_aiColonyOffer;
	return aiOffer.size() == NUM_OFFER_DATA && aiOffer[OFFER_VISITOR] == eVisitor;
}

int CvColonyOffers::getAmount(PlayerTypes eColony, PlayerTypes eVisitor, YieldTypes eYield, bool bColonySells)
{
	const CvPlayer& kColony = GET_PLAYER(eColony);
	if (!hasOffer(kColony) || !isInvited(eVisitor, eColony))
	{
		return 0;
	}
	const std::vector<int>& aiOffer = kColony.m_aiColonyOffer;
	return aiOffer[OFFER_YIELD] == eYield && (aiOffer[OFFER_SELLS] != 0) == bColonySells ? aiOffer[OFFER_AMOUNT] : 0;
}

int CvColonyOffers::getGold(PlayerTypes eColony, PlayerTypes eVisitor)
{
	const CvPlayer& kColony = GET_PLAYER(eColony);
	if (!hasOffer(kColony) || !isInvited(eVisitor, eColony) || kColony.m_aiColonyOffer[OFFER_SELLS])
	{
		return 0;
	}
	return std::min(kColony.getGold(), kColony.m_aiColonyOffer[OFFER_AMOUNT] * kColony.m_aiColonyOffer[OFFER_PRICE] / 100);
}

// the amount of the offer for its price, more than that for the usual one
int CvColonyOffers::getTradeValue(PlayerTypes eSeller, PlayerTypes eBuyer, PlayerTypes eColony, YieldTypes eYield, int iAmount, int iUsualValue)
{
	const bool bColonySells = (eSeller == eColony);
	const std::vector<int>& aiOffer = GET_PLAYER(eColony).m_aiColonyOffer;
	if (isInvited(bColonySells ? eBuyer : eSeller, eColony) && aiOffer[OFFER_YIELD] == eYield && (aiOffer[OFFER_SELLS] != 0) != bColonySells)
	{
		// no selling back what it sold cheaply, and no buying of what it wants to sell it back for more
		const int iOfferValue = iAmount * aiOffer[OFFER_PRICE] / 100;
		return bColonySells ? std::max(iUsualValue, iOfferValue * 110 / 100) : std::min(iUsualValue, iOfferValue * 80 / 100);
	}
	const int iOffered = std::min(iAmount, getAmount(eColony, bColonySells ? eBuyer : eSeller, eYield, bColonySells));
	if (iOffered <= 0)
	{
		return iUsualValue;
	}
	return (iOffered * GET_PLAYER(eColony).m_aiColonyOffer[OFFER_PRICE] + 50) / 100 + iUsualValue * (iAmount - iOffered) / iAmount;
}

void CvColonyOffers::beforeDeal(CvCity& kCity, PlayerTypes eVisitor, YieldTypes eYield, int iAmount)
{
	const int iMissing = std::min(iAmount, getAmount(kCity.getOwnerINLINE(), eVisitor, eYield, true)) - kCity.getYieldStored(eYield);
	if (iMissing > 0)
	{
		kCity.changeYieldStored(eYield, iMissing);
	}
}

void CvColonyOffers::onDeal(const CvCity& kCity, PlayerTypes eSeller, PlayerTypes eBuyer, YieldTypes eYield, int iAmount)
{
	const PlayerTypes eColony = kCity.getOwnerINLINE();
	const bool bColonySells = (eSeller == eColony);
	const int iLeft = getAmount(eColony, bColonySells ? eBuyer : eSeller, eYield, bColonySells);
	if (iLeft > 0)
	{
		GET_PLAYER(eColony).m_aiColonyOffer[OFFER_AMOUNT] = std::max(0, iLeft - iAmount);
	}
}

void CvColonyOffers::appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	const CvPlayer& kColony = GET_PLAYER(kCity.getOwnerINLINE());
	if (hasOffer(kColony) && kColony.m_aiColonyOffer[OFFER_CITY] == kCity.getID() && isInvited(GC.getGameINLINE().getActivePlayer(), kCity.getOwnerINLINE()))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(getText(kColony, kColony.m_aiColonyOffer[OFFER_SELLS] ? "TXT_KEY_MENFOLK_OFFER_SELLS_SHORT" : "TXT_KEY_MENFOLK_OFFER_BUYS_SHORT"));
	}
}

void CvColonyOffers::appendYieldHelp(CvWStringBuffer& szBuffer, YieldTypes eYield)
{
	const PlayerTypes eActive = GC.getGameINLINE().getActivePlayer();
	if (eActive == NO_PLAYER)
	{
		return;
	}
	for (PlayerTypes eColony = FIRST_PLAYER; eColony < NUM_PLAYER_TYPES; ++eColony)
	{
		const bool bSells = getAmount(eColony, eActive, eYield, true) > 0;
		if (bSells || getAmount(eColony, eActive, eYield, false) > 0)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(getText(GET_PLAYER(eColony), bSells ? "TXT_KEY_MENFOLK_OFFER_SELLS_SHORT" : "TXT_KEY_MENFOLK_OFFER_BUYS_SHORT"));
		}
	}
}
