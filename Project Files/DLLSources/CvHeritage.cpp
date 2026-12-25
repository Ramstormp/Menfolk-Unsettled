#include "CvGameCoreDLL.h"
#include "CvHeritage.h"
#include "CvUnitAI.h"
#include "CvCityAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvPlot.h"
#include "CvPopupInfo.h"
#include "CvInitCore.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <algorithm>
#include <cstring>

static const int MAX_YIELDS = 4;
static const int MAX_WISHES = 8;

struct HeritageYield
{
	const char* szYield;
	int iPercent;
};

struct HeritageInfo
{
	const char* szName; // TXT_KEY_MENFOLK_HERITAGE_..., _ONE; the year of the first arrivals is MENFOLK_HERITAGE_YEAR_...
	const char* szCivilization;
	int iWeight; // among those who arrive
	int iTrade; // percent, domestic market
	HeritageYield aYields[MAX_YIELDS];
	const char* aszWishes[MAX_WISHES]; // building classes
	int iMore; // added to the weight from MENFOLK_HERITAGE_YEAR_..._MORE on
};

// (all looked up by name, what does not exist is left out)
static const HeritageInfo aHeritages[CvHeritage::NUM_HERITAGES] =
{
	// around Stockholm and Uppsala: crown, church and learning
	{ "SVEALANNING", "CIVILIZATION_SWEDEN", 20, 0,
		{ { "YIELD_BELLS", 15 }, { "YIELD_EDUCATION", 10 } },
		{ "TOWNHALL", "SCHOOLHOUSE", "CHURCH", "AMERICAN_LITERATURE", "CATHEDRAL", "COLLEGE" } },
	// Finland was a part of the kingdom until 1809; many lived by slash and burn
	{ "FINN", "CIVILIZATION_SWEDEN", 20, 0,
		{ { "YIELD_LUMBER", 15 }, { "YIELD_HARDWOOD", 15 }, { "YIELD_FUR", 10 }, { "YIELD_PREMIUM_FUR", 10 } },
		{ "NEW_WORLD_RECREATION", "CROSS_CULTURAL_FELLOWSHIP", "LUMBER_MILL", "FUR_TRADING_POST", "VILLAGE_WELL", "CHAPEL" } },
	// Danish until 1658
	{ "SCANIAN", "CIVILIZATION_SWEDEN", 17, 0,
		{ { "YIELD_FOOD", 5 }, { "YIELD_BARLEY", 15 }, { "YIELD_CATTLE", 15 }, { "YIELD_PIGS", 15 } },
		{ "TAVERN", "SALOON", "BREWERS_HOUSE", "BREWERY", "WINDMILL", "BUTCHERS_HOUSE", "STABLE" } },
	// Swedish from 1630, by treaty from 1648: the brewers and craftsmen of Stralsund, and many soldiers
	{ "POMERANIAN", "CIVILIZATION_SWEDEN", 6, 0,
		{ { "YIELD_BEER", 15 }, { "YIELD_FURNITURE", 15 }, { "YIELD_POTTERY", 10 } },
		{ "BREWERS_HOUSE", "BREWERY", "FURNITURE_MAKERS_HOUSE", "CATHEDRAL", "DRYDOCK", "THEATRE" }, 9 },
	// Vastergotland: weavers and peddlers
	{ "VASTGOTE", "CIVILIZATION_SWEDEN", 19, 10,
		{ { "YIELD_CLOTH", 15 }, { "YIELD_WOOL_CLOTH", 15 } },
		{ "MARKET", "WINDMILL", "WEAVERS_HOUSE", "DOCK", "TOWN_MARKET", "CHURCH", "TEXTILE_MILL" } },
	// the mines of Falun and the ironworks around, Varmland too
	{ "DALECARLIAN", "CIVILIZATION_SWEDEN", 18, 0,
		{ { "YIELD_ORE", 15 }, { "YIELD_SILVER", 10 }, { "YIELD_CHAR_COAL", 15 } },
		{ "VILLAGEHALL", "BLACKSMITH_HOUSE", "CHURCH", "TAVERN", "SCHOOLHOUSE", "BLACKSMITH_SHOP" } },
	// the forests, the coast and the mountain farms of the north, Jamtland too
	{ "NORRLANNING", "CIVILIZATION_SWEDEN", 14, 0,
		{ { "YIELD_FUR", 15 }, { "YIELD_PREMIUM_FUR", 15 }, { "YIELD_GOATS", 10 }, { "YIELD_CHEESE", 10 } },
		{ "FUR_TRADERS_HOUSE", "FUR_TRADING_POST", "DOCK", "STABLE", "CHAPEL", "NEW_WORLD_RECREATION" } },
	// smiths brought in from about 1620
	{ "WALLOON", "CIVILIZATION_SWEDEN", 9, 0,
		{ { "YIELD_TOOLS", 15 }, { "YIELD_BLADES", 15 }, { "YIELD_MUSKETS", 15 }, { "YIELD_CANNONS", 15 } },
		{ "BLACKSMITH_SHOP", "IRONWORKS", "ARMORY", "MAGAZINE", "CHAPEL" } },
	// Smaland: oxen and timber from poor and stony forest farms, few at first
	{ "SMALANNING", "CIVILIZATION_SWEDEN", 5, 0,
		{ { "YIELD_CATTLE", 15 }, { "YIELD_LUMBER", 10 }, { "YIELD_HARDWOOD", 10 } },
		{ "STABLE", "LUMBER_MILL", "BUTCHERS_HOUSE", "CHURCH", "MARKET", "SCHOOLHOUSE", "CHAPEL" }, 15 },
};

static const int MIN_MAJORITY = 3; // people, and a third of the colony
static const int WAVE_PERCENT = 50; // so many of those who arrive are of the region that people leave at the time
static const int WAVE_TURNS = 20;
static const int MIN_TO_LEAVE = 5; // nobody leaves a smaller colony
static const int MIN_GROUP = 2; // people who can want something
static const int MIXED_CULTURE_BONUS = 10;
static const int FOREST_WORK_BONUS = 25;
// moods: what a group makes of its own is changed by so many percent
static const int MOOD_KEPT = 15;
static const int MOOD_KEPT_TURNS = 30;
static const int MOOD_BROKEN = -20;
static const int MOOD_BROKEN_TURNS = 20;
static const int MOOD_REFUSED = -10;
static const int MOOD_REFUSED_TURNS = 10;
static const int LOYALIST_MIN_POPULATION = 10;
static const int SEPARATIST_MAX_POPULATION = 5;
static const char* const aszCharacters[CvHeritage::NUM_CHARACTERS] = { "", "LOYALIST", "PATRIOT", "NONCONFORMIST", "SEPARATIST", "CLANNISH" };
// clan towns
static const int CLAN_MOOD_PERCENT = 150; // the moods of the clan
static const int CLAN_LETTERS_PERCENT = 20; // so many of those who arrive follow the letters from a clan town, for each of them
static const int CLAN_LETTERS_MAX = 40;
static const int CLAN_EMERGE_MIN = 5; // people of the group, and half of the colony, before a leader comes forward among them
static const int MAX_BUILD_TURNS = 40; // nobody asks for what takes longer

