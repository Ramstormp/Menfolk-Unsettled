#include "CvGameCoreDLL.h"
#include "CvEuropeStock.h"
#include "CvEuropeStockData.h"
#include "CvContentLimit.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	const int NUM_CURVES = sizeof(aStockCurves) / sizeof(aStockCurves[0]);
	const int NUM_WARS = sizeof(aEuropeWars) / sizeof(aEuropeWars[0]);
	const int NUM_ARMY_YIELDS = sizeof(aszArmyYields) / sizeof(aszArmyYields[0]);
	const int MAX_RAW_PERCENT = 300; // so much more than usual the workshops can make if they have the raw materials

	struct Workshop
	{
		YieldTypes eProduced;
		std::vector<YieldTypes> aeConsumed;
		int iShare; // among those who make the same good
		int iCapacity; // in hundredths
	};

	bool isCargo(int iYield)
	{
		return iYield >= 0 && iYield < NUM_CARGO_YIELD_TYPES && CvContentLimit::isYieldAllowed(static_cast<YieldTypes>(iYield));
	}

	bool isArmyYield(YieldTypes eYield)
	{
		static int aiYields[NUM_ARMY_YIELDS];
		static bool bInit = false;
		if (!bInit)
		{
			for (int i = 0; i < NUM_ARMY_YIELDS; ++i)
			{
				aiYields[i] = GC.getInfoTypeForString(aszArmyYields[i], true);
			}
			bInit = true;
		}
		for (int i = 0; i < NUM_ARMY_YIELDS; ++i)
		{
			if (aiYields[i] == eYield)
			{
				return true;
			}
		}
		return false;
	}

	bool isWarOf(int iWar, CivilizationTypes eCivilization)
	{
		static int aiCivilizations[NUM_WARS];
		static bool bInit = false;
		if (!bInit)
		{
			for (int i = 0; i < NUM_WARS; ++i)
			{
				aiCivilizations[i] = aEuropeWars[i].szCivilization == NULL ? NO_CIVILIZATION : GC.getInfoTypeForString(aEuropeWars[i].szCivilization, true);
			}
			bInit = true;
		}
		return aEuropeWars[iWar].szCivilization == NULL || (eCivilization != NO_CIVILIZATION && aiCivilizations[iWar] == eCivilization);
	}

	// the hundredths are the chance of one more
	int roundRandom(int iHundredths)
	{
		return iHundredths <= 0 ? 0 : (iHundredths + GC.getGameINLINE().getSorenRandNum(100, "Europe stock")) / 100;
	}

	// what the professions can make of goods
	void getWorkshops(std::vector<Workshop>& aWorkshops)
	{
		static const int ePemmican = GC.getInfoTypeForString("PROFESSION_PEMMICAN_MAKER", true); // nobody in Europe
		for (int iProfession = 0; iProfession < GC.getNumProfessionInfos(); ++iProfession)
		{
			const CvProfessionInfo& kProfession = GC.getProfessionInfo(static_cast<ProfessionTypes>(iProfession));
			if (iProfession == ePemmican || kProfession.getNumYieldsProduced() == 0 || !isCargo(kProfession.getYieldsProduced(0)))
			{
				continue;
			}
			Workshop kWorkshop;
			kWorkshop.eProduced = static_cast<YieldTypes>(kProfession.getYieldsProduced(0));
			kWorkshop.iShare = 0;
			kWorkshop.iCapacity = 0;
			bool bPossible = true;
			for (int i = 0; i < kProfession.getNumYieldsConsumed(); ++i)
			{
				const int iConsumed = kProfession.getYieldsConsumed(i);
				if (iConsumed == NO_YIELD)
				{
					continue;
				}
				if (!isCargo(iConsumed))
				{
					bPossible = false;
					break;
				}
				bool bKept = false; // the cow gives milk and is still there
				for (int j = 0; j < kProfession.getNumYieldsProduced(); ++j)
				{
					bKept = bKept || kProfession.getYieldsProduced(j) == iConsumed;
				}
				if (!bKept)
				{
					kWorkshop.aeConsumed.push_back(static_cast<YieldTypes>(iConsumed));
				}
			}
			if (bPossible && !kWorkshop.aeConsumed.empty())
			{
				aWorkshops.push_back(kWorkshop);
			}
		}
	}
}

