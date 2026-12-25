#include "CvGameCoreDLL.h"
#include "CvTownHealth.h"
#include "CvContentLimit.h"
#include "CvPlayerAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	const int NUM_KINDS = 6;
	const int MAX_FOODS = 6;
	const YieldTypes KINDS[NUM_KINDS][MAX_FOODS] = {
		{ YIELD_FRUITS, YIELD_GRAPES, YIELD_OLIVES, NO_YIELD, NO_YIELD, NO_YIELD },
		{ YIELD_CHEESE, YIELD_MILK, NO_YIELD, NO_YIELD, NO_YIELD, NO_YIELD },
		{ YIELD_CATTLE, YIELD_SHEEP, YIELD_PIGS, YIELD_CHICKEN, YIELD_GEESE, YIELD_GOATS },
		{ YIELD_BAKERY_GOODS, NO_YIELD, NO_YIELD, NO_YIELD, NO_YIELD, NO_YIELD },
		{ YIELD_BEER, YIELD_WINE, YIELD_COFFEE, YIELD_YERBA_TEA, NO_YIELD, NO_YIELD },
		{ YIELD_SALT, YIELD_SPICES, YIELD_RED_PEPPER, NO_YIELD, NO_YIELD, NO_YIELD },
	};
	const int KINDS_PER_HEALTH = 2;
	const int MIN_STOCK = 10;
	const int STOCK_PER_COLONIST = 2;

	const int MAX_SWAMPS = 5; // more do not make it worse
	const int MIN_POPULATION = 4;
	const int DIET_HELPS = 25; // percent less often for each health of the diet
	const int HEALER_TURNS = 2; // it passes twice as fast

	int getSpeedPercent()
	{
		return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent());
	}

	int scaleTurns(int iTurns)
	{
		return std::max(1, iTurns * getSpeedPercent() / 100);
	}

	bool isSwamp(const CvPlot& kPlot)
	{
		if (kPlot.isWater())
		{
			return false;
		}
		const TerrainTypes eTerrain = kPlot.getTerrainType();
		const FeatureTypes eFeature = kPlot.getFeatureType();
		static const FeatureTypes eSwamp = static_cast<FeatureTypes>(GC.getInfoTypeForString("FEATURE_SWAMP"));
		static const FeatureTypes eBog = static_cast<FeatureTypes>(GC.getInfoTypeForString("FEATURE_BOG"));
		static const FeatureTypes eMangrove = static_cast<FeatureTypes>(GC.getInfoTypeForString("FEATURE_MANGROVE"));
		return eTerrain == TERRAIN_MARSH || eTerrain == TERRAIN_WETLAND
			|| (eFeature != NO_FEATURE && (eFeature == eSwamp || eFeature == eBog || eFeature == eMangrove));
	}

	void message(const CvCity& kCity, const CvWString& szText, bool bBad)
	{
		gDLL->UI().addPlayerMessage(kCity.getOwnerINLINE(), bBad, GC.getEVENT_MESSAGE_TIME(), szText, kCity.coord(), bBad ? "AS2D_DEAL_CANCELLED" : "AS2D_POSITIVE_DINK",
			bBad ? MESSAGE_TYPE_MAJOR_EVENT : MESSAGE_TYPE_MINOR_EVENT, GC.getYieldInfo(YIELD_HEALTH).getButton(), bBad ? COLOR_RED : COLOR_WHITE, true, true);
	}
}

// ---- diet ----

int CvTownHealth::getStockNeeded(const CvCity& kCity)
{
	return std::max(MIN_STOCK, kCity.getPopulation() * STOCK_PER_COLONIST);
}

int CvTownHealth::getKinds(const CvCity& kCity, CvWString* pszHave, CvWString* pszMissing)
{
	const int iNeeded = getStockNeeded(kCity);
	int iKinds = 0;
	for (int iKind = 0; iKind < NUM_KINDS; ++iKind)
	{
		int iStock = 0;
		YieldTypes eShown = NO_YIELD; // the one there is most of
		for (int i = 0; i < MAX_FOODS; ++i)
		{
			const YieldTypes eYield = KINDS[iKind][i];
			if (eYield == NO_YIELD || !CvContentLimit::isYieldAllowed(eYield))
			{
				continue;
			}
			if (eShown == NO_YIELD || kCity.getYieldStored(eYield) > kCity.getYieldStored(eShown))
			{
				eShown = eYield;
			}
			iStock += kCity.getYieldStored(eYield);
		}
		if (eShown == NO_YIELD)
		{
			continue; // does not exist in this game
		}
		const bool bEnough = iStock >= iNeeded;
		if (bEnough)
		{
			++iKinds;
		}
		CvWString* const pszList = bEnough ? pszHave : pszMissing;
		if (pszList != NULL)
		{
			*pszList += CvWString::format(L"%c", GC.getYieldInfo(eShown).getChar());
		}
	}
	return iKinds;
}