static bool isActive()
{
	static const bool bActive = GC.getDefineINT("MENFOLK_HERITAGE") != 0;
	return bActive;
}

static bool isOfNation(int iHeritage, CivilizationTypes eCivilization)
{
	static int aiCivilizations[CvHeritage::NUM_HERITAGES];
	static bool bInit = false;
	if (!bInit)
	{
		for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
		{
			aiCivilizations[i] = GC.getInfoTypeForString(aHeritages[i].szCivilization, true);
		}
		bInit = true;
	}
	return eCivilization != NO_CIVILIZATION && aiCivilizations[iHeritage] == eCivilization;
}

static bool hasHeritages(PlayerTypes ePlayer)
{
	if (!isActive() || ePlayer == NO_PLAYER)
	{
		return false;
	}
	const CivilizationTypes eCivilization = GET_PLAYER(ePlayer).getCivilizationType();
	for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
	{
		if (isOfNation(i, eCivilization))
		{
			return true;
		}
	}
	return false;
}

static CvWString getHeritageText(int iHeritage, const char* szSuffix, int iData1 = 0, int iData2 = 0)
{
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_HERITAGE_%s%s", aHeritages[iHeritage].szName, szSuffix).c_str(), iData1, iData2);
}

static void countPeople(const CvCity& kCity, int aiCount[CvHeritage::NUM_HERITAGES])
{
	std::fill(aiCount, aiCount + CvHeritage::NUM_HERITAGES, 0);
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getHeritage() >= 0 && pUnit->getHeritage() < CvHeritage::NUM_HERITAGES)
		{
			++aiCount[pUnit->getHeritage()];
		}
	}
}

CvWString CvHeritage::getName(int iHeritage)
{
	return iHeritage >= 0 && iHeritage < NUM_HERITAGES ? getHeritageText(iHeritage, "") : CvWString();
}

CvWString CvHeritage::getMajorityName(const CvCity& kCity)
{
	const CvWString szName = getName(kCity.getHeritageMajority());
	return getClanLeader(kCity) != NULL ? gDLL->getText("TXT_KEY_MENFOLK_CLAN_NAME", szName.GetCString()) : szName;
}

// (if there are several the one who came first)
const CvUnit* CvHeritage::getClanLeader(const CvCity& kCity)
{
	const int iMajority = kCity.getHeritageMajority();
	const CvUnit* pLeader = NULL;
	for (int i = 0; iMajority >= 0 && i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getCharacter() == CHARACTER_CLANNISH && pUnit->getHeritage() == iMajority && (pLeader == NULL || pUnit->getID() < pLeader->getID()))
		{
			pLeader = pUnit;
		}
	}
	return pLeader;
}

static bool isClan(const CvCity& kCity, int iHeritage)
{
	return iHeritage >= 0 && iHeritage == kCity.getHeritageMajority() && CvHeritage::getClanLeader(kCity) != NULL;
}

// what a clan is promised and refused counts more
static int getMood(const CvCity& kCity, int iHeritage, int iMood)
{
	return isClan(kCity, iHeritage) ? iMood * CLAN_MOOD_PERCENT / 100 : iMood;
}

// somebody who read the letters from one of the clan towns of the player
static int getLetters(PlayerTypes ePlayer)
{
	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	std::vector<int> aiClans;
	int iLoop;
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		if (CvHeritage::getClanLeader(*pCity) != NULL)
		{
			aiClans.push_back(pCity->getHeritageMajority());
		}
	}
	const int iPercent = std::min(CLAN_LETTERS_MAX, CLAN_LETTERS_PERCENT * static_cast<int>(aiClans.size()));
	if (iPercent == 0 || GC.getGameINLINE().getSorenRandNum(100, "Menfolk clan letters") >= iPercent)
	{
		return CvHeritage::NO_HERITAGE;
	}
	return aiClans[GC.getGameINLINE().getSorenRandNum(aiClans.size(), "Menfolk clan letter")];
}

// who may arrive now, returns the sum
static int getArrivals(PlayerTypes ePlayer, int aiWeights[CvHeritage::NUM_HERITAGES])
{
	const CivilizationTypes eCivilization = GET_PLAYER(ePlayer).getCivilizationType();
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	int iTotal = 0;
	for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
	{
		aiWeights[i] = 0;
		if (isOfNation(i, eCivilization) && iYear >= GC.getDefineINT(CvString::format("MENFOLK_HERITAGE_YEAR_%s", aHeritages[i].szName).c_str()))
		{
			aiWeights[i] = aHeritages[i].iWeight;
			if (aHeritages[i].iMore > 0 && iYear >= GC.getDefineINT(CvString::format("MENFOLK_HERITAGE_YEAR_%s_MORE", aHeritages[i].szName).c_str()))
			{
				aiWeights[i] += aHeritages[i].iMore;
			}
			iTotal += aiWeights[i];
		}
	}
	return iTotal;
}

static int pick(const int aiWeights[CvHeritage::NUM_HERITAGES], int iRand)
{
	for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
	{
		iRand -= aiWeights[i];
		if (iRand < 0)
		{
			return i;
		}
	}
	return CvHeritage::NO_HERITAGE;
}

// the region that people leave these years: follows from the game and the turn, so nothing has to be saved
static int getWave(PlayerTypes ePlayer)
{
	int aiWeights[CvHeritage::NUM_HERITAGES];
	const int iTotal = getArrivals(ePlayer, aiWeights);
	if (iTotal <= 0)
	{
		return CvHeritage::NO_HERITAGE;
	}
	unsigned int uiHash = GC.getInitCore().getSyncRandSeed() + 7919u * (GC.getGameINLINE().getGameTurn() / WAVE_TURNS) + 104729u * ePlayer;
	uiHash = (uiHash ^ (uiHash >> 16)) * 0x45d9f3bu;
	uiHash = (uiHash ^ (uiHash >> 16)) * 0x45d9f3bu;
	uiHash ^= uiHash >> 16;
	return pick(aiWeights, uiHash % iTotal);
}