int CvEuropeStock::getUsualStock100(YieldTypes eYield, int iYear)
{
	static int aiCurves[NUM_YIELD_TYPES];
	static bool bInit = false;
	if (!bInit)
	{
		for (int i = 0; i < NUM_YIELD_TYPES; ++i)
		{
			aiCurves[i] = -1;
		}
		for (int i = 0; i < NUM_CURVES; ++i)
		{
			const int iYield = GC.getInfoTypeForString(aStockCurves[i].szYield, true);
			if (iYield >= 0 && iYield < NUM_YIELD_TYPES)
			{
				aiCurves[iYield] = i;
			}
		}
		bInit = true;
	}

	int iPercent = 100;
	if (aiCurves[eYield] != -1)
	{
		const int* aiPercent = aStockCurves[aiCurves[eYield]].aiPercent;
		if (iYear <= aiStockYears[0])
		{
			iPercent = aiPercent[0];
		}
		else
		{
			iPercent = aiPercent[NUM_STOCK_YEARS - 1];
			for (int i = 1; i < NUM_STOCK_YEARS; ++i)
			{
				if (iYear < aiStockYears[i])
				{
					iPercent = aiPercent[i - 1] + (aiPercent[i] - aiPercent[i - 1]) * (iYear - aiStockYears[i - 1]) / (aiStockYears[i] - aiStockYears[i - 1]);
					break;
				}
			}
		}
	}
	return std::max(0, GC.getYieldInfo(eYield).getEuropeStock()) * iPercent;
}

int CvEuropeStock::getUsualStock(YieldTypes eYield, int iYear)
{
	return isCargo(eYield) ? getUsualStock100(eYield, iYear) / 100 : 0;
}

void CvEuropeStock::getWar(CivilizationTypes eCivilization, int iYear, int& iProduction, int& iArmies)
{
	iProduction = 100;
	iArmies = 100;
	for (int i = 0; i < NUM_WARS; ++i)
	{
		if (iYear >= aEuropeWars[i].iFirstYear && iYear <= aEuropeWars[i].iLastYear && isWarOf(i, eCivilization))
		{
			iProduction = std::min(iProduction, aEuropeWars[i].iProduction);
			iArmies = std::max(iArmies, aEuropeWars[i].iArmies);
		}
	}
}

void CvEuropeStock::doMessages(const CvPlayer& kKing, int iLastYear, int iYear)
{
	if (GC.getGameINLINE().isOption(GAMEOPTION_HISTORICAL_WARS))
	{
		return; // (CvWarNPeace tells more about them)
	}
	for (int i = 0; i < NUM_WARS; ++i)
	{
		const EuropeWar& kWar = aEuropeWars[i];
		const bool bBegins = iLastYear < kWar.iFirstYear && iYear >= kWar.iFirstYear && iYear <= kWar.iLastYear;
		const bool bEnds = iLastYear >= kWar.iFirstYear && iLastYear <= kWar.iLastYear && iYear > kWar.iLastYear;
		if ((!bBegins && !bEnds) || !isWarOf(i, kKing.getCivilizationType()))
		{
			continue;
		}
		for (PlayerTypes ePlayer = FIRST_PLAYER; ePlayer < NUM_PLAYER_TYPES; ++ePlayer)
		{
			const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
			if (kPlayer.isAlive() && kPlayer.isHuman() && kPlayer.getParent() == kKing.getID())
			{
				const CvWString szName = gDLL->getText(kWar.szName);
				const CvWString szText = gDLL->getText(bBegins ? "TXT_KEY_MENFOLK_WAR_BEGINS" : "TXT_KEY_MENFOLK_WAR_ENDS", szName.GetCString());
				gDLL->UI().addPlayerMessage(ePlayer, false, GC.getEVENT_MESSAGE_TIME(), szText, "AS2D_POSITIVE_DINK", MESSAGE_TYPE_INFO);
			}
		}
	}
}