int CvTownHealth::getDiet(const CvCity& kCity)
{
	return kCity.isNative() ? 0 : getKinds(kCity, NULL, NULL) / KINDS_PER_HEALTH;
}

// ---- fever ----

bool CvTownHealth::hasFever(const CvCity& kCity)
{
	return kCity.getFever() > 0;
}

int CvTownHealth::getFeverLoss(const CvCity& kCity)
{
	return hasFever(kCity) ? GC.getDefineINT("MENFOLK_FEVER_HEALTH") : 0;
}

bool CvTownHealth::isHealerAtWork(const CvCity& kCity)
{
	return kCity.calculateNetYield(YIELD_HEALTH) > 0;
}

int CvTownHealth::getSwamps(const CvCity& kCity)
{
	int iSwamps = 0;
	FOREACH(CityPlot)
	{
		const CvPlot* pPlot = kCity.getCityIndexPlot(eLoopCityPlot);
		if (pPlot != NULL && isSwamp(*pPlot))
		{
			++iSwamps;
		}
	}
	return iSwamps;
}

int CvTownHealth::getFeverChance(const CvCity& kCity)
{
	if (!kCity.isHuman() || kCity.getPopulation() < MIN_POPULATION || GET_PLAYER(kCity.getOwnerINLINE()).getParent() == NO_PLAYER)
	{
		return 0;
	}
	const int iChance = std::min(MAX_SWAMPS, getSwamps(kCity)) * GC.getDefineINT("MENFOLK_FEVER_CHANCE");
	return iChance * std::max(0, 100 - DIET_HELPS * getDiet(kCity)) / getSpeedPercent();
}

void CvTownHealth::endFever(CvCity& kCity)
{
	if (hasFever(kCity))
	{
		kCity.setFever(-scaleTurns(GC.getDefineINT("MENFOLK_FEVER_PAUSE")));
	}
}

void CvTownHealth::doTurn(CvCity& kCity)
{
	if (hasFever(kCity))
	{
		const int iLeft = kCity.getFever() - (isHealerAtWork(kCity) ? HEALER_TURNS : 1);
		if (iLeft > 0)
		{
			kCity.setFever(iLeft);
		}
		else
		{
			endFever(kCity);
			message(kCity, gDLL->getText("TXT_KEY_MENFOLK_FEVER_OVER", kCity.getNameKey()), false);
			kCity.setBillboardDirty(true);
		}
	}
	else if (kCity.getFever() < 0)
	{
		kCity.setFever(kCity.getFever() + 1);
	}
	else
	{
		const int iChance = getFeverChance(kCity);
		if (iChance > 0 && GC.getGameINLINE().getSorenRandNum(1000, "Menfolk fever") < iChance)
		{
			kCity.setFever(scaleTurns(GC.getDefineINT("MENFOLK_FEVER_TURNS")));
			message(kCity, gDLL->getText("TXT_KEY_MENFOLK_FEVER_BEGINS", kCity.getNameKey(), getFeverLoss(kCity)), true);
			kCity.setBillboardDirty(true);
		}
	}
}

// ---- texts ----

void CvTownHealth::appendHealthHelp(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	const wchar cHealth = GC.getYieldInfo(YIELD_HEALTH).getChar();
	CvWString szHave;
	CvWString szMissing;
	getKinds(kCity, &szHave, &szMissing);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_DIET", getDiet(kCity), cHealth));
	if (!szHave.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_DIET_HAVE", szHave.GetCString()));
	}
	if (!szMissing.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_DIET_MISSING", szMissing.GetCString(), getStockNeeded(kCity)));
	}
	if (hasFever(kCity))
	{
		szBuffer.append(SEPARATOR);
		szBuffer.append(NEWLINE);
		const int iTurns = isHealerAtWork(kCity) ? (kCity.getFever() + HEALER_TURNS - 1) / HEALER_TURNS : kCity.getFever();
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FEVER", -getFeverLoss(kCity), cHealth, iTurns));
	}
	else if (getFeverChance(kCity) > 0)
	{
		szBuffer.append(SEPARATOR);
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FEVER_RISK", getSwamps(kCity)));
	}
}

void CvTownHealth::appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	if (hasFever(kCity))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FEVER_MAP"));
	}
}