// (a new unit is not on the map yet)
void CvHeritage::assign(CvUnit& kUnit, const CvPlot* pPlot)
{
	if (kUnit.getEthnicity() != ETHNICITY_EUROPEAN || !hasHeritages(kUnit.getOwnerINLINE()))
	{
		return;
	}
	if (kUnit.getCharacter() == CHARACTER_UNKNOWN)
	{
		int iRand = GC.getGameINLINE().getSorenRandNum(100, "Menfolk character") - GC.getDefineINT("MENFOLK_CHARACTER_PERCENT");
		kUnit.setCharacter(CHARACTER_NONE);
		if (iRand < 0)
		{
			iRand = GC.getGameINLINE().getSorenRandNum(100, "Menfolk character");
			kUnit.setCharacter(iRand < 25 ? CHARACTER_LOYALIST : iRand < 42 ? CHARACTER_PATRIOT : iRand < 59 ? CHARACTER_NONCONFORMIST : iRand < 78 ? CHARACTER_SEPARATIST : CHARACTER_CLANNISH);
		}
	}
	if (kUnit.getHeritage() != NO_HERITAGE)
	{
		return;
	}

	int aiWeights[NUM_HERITAGES] = { 0 };
	int iTotal = 0;
	const CvCity* pCity = pPlot != NULL ? pPlot->getPlotCity() : NULL;
	if (pCity != NULL && pCity->getOwnerINLINE() == kUnit.getOwnerINLINE())
	{
		countPeople(*pCity, aiWeights);
		for (int i = 0; i < NUM_HERITAGES; ++i)
		{
			iTotal += aiWeights[i];
		}
	}
	if (iTotal == 0) // from across the sea
	{
		kUnit.setHeritage(getLetters(kUnit.getOwnerINLINE()));
		if (kUnit.getHeritage() != NO_HERITAGE)
		{
			return;
		}
		if (GC.getGameINLINE().getSorenRandNum(100, "Menfolk heritage wave") < WAVE_PERCENT)
		{
			kUnit.setHeritage(getWave(kUnit.getOwnerINLINE()));
			return;
		}
		iTotal = getArrivals(kUnit.getOwnerINLINE(), aiWeights);
	}
	if (iTotal > 0)
	{
		kUnit.setHeritage(pick(aiWeights, GC.getGameINLINE().getSorenRandNum(iTotal, "Menfolk heritage")));
	}
}

// has it one of these buildings (types)
static bool hasOneOf(const CvCity& kCity, const char* const* aszBuildings, int* aiBuildings, int iNum)
{
	bool bFound = false;
	for (int i = 0; i < iNum; ++i)
	{
		if (aiBuildings[i] == -2)
		{
			aiBuildings[i] = GC.getInfoTypeForString(aszBuildings[i], true);
		}
		bFound = bFound || (aiBuildings[i] >= 0 && kCity.isHasBuilding((BuildingTypes)aiBuildings[i]));
	}
	return bFound;
}

static bool hasChurch(const CvCity& kCity)
{
	static const char* const aszBuildings[] = { "BUILDING_CHURCH", "BUILDING_CATHEDRAL", "BUILDING_GREAT_CATHEDRAL" };
	static int aiBuildings[] = { -2, -2, -2 };
	return hasOneOf(kCity, aszBuildings, aiBuildings, 3);
}

static bool hasTownHall(const CvCity& kCity)
{
	static const char* const aszBuildings[] = { "BUILDING_TOWNHALL", "BUILDING_CITYHALL", "BUILDING_PALACE", "BUILDING_COLONIAL_CONGRESS" };
	static int aiBuildings[] = { -2, -2, -2, -2 };
	return hasOneOf(kCity, aszBuildings, aiBuildings, 4);
}

bool CvHeritage::isContent(const CvCity& kCity, const CvUnit& kUnit)
{
	const int iMajority = kCity.getHeritageMajority();
	switch (kUnit.getCharacter())
	{
	case CHARACTER_LOYALIST:
		return kCity.getPopulation() >= LOYALIST_MIN_POPULATION && hasChurch(kCity);
	case CHARACTER_PATRIOT:
		return hasTownHall(kCity);
	case CHARACTER_NONCONFORMIST:
		return iMajority == MAJORITY_MIXED || (iMajority >= 0 && iMajority != kUnit.getHeritage());
	case CHARACTER_SEPARATIST:
		return kCity.getPopulation() <= SEPARATIST_MAX_POPULATION && !hasChurch(kCity);
	case CHARACTER_CLANNISH:
		return iMajority >= 0 && iMajority == kUnit.getHeritage();
	default:
		return false;
	}
}

int CvHeritage::countMajority(const CvCity& kCity)
{
	if (!hasHeritages(kCity.getOwnerINLINE()))
	{
		return NO_HERITAGE;
	}
	int aiCount[NUM_HERITAGES];
	countPeople(kCity, aiCount);
	int iGroups = 0;
	int iBest = 0;
	bool bEqual = false;
	for (int i = 0; i < NUM_HERITAGES; ++i)
	{
		if (i > 0 && aiCount[i] >= aiCount[iBest])
		{
			bEqual = aiCount[i] == aiCount[iBest];
			iBest = bEqual ? iBest : i;
		}
		if (aiCount[i] >= MIN_GROUP)
		{
			++iGroups;
		}
	}
	if (!bEqual && aiCount[iBest] >= MIN_MAJORITY && aiCount[iBest] * 3 >= kCity.getPopulation())
	{
		return iBest;
	}
	return iGroups >= 2 ? MAJORITY_MIXED : NO_HERITAGE;
}

// what this inhabitant makes of a yield, before all modifiers (as in CvCityYields)
static int getOutput(const CvCity& kCity, const CvUnit& kUnit, YieldTypes eYield)
{
	const ProfessionTypes eProfession = kUnit.getProfession();
	if (eProfession == NO_PROFESSION)
	{
		return 0;
	}
	const CvProfessionInfo& kProfession = GC.getProfessionInfo(eProfession);
	if (kProfession.isWorkPlot())
	{
		const CvPlot* pPlot = kCity.getPlotWorkedByUnit(&kUnit);
		return pPlot != NULL ? std::max(0, pPlot->getYield(eYield)) : 0;
	}
	for (int i = 0; i < std::min(2, kProfession.getNumYieldsProduced()); ++i)
	{
		if (kProfession.getYieldsProduced(i) == eYield)
		{
			return kCity.getProfessionOutput(eProfession, &kUnit);
		}
	}
	return 0;
}