// the stock in percent of the usual one, 100 for goods which Europe usually does not have
int CvEuropeStock::getStockPercent(const CvPlayer& kKing, YieldTypes eYield)
{
	const int iUsual = getUsualStock(eYield, GC.getGameINLINE().getGameTurnYear());
	if (iUsual <= 0)
	{
		return 100;
	}
	// (the 10: a few more or less of a rare good are no reason for another price)
	return (std::min(1000000, std::max(0, kKing.getEuropeWarehouseStock(eYield))) + 10) * 100 / (iUsual + 10);
}

int CvEuropeStock::getPriceChange(const CvPlayer& kKing, YieldTypes eYield)
{
	const int iPercent = getStockPercent(kKing, eYield);
	if (iPercent < 100)
	{
		return (100 - iPercent) * GC.getDefineINT("MENFOLK_PRICE_SCARCE_PERCENT") / 100;
	}
	return -(std::min(iPercent, 300) - 100) * GC.getDefineINT("MENFOLK_PRICE_PLENTY_PERCENT") / 200;
}

void CvEuropeStock::appendYieldHelp(CvWStringBuffer& szBuffer, const CvPlayer& kKing, YieldTypes eYield)
{
	const int iUsual = getUsualStock(eYield, GC.getGameINLINE().getGameTurnYear());
	if (!kKing.isEurope() || iUsual <= 0)
	{
		return;
	}
	const int iPercent = getStockPercent(kKing, eYield);
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText(iPercent < 70 ? "TXT_KEY_MENFOLK_STOCK_SCARCE" : iPercent > 150 ? "TXT_KEY_MENFOLK_STOCK_PLENTY" : "TXT_KEY_MENFOLK_STOCK_USUAL",
		std::max(0, kKing.getEuropeWarehouseStock(eYield)), iUsual));
}