// the moods of the groups as a percentage of all the colony makes of this yield: each counts only for the work of its own people
static int getMoodModifier(const CvCity& kCity, YieldTypes eYield)
{
	int aiMoods[CvHeritage::NUM_HERITAGES];
	bool bAny = false;
	for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
	{
		aiMoods[i] = kCity.getHeritageState(CvHeritage::STATE_MOOD + i);
		bAny = bAny || aiMoods[i] != 0;
	}
	int iSum = 0;
	int iContent = 0;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit == NULL || pUnit->getHeritage() < 0 || pUnit->getHeritage() >= CvHeritage::NUM_HERITAGES)
		{
			continue;
		}
		int iMood = bAny ? aiMoods[pUnit->getHeritage()] : 0;
		if (iMood < 0 && iMood > MOOD_BROKEN && pUnit->getCharacter() == CvHeritage::CHARACTER_NONCONFORMIST)
		{
			iMood = 0; // does not care what the others wanted
		}
		// (the main good of the job, looked at first because it is fast)
		const bool bMain = pUnit->getCharacter() > CvHeritage::CHARACTER_NONE && pUnit->getProfession() != NO_PROFESSION
			&& GC.getProfessionInfo(pUnit->getProfession()).getNumYieldsProduced() > 0
			&& GC.getProfessionInfo(pUnit->getProfession()).getYieldsProduced(0) == eYield && CvHeritage::isContent(kCity, *pUnit);
		if (iMood != 0 || bMain)
		{
			const int iOutput = getOutput(kCity, *pUnit, eYield);
			iSum += iMood * iOutput;
			if (bMain && iOutput > 0)
			{
				++iContent;
			}
		}
	}
	const int iTotal = iSum != 0 || iContent > 0 ? kCity.yields().getBaseRawYieldProduced(eYield) : 0;
	if (iTotal <= 0)
	{
		return 0;
	}
	// (all is rounded down: without this a few pleased people would make nothing more)
	const int iMoods = iSum > 0 ? std::max(iSum / iTotal, (100 + iTotal - 1) / iTotal) : iSum / iTotal;
	return iMoods + (100 * iContent + iTotal - 1) / iTotal; // one more for each who is content
}

// the two goods most of a group work on: lumber and fur
static CvWString getWork(const CvCity& kCity, int iHeritage)
{
	int aiYields[NUM_YIELD_TYPES] = { 0 };
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getHeritage() == iHeritage)
		{
			for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
			{
				aiYields[eYield] += getOutput(kCity, *pUnit, eYield);
			}
		}
	}
	CvWString szWork;
	for (int i = 0; i < 2; ++i)
	{
		const int iBest = std::max_element(aiYields, aiYields + NUM_YIELD_TYPES) - aiYields;
		if (aiYields[iBest] <= 0)
		{
			break;
		}
		aiYields[iBest] = 0;
		if (!szWork.empty())
		{
			szWork += L", ";
		}
		const CvYieldInfo& kYield = GC.getYieldInfo((YieldTypes)iBest);
		szWork += CvWString::format(L"%c %s", kYield.getChar(), kYield.getDescription());
	}
	return szWork.empty() ? gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_NO_WORK") : szWork;
}

// the bonus of the leading group, larger in a clan town
static int getBonus(const CvCity& kCity, int iPercent)
{
	return iPercent > 0 && CvHeritage::getClanLeader(kCity) != NULL ? iPercent * (100 + GC.getDefineINT("MENFOLK_CLAN_BONUS_PERCENT")) / 100 : iPercent;
}

int CvHeritage::getYieldModifier(const CvCity& kCity, YieldTypes eYield)
{
	const int iMajority = kCity.getHeritageMajority();
	int iModifier = 0;
	if (iMajority >= 0)
	{
		static int aaiYields[NUM_HERITAGES][MAX_YIELDS];
		static bool bInit = false;
		if (!bInit)
		{
			for (int i = 0; i < NUM_HERITAGES; ++i)
			{
				for (int j = 0; j < MAX_YIELDS; ++j)
				{
					const char* szYield = aHeritages[i].aYields[j].szYield;
					aaiYields[i][j] = szYield != NULL ? GC.getInfoTypeForString(szYield, true) : -1;
				}
			}
			bInit = true;
		}
		for (int j = 0; j < MAX_YIELDS; ++j)
		{
			if (aaiYields[iMajority][j] == eYield)
			{
				iModifier += getBonus(kCity, aHeritages[iMajority].aYields[j].iPercent);
			}
		}
	}
	else if (iMajority == MAJORITY_MIXED && eYield == YIELD_CULTURE)
	{
		iModifier += MIXED_CULTURE_BONUS;
	}

	iModifier += getMoodModifier(kCity, eYield);
	return iModifier;
}

int CvHeritage::getTradeModifier(const CvCity& kCity)
{
	const int iMajority = kCity.getHeritageMajority();
	return iMajority >= 0 ? getBonus(kCity, aHeritages[iMajority].iTrade) : 0;
}

int CvHeritage::getWorkModifier(const CvUnit& kUnit)
{
	if (kUnit.getHeritage() != HERITAGE_FINN)
	{
		return 0;
	}
	const CvPlot* pPlot = kUnit.plot();
	if (pPlot == NULL || pPlot->getFeatureType() == NO_FEATURE)
	{
		return 0;
	}
	return strstr(GC.getFeatureInfo(pPlot->getFeatureType()).getType(), "FOREST") != NULL ? FOREST_WORK_BONUS : 0;
}

int CvHeritage::getPayDiscount(const CvUnit& kUnit)
{
	return kUnit.getHeritage() == HERITAGE_POMERANIAN ? 1 : 0;
}

static void sendMessage(const CvCity& kCity, const CvWString& szText, bool bGood)
{
	gDLL->UI().addPlayerMessage(kCity.getOwnerINLINE(), true, GC.getEVENT_MESSAGE_TIME(), szText, kCity.coord(), NULL, MESSAGE_TYPE_MAJOR_EVENT, NULL, bGood ? COLOR_GREEN : COLOR_RED, true, true);
}

static void setMood(CvCity& kCity, int iHeritage, int iMood, int iTurns)
{
	if (iHeritage < 0 || iHeritage >= CvHeritage::NUM_HERITAGES)
	{
		return;
	}
	// (who is furious does not calm down by being refused something else)
	if (iMood < 0 && kCity.getHeritageState(CvHeritage::STATE_MOOD + iHeritage) < iMood)
	{
		return;
	}
	kCity.setHeritageState(CvHeritage::STATE_MOOD + iHeritage, iMood);
	kCity.setHeritageState(CvHeritage::STATE_MOOD_TURNS + iHeritage, iTurns);
}

static void clearDemand(CvCity& kCity)
{
	for (int i = 0; i < 2; ++i)
	{
		kCity.setHeritageState(CvHeritage::STATE_DEMAND_HERITAGE + i, 0);
		kCity.setHeritageState(CvHeritage::STATE_DEMAND_BUILDING + i, 0);
	}
	kCity.setHeritageState(CvHeritage::STATE_PAUSE, GC.getDefineINT("MENFOLK_HERITAGE_PAUSE"));
}

static void clearPromise(CvCity& kCity)
{
	kCity.setHeritageState(CvHeritage::STATE_PROMISE_HERITAGE, 0);
	kCity.setHeritageState(CvHeritage::STATE_PROMISE_BUILDING, 0);
	kCity.setHeritageState(CvHeritage::STATE_PROMISE_TURNS, 0);
	kCity.setHeritageState(CvHeritage::STATE_PAUSE, GC.getDefineINT("MENFOLK_HERITAGE_PAUSE"));
}

static BuildingTypes getStateBuilding(const CvCity& kCity, int iState)
{
	const int iBuilding = kCity.getHeritageState(iState) - 1;
	return iBuilding >= 0 && iBuilding < GC.getNumBuildingInfos() ? (BuildingTypes)iBuilding : NO_BUILDING;
}

// (conceptual: a larger building of the same kind will do)
static bool isBuilt(const CvCity& kCity, BuildingTypes eBuilding)
{
	return kCity.isHasBuilding(eBuilding) || kCity.isHasConceptualBuilding(eBuilding);
}

static BuildingTypes findWish(const CvCity& kCity, int iHeritage, BuildingTypes eNotThis)
{
	std::vector<BuildingTypes> aeWishes;
	const CvCivilizationInfo& kCivilization = GC.getCivilizationInfo(kCity.getCivilizationType());
	for (int i = 0; i < MAX_WISHES && aHeritages[iHeritage].aszWishes[i] != NULL; ++i)
	{
		const int iClass = GC.getInfoTypeForString(CvString::format("BUILDINGCLASS_%s", aHeritages[iHeritage].aszWishes[i]).c_str(), true);
		if (iClass < 0)
		{
			continue;
		}
		const BuildingTypes eBuilding = (BuildingTypes)kCivilization.getCivilizationBuildings((BuildingClassTypes)iClass);
		if (eBuilding == NO_BUILDING || eBuilding == eNotThis || isBuilt(kCity, eBuilding) || kCity.getFirstBuildingOrder(eBuilding) != -1)
		{
			continue;
		}
		if (kCity.canConstruct(eBuilding) && kCity.getProductionTurnsLeft(eBuilding, 0) <= MAX_BUILD_TURNS)
		{
			aeWishes.push_back(eBuilding);
		}
	}
	return aeWishes.empty() ? NO_BUILDING : aeWishes[GC.getGameINLINE().getSorenRandNum(aeWishes.size(), "Menfolk heritage wish")];
}

static void ask(const CvCity& kCity)
{
	gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_HERITAGE, kCity.getID()), kCity.getOwnerINLINE());
}

static bool createDemand(CvCity& kCity)
{
	int aiCount[CvHeritage::NUM_HERITAGES];
	countPeople(kCity, aiCount);
	int iFound = 0;
	BuildingTypes eFirst = NO_BUILDING;
	while (iFound < 2)
	{
		int iBest = -1;
		for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
		{
			if (aiCount[i] >= MIN_GROUP && (iBest < 0 || aiCount[i] > aiCount[iBest]))
			{
				iBest = i;
			}
		}
		if (iBest < 0)
		{
			break;
		}
		aiCount[iBest] = 0;
		const BuildingTypes eWish = findWish(kCity, iBest, eFirst);
		if (eWish != NO_BUILDING)
		{
			kCity.setHeritageState(CvHeritage::STATE_DEMAND_HERITAGE + iFound, iBest + 1);
			kCity.setHeritageState(CvHeritage::STATE_DEMAND_BUILDING + iFound, eWish + 1);
			eFirst = eWish;
			++iFound;
		}
	}
	return iFound > 0;
}

// somebody of the group whose promise was broken moves to another colony, best to one with many of the same people
static void leave(CvCity& kCity, int iHeritage)
{
	if (kCity.getPopulation() < MIN_TO_LEAVE)
	{
		return;
	}
	CvPlayer& kOwner = GET_PLAYER(kCity.getOwnerINLINE());
	CvCity* pBestCity = NULL;
	int iBestCount = -1;
	int iLoop;
	for (CvCity* pCity = kOwner.firstCity(&iLoop); pCity != NULL; pCity = kOwner.nextCity(&iLoop))
	{
		if (pCity != &kCity && !pCity->isOccupation() && pCity->getPopulation() > 0)
		{
			int aiCount[CvHeritage::NUM_HERITAGES];
			countPeople(*pCity, aiCount);
			if (aiCount[iHeritage] > iBestCount)
			{
				iBestCount = aiCount[iHeritage];
				pBestCity = pCity;
			}
		}
	}
	if (pBestCity == NULL)
	{
		return;
	}
	const ProfessionTypes eProfession = (ProfessionTypes)GC.getCivilizationInfo(kOwner.getCivilizationType()).getDefaultProfession();
	// Separatists leave first, Loyalists last
	CvUnit* pUnit = NULL;
	int iBestRank = -1;
	for (int i = kCity.getPopulation() - 1; i >= 0; --i)
	{
		CvUnit* pLoopUnit = kCity.getPopulationUnitByIndex(i);
		if (pLoopUnit != NULL && pLoopUnit->getHeritage() == iHeritage && pLoopUnit->canHaveProfession(eProfession, false))
		{
			const int iRank = pLoopUnit->getCharacter() == CvHeritage::CHARACTER_SEPARATIST ? 2 : pLoopUnit->getCharacter() == CvHeritage::CHARACTER_LOYALIST ? 0 : 1;
			if (iRank > iBestRank)
			{
				iBestRank = iRank;
				pUnit = pLoopUnit;
			}
		}
	}
	if (pUnit != NULL)
	{
		{
			if (kCity.removePopulationUnit(CREATE_ASSERT_DATA, pUnit, false, eProfession))
			{
				const CvWString szUnit = pUnit->getName();
				pUnit->jumpTo(pBestCity->coord());
				sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_LEFT", szUnit.GetCString(), kCity.getNameKey(), pBestCity->getNameKey()), false);
			}
			return;
		}
	}
}