void CvEuropeStock::doTurn(CvPlayer& kKing)
{
	CvGame& kGame = GC.getGameINLINE();
	const int iYear = kGame.getGameTurnYear();
	doMessages(kKing, kGame.getTurnYear(std::max(0, kGame.getGameTurn() - 1)), iYear);

	int iWarProduction = 100;
	int iWarArmies = 100;
	getWar(kKing.getCivilizationType(), iYear, iWarProduction, iWarArmies);

	// of 10000: a slower game has more turns and more goods
	const int iUse = std::max(1, GC.getDefineINT("MENFOLK_EUROPE_USE_PER_MILLE") * 1000 / std::max(1, GC.getGameSpeedInfo(kGame.getGameSpeedType()).getGrowthPercent()));

	std::vector<Workshop> aWorkshops;
	getWorkshops(aWorkshops);
	const int iNumWorkshops = aWorkshops.size();

	// all in hundredths
	std::vector<int> aiUsual(NUM_CARGO_YIELD_TYPES, 0);
	std::vector<int> aiStock(NUM_CARGO_YIELD_TYPES, 0);
	std::vector<int> aiShares(NUM_CARGO_YIELD_TYPES, 0);
	std::vector<int> aiMakers(NUM_CARGO_YIELD_TYPES, 0);
	for (int i = 0; i < NUM_CARGO_YIELD_TYPES; ++i)
	{
		if (isCargo(i))
		{
			aiUsual[i] = getUsualStock100(static_cast<YieldTypes>(i), iYear);
			aiStock[i] = std::max(0, kKing.getEuropeWarehouseStock(static_cast<YieldTypes>(i)));
		}
	}
	for (int i = 0; i < iNumWorkshops; ++i)
	{
		Workshop& kWorkshop = aWorkshops[i];
		kWorkshop.iShare = MAX_INT;
		for (size_t j = 0; j < kWorkshop.aeConsumed.size(); ++j)
		{
			kWorkshop.iShare = std::min(kWorkshop.iShare, aiUsual[kWorkshop.aeConsumed[j]] / 100);
		}
		aiShares[kWorkshop.eProduced] += kWorkshop.iShare;
		++aiMakers[kWorkshop.eProduced];
	}

	// what is needed of each good in a usual year: for the people, and for the workshops which make other goods of it
	std::vector<int> aiPeople(NUM_CARGO_YIELD_TYPES, 0);
	for (int i = 0; i < NUM_CARGO_YIELD_TYPES; ++i)
	{
		aiPeople[i] = aiUsual[i] / 100 * iUse / 100;
	}
	std::vector<int> aiNeeded(aiPeople);
	for (int iPass = 0; iPass < 6; ++iPass) // from the clothes back to the wool
	{
		std::vector<int> aiNew(aiPeople);
		for (int i = 0; i < iNumWorkshops; ++i)
		{
			Workshop& kWorkshop = aWorkshops[i];
			const int iNeeded = aiNeeded[kWorkshop.eProduced];
			const int iShares = aiShares[kWorkshop.eProduced];
			kWorkshop.iCapacity = iShares > 0 ? static_cast<int>(static_cast<float>(iNeeded) * kWorkshop.iShare / iShares) : iNeeded / aiMakers[kWorkshop.eProduced];
			for (size_t j = 0; j < kWorkshop.aeConsumed.size(); ++j)
			{
				aiNew[kWorkshop.aeConsumed[j]] += kWorkshop.iCapacity;
			}
		}
		aiNeeded = aiNew;
	}

	// the workshops, each turn another one is the first
	const int iFirst = iNumWorkshops > 0 ? kGame.getSorenRandNum(iNumWorkshops, "Europe stock") : 0;
	for (int i = 0; i < iNumWorkshops; ++i)
	{
		const Workshop& kWorkshop = aWorkshops[(i + iFirst) % iNumWorkshops];
		int iRawPercent = MAX_RAW_PERCENT;
		int iPossible = MAX_INT;
		for (size_t j = 0; j < kWorkshop.aeConsumed.size(); ++j)
		{
			const YieldTypes eConsumed = kWorkshop.aeConsumed[j];
			const int iUsual = std::max(10, aiUsual[eConsumed] / 100);
			iRawPercent = std::min(iRawPercent, aiStock[eConsumed] * 100 / iUsual);
			iPossible = std::min(iPossible, aiStock[eConsumed]);
		}
		const int iWar = isArmyYield(kWorkshop.eProduced) ? 100 : iWarProduction;
		const int iMade = std::min(iPossible, roundRandom(kWorkshop.iCapacity * iWar / 100 * iRawPercent / 100));
		for (size_t j = 0; j < kWorkshop.aeConsumed.size(); ++j)
		{
			aiStock[kWorkshop.aeConsumed[j]] -= iMade;
		}
		aiStock[kWorkshop.eProduced] += iMade;
	}

	// the raw materials, and what is used up
	for (int i = 0; i < NUM_CARGO_YIELD_TYPES; ++i)
	{
		if (!isCargo(i))
		{
			continue;
		}
		const YieldTypes eYield = static_cast<YieldTypes>(i);
		if (aiMakers[i] == 0)
		{
			aiStock[i] += roundRandom(aiNeeded[i] * iWarProduction / 100);
		}
		int iUsed = aiStock[i] * iUse / 100 * (60 + kGame.getSorenRandNum(81, "Europe stock")) / 100;
		if (isArmyYield(eYield))
		{
			iUsed = iUsed * iWarArmies / 100;
		}
		aiStock[i] -= std::min(aiStock[i], roundRandom(iUsed));
		aiStock[i] = std::min(aiStock[i], std::max(GC.getYieldInfo(eYield).getEuropeStockCap(), kKing.getEuropeWarehouseStock(eYield)));
		kKing.changeEuropeWarehouseStock(eYield, aiStock[i] - kKing.getEuropeWarehouseStock(eYield));
	}
}