// The people of a clan town who are not of the clan: one of them moves to a colony with more of his own people. Who is locked to his work or
// a Nonconformist stays. If there is no such colony nobody leaves.
static void doDrift(CvCity& kCity)
{
	const int iDriftTurns = GC.getDefineINT("MENFOLK_CLAN_DRIFT_TURNS");
	const int iClan = kCity.getHeritageMajority();
	if (iDriftTurns <= 0 || kCity.getPopulation() < MIN_TO_LEAVE || !isClan(kCity, iClan) || GC.getGameINLINE().getSorenRandNum(iDriftTurns, "Menfolk clan drift") != 0)
	{
		return;
	}
	CvPlayer& kOwner = GET_PLAYER(kCity.getOwnerINLINE());
	int aiHere[CvHeritage::NUM_HERITAGES];
	countPeople(kCity, aiHere);
	CvCity* apBest[CvHeritage::NUM_HERITAGES] = { NULL };
	int iLoop;
	for (CvCity* pCity = kOwner.firstCity(&iLoop); pCity != NULL; pCity = kOwner.nextCity(&iLoop))
	{
		if (pCity == &kCity || pCity->isOccupation())
		{
			continue;
		}
		int aiCount[CvHeritage::NUM_HERITAGES];
		countPeople(*pCity, aiCount);
		for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
		{
			// (not to the clan town of others)
			if (i != iClan && aiCount[i] > aiHere[i] && (isClan(*pCity, i) || CvHeritage::getClanLeader(*pCity) == NULL))
			{
				aiHere[i] = aiCount[i];
				apBest[i] = pCity;
			}
		}
	}
	const ProfessionTypes eProfession = (ProfessionTypes)GC.getCivilizationInfo(kOwner.getCivilizationType()).getDefaultProfession();
	std::vector<CvUnit*> apUnits;
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getHeritage() >= 0 && pUnit->getHeritage() < CvHeritage::NUM_HERITAGES && apBest[pUnit->getHeritage()] != NULL
			&& pUnit->getCharacter() != CvHeritage::CHARACTER_NONCONFORMIST && !pUnit->isColonistLocked() && pUnit->canHaveProfession(eProfession, false))
		{
			apUnits.push_back(pUnit);
		}
	}
	if (apUnits.empty())
	{
		return;
	}
	CvUnit* pUnit = apUnits[GC.getGameINLINE().getSorenRandNum(apUnits.size(), "Menfolk clan drift unit")];
	const CvCity& kNewHome = *apBest[pUnit->getHeritage()];
	if (kCity.removePopulationUnit(CREATE_ASSERT_DATA, pUnit, false, eProfession))
	{
		const CvWString szUnit = pUnit->getName();
		pUnit->jumpTo(kNewHome.coord());
		sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_CLAN_DRIFT", szUnit.GetCString(), CvHeritage::getName(iClan).GetCString(), kCity.getNameKey(), kNewHome.getNameKey()), false);
	}
}

// A clan town begins or ends, or a leader comes forward in a colony with many people of one group
static void doClan(CvCity& kCity)
{
	const int iMajority = kCity.getHeritageMajority();
	const CvUnit* pLeader = CvHeritage::getClanLeader(kCity);
	if (pLeader == NULL && iMajority >= 0 && GC.getGameINLINE().getSorenRandNum(100, "Menfolk clan leader") < GC.getDefineINT("MENFOLK_CLAN_LEADER_PERCENT"))
	{
		int aiCount[CvHeritage::NUM_HERITAGES];
		countPeople(kCity, aiCount);
		if (aiCount[iMajority] >= CLAN_EMERGE_MIN && aiCount[iMajority] * 2 >= kCity.getPopulation())
		{
			for (int i = 0; i < kCity.getPopulation() && pLeader == NULL; ++i)
			{
				CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
				if (pUnit != NULL && pUnit->getHeritage() == iMajority && pUnit->getCharacter() == CvHeritage::CHARACTER_NONE)
				{
					pUnit->setCharacter(CvHeritage::CHARACTER_CLANNISH);
					pLeader = pUnit;
				}
			}
		}
	}

	const int iBefore = kCity.getHeritageState(CvHeritage::STATE_CLAN) - 1;
	const int iClan = pLeader != NULL ? iMajority : CvHeritage::NO_HERITAGE;
	if (iClan != iBefore)
	{
		kCity.setHeritageState(CvHeritage::STATE_CLAN, iClan + 1);
		if (kCity.isHuman())
		{
			if (pLeader != NULL)
			{
				const CvWString szLeader = pLeader->getName();
				sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_CLAN_BEGINS", kCity.getNameKey(), CvHeritage::getName(iClan).GetCString(), szLeader.GetCString()), true);
			}
			else
			{
				sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_CLAN_ENDS", kCity.getNameKey(), CvHeritage::getName(iBefore).GetCString()), false);
			}
		}
	}
}

void CvHeritage::answer(CvCity& kCity, int iChoice)
{
	if (kCity.getHeritageState(STATE_DEMAND_HERITAGE) == 0)
	{
		return; // (answered already)
	}
	int aiHeritages[2];
	BuildingTypes aeBuildings[2];
	for (int i = 0; i < 2; ++i)
	{
		aiHeritages[i] = kCity.getHeritageState(STATE_DEMAND_HERITAGE + i) - 1;
		aeBuildings[i] = getStateBuilding(kCity, STATE_DEMAND_BUILDING + i);
	}
	const bool bPromise = (iChoice == 0 || iChoice == 1) && aiHeritages[iChoice] >= 0 && aeBuildings[iChoice] != NO_BUILDING;
	clearDemand(kCity);
	for (int i = 0; i < 2; ++i)
	{
		if (!bPromise || i != iChoice)
		{
			setMood(kCity, aiHeritages[i], getMood(kCity, aiHeritages[i], MOOD_REFUSED), MOOD_REFUSED_TURNS);
		}
	}
	if (bPromise)
	{
		const BuildingTypes eBuilding = aeBuildings[iChoice];
		// (a poor colony gets the time it needs)
		const int iTurns = std::max(GC.getDefineINT("MENFOLK_HERITAGE_PROMISE"), kCity.getProductionTurnsLeft(eBuilding, 0) * 3 / 2);
		kCity.setHeritageState(STATE_PROMISE_HERITAGE, aiHeritages[iChoice] + 1);
		kCity.setHeritageState(STATE_PROMISE_BUILDING, eBuilding + 1);
		kCity.setHeritageState(STATE_PROMISE_TURNS, std::min(iTurns, MAX_BUILD_TURNS * 3 / 2));
		if (kCity.getFirstBuildingOrder(eBuilding) == -1 && kCity.canConstruct(eBuilding))
		{
			kCity.pushOrder(ORDER_CONSTRUCT, eBuilding, -1, false, false, kCity.isHuman()); // a human: last in the queue
		}
	}
	kCity.updateHeritage();
}

void CvHeritage::doPlayerTurn(PlayerTypes ePlayer)
{
	if (!hasHeritages(ePlayer))
	{
		return;
	}
	if (GET_PLAYER(ePlayer).isHuman() && GC.getGameINLINE().getGameTurn() % WAVE_TURNS == 0)
	{
		const CvWString szName = getName(getWave(ePlayer));
		if (!szName.empty())
		{
			gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_WAVE", szName.GetCString()), NULL, MESSAGE_TYPE_MINOR_EVENT);
		}
	}
	// those of games that began without it
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		assign(*pUnit, pUnit->plot());
	}
}

void CvHeritage::doTurn(CvCity& kCity)
{
	if (!hasHeritages(kCity.getOwnerINLINE()))
	{
		return;
	}
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL)
		{
			assign(*pUnit, kCity.plot());
		}
	}
	doClan(kCity);
	doDrift(kCity);

	if (kCity.getHeritageState(STATE_STARTED) == 0)
	{
		kCity.setHeritageState(STATE_STARTED, 1);
		kCity.setHeritageState(STATE_PAUSE, 5 + GC.getGameINLINE().getSorenRandNum(15, "Menfolk heritage pause"));
	}

	if (kCity.getPopulation() <= SEPARATIST_MAX_POPULATION)
	{
		kCity.setHeritageState(STATE_OUTGROWN, 0);
	}
	else if (kCity.getHeritageState(STATE_OUTGROWN) == 0)
	{
		kCity.setHeritageState(STATE_OUTGROWN, 1);
		int iSeparatists = 0;
		for (int i = 0; i < kCity.getPopulation(); ++i)
		{
			const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
			if (pUnit != NULL && pUnit->getCharacter() == CHARACTER_SEPARATIST)
			{
				++iSeparatists;
			}
		}
		if (iSeparatists > 0 && kCity.isHuman())
		{
			sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_CHARACTER_OUTGROWN", kCity.getNameKey(), iSeparatists), true);
		}
	}

	for (int i = 0; i < NUM_HERITAGES; ++i)
	{
		const int iTurns = kCity.getHeritageState(STATE_MOOD_TURNS + i);
		if (iTurns > 0)
		{
			kCity.setHeritageState(STATE_MOOD_TURNS + i, iTurns - 1);
			if (iTurns == 1)
			{
				kCity.setHeritageState(STATE_MOOD + i, 0);
			}
		}
	}

	const int iPromised = kCity.getHeritageState(STATE_PROMISE_HERITAGE) - 1;
	if (iPromised >= 0 && iPromised < NUM_HERITAGES)
	{
		const BuildingTypes eBuilding = getStateBuilding(kCity, STATE_PROMISE_BUILDING);
		const int iTurns = kCity.getHeritageState(STATE_PROMISE_TURNS) - 1;
		if (eBuilding == NO_BUILDING)
		{
			clearPromise(kCity);
		}
		else if (isBuilt(kCity, eBuilding))
		{
			clearPromise(kCity);
			setMood(kCity, iPromised, getMood(kCity, iPromised, MOOD_KEPT), MOOD_KEPT_TURNS);
			sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_KEPT", getName(iPromised).GetCString(), kCity.getNameKey(), GC.getBuildingInfo(eBuilding).getTextKeyWide()), true);
		}
		else if (iTurns <= 0)
		{
			clearPromise(kCity);
			setMood(kCity, iPromised, getMood(kCity, iPromised, MOOD_BROKEN), MOOD_BROKEN_TURNS);
			sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_BROKEN", getName(iPromised).GetCString(), kCity.getNameKey(), GC.getBuildingInfo(eBuilding).getTextKeyWide()), false);
			leave(kCity, iPromised);
		}
		else
		{
			kCity.setHeritageState(STATE_PROMISE_TURNS, iTurns);
			if (iTurns == 5)
			{
				sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_WAITING", getName(iPromised).GetCString(), kCity.getNameKey(), GC.getBuildingInfo(eBuilding).getTextKeyWide(), iTurns), false);
			}
		}
	}
	else if (kCity.getHeritageState(STATE_DEMAND_HERITAGE) > 0)
	{
		ask(kCity); // (a human who loaded the game before answering)
	}
	else if (kCity.getHeritageState(STATE_PAUSE) > 0)
	{
		kCity.setHeritageState(STATE_PAUSE, kCity.getHeritageState(STATE_PAUSE) - 1);
	}
	else if (kCity.getPopulation() >= GC.getDefineINT("MENFOLK_HERITAGE_MIN_POPULATION") && !kCity.isOccupation() && !GET_PLAYER(kCity.getOwnerINLINE()).isInRevolution())
	{
		if (!createDemand(kCity))
		{
			kCity.setHeritageState(STATE_PAUSE, 5); // nothing to wish for
		}
		else if (kCity.isHuman())
		{
			ask(kCity);
		}
		else
		{
			// the AI takes what is built sooner, and promises nothing it cannot keep
			int iBest = 2;
			int iBestTurns = GC.getDefineINT("MENFOLK_HERITAGE_PROMISE");
			for (int i = 0; i < 2; ++i)
			{
				const BuildingTypes eBuilding = getStateBuilding(kCity, STATE_DEMAND_BUILDING + i);
				if (eBuilding != NO_BUILDING && kCity.getProductionTurnsLeft(eBuilding, 0) < iBestTurns)
				{
					iBestTurns = kCity.getProductionTurnsLeft(eBuilding, 0);
					iBest = i;
				}
			}
			answer(kCity, iBest);
		}
	}
	kCity.updateHeritage();
}

void CvHeritage::pleased(CvCity& kCity, int iHeritage)
{
	if (iHeritage >= 0 && iHeritage < NUM_HERITAGES)
	{
		setMood(kCity, iHeritage, getMood(kCity, iHeritage, MOOD_KEPT), MOOD_KEPT_TURNS);
	}
}

bool CvHeritage::launchPopup(CvPopup* pPopup, const CvCity* pCity)
{
	if (pCity == NULL || pCity->getHeritageState(STATE_DEMAND_HERITAGE) == 0)
	{
		return false;
	}
	CvDLLInterfaceIFaceBase* pInterface = gDLL->getInterfaceIFace();
	CvWString szBody;
	int aiCount[NUM_HERITAGES];
	countPeople(*pCity, aiCount);
	int aiHeritages[2];
	BuildingTypes aeBuildings[2];
	for (int i = 0; i < 2; ++i)
	{
		aiHeritages[i] = pCity->getHeritageState(STATE_DEMAND_HERITAGE + i) - 1;
		aeBuildings[i] = getStateBuilding(*pCity, STATE_DEMAND_BUILDING + i);
		if (aiHeritages[i] >= 0 && aeBuildings[i] != NO_BUILDING)
		{
			if (!szBody.empty())
			{
				szBody += L"\n";
			}
			szBody += gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_WANTS", getName(aiHeritages[i]).GetCString(), GC.getBuildingInfo(aeBuildings[i]).getTextKeyWide(), aiCount[aiHeritages[i]], getWork(*pCity, aiHeritages[i]).GetCString());
		}
	}
	if (szBody.empty())
	{
		return false;
	}
	szBody += L"\n\n" + gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_RULES", MOOD_KEPT, MOOD_KEPT_TURNS, -MOOD_REFUSED, MOOD_REFUSED_TURNS, -MOOD_BROKEN, MOOD_BROKEN_TURNS);
	for (int i = 0; i < 2; ++i)
	{
		if (isClan(*pCity, aiHeritages[i]))
		{
			szBody += L"\n" + gDLL->getText("TXT_KEY_MENFOLK_CLAN_RULES", getName(aiHeritages[i]).GetCString(), CLAN_MOOD_PERCENT - 100);
		}
	}
	pInterface->popupSetHeaderString(pPopup, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_TITLE", pCity->getNameKey()));
	pInterface->popupSetBodyString(pPopup, szBody);
	for (int i = 0; i < 2; ++i)
	{
		if (aiHeritages[i] >= 0 && aeBuildings[i] != NO_BUILDING)
		{
			const CvBuildingInfo& kBuilding = GC.getBuildingInfo(aeBuildings[i]);
			pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_PROMISE", getName(aiHeritages[i]).GetCString(), kBuilding.getTextKeyWide(), pCity->getProductionTurnsLeft(aeBuildings[i], 0)), kBuilding.getButton(), i);
		}
	}
	pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_REFUSE"), NULL, 2);
	pInterface->popupLaunch(pPopup, false, POPUPSTATE_IMMEDIATE);
	return true;
}

CvWString CvHeritage::getEthnicityHelp(const CvUnit& kUnit)
{
	if (kUnit.getHeritage() < 0 || kUnit.getHeritage() >= NUM_HERITAGES)
	{
		return CvWString();
	}
	return gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", getHeritageText(kUnit.getHeritage(), "_ONE").GetCString());
}

void CvHeritage::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (kUnit.getHeritage() == HERITAGE_FINN)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_FORESTS", FOREST_WORK_BONUS));
	}
	else if (getPayDiscount(kUnit) > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_CHEAP", getPayDiscount(kUnit)));
	}
	if (kUnit.getCharacter() > CHARACTER_NONE && kUnit.getCharacter() < NUM_CHARACTERS)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText(CvString::format("TXT_KEY_MENFOLK_CHARACTER_%s", aszCharacters[kUnit.getCharacter()]).c_str(), kUnit.getCharacter() == CHARACTER_LOYALIST ? LOYALIST_MIN_POPULATION : SEPARATIST_MAX_POPULATION));
		const CvCity* pCity = GET_PLAYER(kUnit.getOwnerINLINE()).getPopulationUnitCity(kUnit.getID());
		if (pCity != NULL && isContent(*pCity, kUnit))
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CHARACTER_CONTENT"));
		}
		if (pCity != NULL && getClanLeader(*pCity) == &kUnit)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CLAN_LEADS", getName(kUnit.getHeritage()).GetCString()));
		}
	}
}

void CvHeritage::appendCityHelp(CvWStringBuffer& szBuffer, const CvCity& kCity)
{
	if (!hasHeritages(kCity.getOwnerINLINE()))
	{
		return;
	}
	int aiCount[NUM_HERITAGES];
	countPeople(kCity, aiCount);
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_HEADER"));
	for (int i = 0; i < NUM_HERITAGES; ++i)
	{
		if (aiCount[i] == 0)
		{
			continue;
		}
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_COUNT", getName(i).GetCString(), aiCount[i], getWork(kCity, i).GetCString()));
		const int iMood = kCity.getHeritageState(STATE_MOOD + i);
		if (iMood != 0)
		{
			const char* szKey = iMood > 0 ? "TXT_KEY_MENFOLK_HERITAGE_MOOD_GOOD" : iMood <= MOOD_BROKEN ? "TXT_KEY_MENFOLK_HERITAGE_MOOD_ANGRY" : "TXT_KEY_MENFOLK_HERITAGE_MOOD_BAD";
			szBuffer.append(gDLL->getText(szKey, abs(iMood), kCity.getHeritageState(STATE_MOOD_TURNS + i)));
		}
	}
	const int iMajority = kCity.getHeritageMajority();
	szBuffer.append(NEWLINE);
	const CvUnit* pLeader = getClanLeader(kCity);
	if (iMajority >= 0)
	{
		CvWString szBonus;
		for (int i = 0; i < MAX_YIELDS; ++i)
		{
			const int iYield = aHeritages[iMajority].aYields[i].szYield != NULL ? GC.getInfoTypeForString(aHeritages[iMajority].aYields[i].szYield, true) : -1;
			if (iYield >= 0)
			{
				const CvYieldInfo& kYield = GC.getYieldInfo((YieldTypes)iYield);
				szBonus += CvWString::format(L"%s+%d%%%c %s", szBonus.empty() ? L"" : L", ", getBonus(kCity, aHeritages[iMajority].aYields[i].iPercent), kYield.getChar(), kYield.getDescription());
			}
		}
		if (aHeritages[iMajority].iTrade > 0)
		{
			szBonus += (szBonus.empty() ? L"" : L", ") + gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_TRADE", getTradeModifier(kCity));
		}
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_LEADING", getName(iMajority).GetCString(), szBonus.GetCString()));
		if (pLeader != NULL)
		{
			const CvWString szLeader = pLeader->getName();
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CLAN_CITY", getName(iMajority).GetCString(), szLeader.GetCString(), GC.getDefineINT("MENFOLK_CLAN_BONUS_PERCENT")));
		}
	}
	else if (iMajority == MAJORITY_MIXED)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_MIXED", MIXED_CULTURE_BONUS));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_NO_MAJORITY", MIN_MAJORITY));
	}
	for (int i = CHARACTER_NONE + 1; i < NUM_CHARACTERS; ++i)
	{
		int iNum = 0;
		int iContent = 0;
		for (int j = 0; j < kCity.getPopulation(); ++j)
		{
			const CvUnit* pUnit = kCity.getPopulationUnitByIndex(j);
			if (pUnit != NULL && pUnit->getCharacter() == i)
			{
				++iNum;
				iContent += isContent(kCity, *pUnit) ? 1 : 0;
			}
		}
		if (iNum > 0)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_CHARACTER_COUNT", gDLL->getText(CvString::format("TXT_KEY_MENFOLK_CHARACTER_%sS", aszCharacters[i]).c_str()).GetCString(), iNum, iContent));
		}
	}
	const int iPromised = kCity.getHeritageState(STATE_PROMISE_HERITAGE) - 1;
	const BuildingTypes ePromised = getStateBuilding(kCity, STATE_PROMISE_BUILDING);
	if (iPromised >= 0 && ePromised != NO_BUILDING)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_PROMISED", getName(iPromised).GetCString(), GC.getBuildingInfo(ePromised).getTextKeyWide(), kCity.getHeritageState(STATE_PROMISE_TURNS)));
	}
}
