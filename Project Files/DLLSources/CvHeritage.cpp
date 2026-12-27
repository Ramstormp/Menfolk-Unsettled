#include "CvGameCoreDLL.h"
#include "CvHeritage.h"
#include "CvUniversity.h"
#include "CvUnitAI.h"
#include "CvCityAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvPlot.h"
#include "CvPopupInfo.h"
#include "CvInitCore.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvXMLLoadUtility.h"
#include "CvDLLXMLIFaceBase.h"
#include <algorithm>
#include <cstring>

struct HeritageInfo
{
	HeritageInfo() : iCivilization(NO_CIVILIZATION), iWeight(0), iYear(0), iMoreWeight(0), iMoreYear(0), iTrade(0), iForestWork(0), iPayDiscount(0), iClergyDiscount(0) {}

	CvString szType;
	CvString szText; // the people, + _ONE: one of them
	CvString szCivilization;
	int iCivilization;
	int iWeight; // among those who arrive
	int iYear; // of the first arrivals
	int iMoreWeight; // added to the weight
	int iMoreYear;
	int iTrade; // percent, domestic market
	int iForestWork; // percent
	int iPayDiscount;
	int iClergyDiscount;
	std::vector< std::pair<CvString, int> > aszCarriers; // only of Africans: the weight among those a nation carries, instead of iWeight
	std::vector< std::pair<int, int> > aiCarriers;
	std::vector< std::pair<CvString, int> > aszYields;
	std::vector<CvString> aszWishes;
	std::vector<CvString> aszPeopleWishes;
	std::vector< std::pair<int, int> > aiYields; // of aszYields and aszWishes what exists
	std::vector<int> aiWishes; // building classes
	std::vector<int> aiPeopleWishes; // unit classes
};

// (as read from the XML; the other infos they name may be read later)
static std::vector<HeritageInfo> s_aHeritages;
static bool s_bNamesFound = false;

static const HeritageInfo& getInfo(int iHeritage)
{
	if (!s_bNamesFound)
	{
		for (size_t i = 0; i < s_aHeritages.size(); ++i)
		{
			HeritageInfo& kInfo = s_aHeritages[i];
			kInfo.iCivilization = kInfo.aszCarriers.empty() ? GC.getInfoTypeForString(kInfo.szCivilization.c_str(), true) : NO_CIVILIZATION;
			kInfo.aiCarriers.clear();
			for (size_t j = 0; j < kInfo.aszCarriers.size(); ++j)
			{
				kInfo.aiCarriers.push_back(std::make_pair(GC.getInfoTypeForString(kInfo.aszCarriers[j].first.c_str(), true), kInfo.aszCarriers[j].second));
			}
			kInfo.aiYields.clear();
			for (size_t j = 0; j < kInfo.aszYields.size(); ++j)
			{
				const int iYield = GC.getInfoTypeForString(kInfo.aszYields[j].first.c_str(), true);
				if (iYield >= 0)
				{
					kInfo.aiYields.push_back(std::make_pair(iYield, kInfo.aszYields[j].second));
				}
			}
			kInfo.aiWishes.clear();
			for (size_t j = 0; j < kInfo.aszWishes.size(); ++j)
			{
				const int iClass = GC.getInfoTypeForString(kInfo.aszWishes[j].c_str(), true);
				if (iClass >= 0)
				{
					kInfo.aiWishes.push_back(iClass);
				}
			}
			kInfo.aiPeopleWishes.clear();
			for (size_t j = 0; j < kInfo.aszPeopleWishes.size(); ++j)
			{
				const int iClass = GC.getInfoTypeForString(kInfo.aszPeopleWishes[j].c_str(), true);
				if (iClass >= 0)
				{
					kInfo.aiPeopleWishes.push_back(iClass);
				}
			}
		}
		s_bNamesFound = true;
	}
	static const HeritageInfo kNothing;
	return iHeritage >= 0 && iHeritage < static_cast<int>(s_aHeritages.size()) ? s_aHeritages[iHeritage] : kNothing;
}

// the list <Heritages> of a civilization
void CvHeritage::readXML(CvXMLLoadUtility* pXML, const char* szCivilization)
{
	CvDLLXmlIFaceBase* const pInterface = gDLL->getXMLIFace();
	for (size_t i = s_aHeritages.size(); i > 0; --i) // (if it is read again)
	{
		if (s_aHeritages[i - 1].szCivilization == szCivilization)
		{
			s_aHeritages.erase(s_aHeritages.begin() + i - 1);
		}
	}
	s_bNamesFound = false;
	if (!pInterface->SetToChildByTagName(pXML->GetXML(), "Heritages"))
	{
		return;
	}
	if (pInterface->SetToChildByTagName(pXML->GetXML(), "Heritage"))
	{
		do
		{
			HeritageInfo kInfo;
			char szVal[256];
			kInfo.szCivilization = szCivilization;
			pXML->GetChildXmlValByName(szVal, "HeritageType");
			kInfo.szType = szVal;
			pXML->GetChildXmlValByName(szVal, "Description");
			kInfo.szText = szVal;
			pXML->GetChildXmlValByName(&kInfo.iWeight, "iWeight");
			pXML->GetChildXmlValByName(&kInfo.iYear, "iYear");
			pXML->GetChildXmlValByName(&kInfo.iMoreWeight, "iMoreWeight");
			pXML->GetChildXmlValByName(&kInfo.iMoreYear, "iMoreYear");
			pXML->GetChildXmlValByName(&kInfo.iTrade, "iTradeModifier");
			pXML->GetChildXmlValByName(&kInfo.iForestWork, "iForestWorkModifier");
			pXML->GetChildXmlValByName(&kInfo.iPayDiscount, "iPayDiscount");
			pXML->GetChildXmlValByName(&kInfo.iClergyDiscount, "iClergyDiscount");
			if (pInterface->SetToChildByTagName(pXML->GetXML(), "Carriers"))
			{
				if (pInterface->SetToChildByTagName(pXML->GetXML(), "Carrier"))
				{
					do
					{
						int iWeight = 0;
						pXML->GetChildXmlValByName(szVal, "CarrierType");
						pXML->GetChildXmlValByName(&iWeight, "iWeight");
						kInfo.aszCarriers.push_back(std::make_pair(CvString(szVal), iWeight));
					}
					while (pInterface->LocateNextSiblingNodeByTagName(pXML->GetXML(), "Carrier"));
					pInterface->SetToParent(pXML->GetXML());
				}
				pInterface->SetToParent(pXML->GetXML());
			}
			if (pInterface->SetToChildByTagName(pXML->GetXML(), "YieldModifiers"))
			{
				if (pInterface->SetToChildByTagName(pXML->GetXML(), "YieldModifier"))
				{
					do
					{
						int iPercent = 0;
						pXML->GetChildXmlValByName(szVal, "YieldType");
						pXML->GetChildXmlValByName(&iPercent, "iYield");
						kInfo.aszYields.push_back(std::make_pair(CvString(szVal), iPercent));
					}
					while (pInterface->LocateNextSiblingNodeByTagName(pXML->GetXML(), "YieldModifier"));
					pInterface->SetToParent(pXML->GetXML());
				}
				pInterface->SetToParent(pXML->GetXML());
			}
			if (pInterface->SetToChildByTagName(pXML->GetXML(), "BuildingWishes"))
			{
				if (pInterface->SetToChildByTagName(pXML->GetXML(), "BuildingClassType"))
				{
					do
					{
						pXML->GetXmlVal(szVal);
						kInfo.aszWishes.push_back(CvString(szVal));
					}
					while (pInterface->LocateNextSiblingNodeByTagName(pXML->GetXML(), "BuildingClassType"));
					pInterface->SetToParent(pXML->GetXML());
				}
				pInterface->SetToParent(pXML->GetXML());
			}
			if (pInterface->SetToChildByTagName(pXML->GetXML(), "PeopleWishes"))
			{
				if (pInterface->SetToChildByTagName(pXML->GetXML(), "UnitClassType"))
				{
					do
					{
						pXML->GetXmlVal(szVal);
						kInfo.aszPeopleWishes.push_back(CvString(szVal));
					}
					while (pInterface->LocateNextSiblingNodeByTagName(pXML->GetXML(), "UnitClassType"));
					pInterface->SetToParent(pXML->GetXML());
				}
				pInterface->SetToParent(pXML->GetXML());
			}
			FAssertMsg(s_aHeritages.size() < NUM_HERITAGES, "too many heritages in CIV4CivilizationInfos.xml");
			if (s_aHeritages.size() < NUM_HERITAGES)
			{
				s_aHeritages.push_back(kInfo);
			}
		}
		while (pInterface->LocateNextSiblingNodeByTagName(pXML->GetXML(), "Heritage"));
		pInterface->SetToParent(pXML->GetXML());
	}
	pInterface->SetToParent(pXML->GetXML());
}

// Savegames have the numbers of the heritages and the list of their names, so the XML may change.
// Before there was a list there were these:
static const char* const aszOldHeritages[CvHeritage::NUM_OLD_HERITAGES] = { "HERITAGE_SVEALANNING", "HERITAGE_FINN", "HERITAGE_SCANIAN", "HERITAGE_POMERANIAN",
	"HERITAGE_VASTGOTE", "HERITAGE_DALECARLIAN", "HERITAGE_NORRLANNING", "HERITAGE_WALLOON", "HERITAGE_SMALANNING" };
static std::vector<int> s_aiSaved; // what the numbers of the savegame are now

std::vector<CvWString> CvHeritage::getSaveNames()
{
	std::vector<CvWString> aszNames;
	for (size_t i = 0; i < s_aHeritages.size(); ++i)
	{
		aszNames.push_back(CvWString(s_aHeritages[i].szType));
	}
	return aszNames;
}

void CvHeritage::setSaveNames(std::vector<CvWString> aszNames)
{
	if (aszNames.empty())
	{
		for (int i = 0; i < NUM_OLD_HERITAGES; ++i)
		{
			aszNames.push_back(CvWString(aszOldHeritages[i]));
		}
	}
	s_aiSaved.assign(aszNames.size(), NO_HERITAGE);
	for (size_t i = 0; i < aszNames.size(); ++i)
	{
		for (size_t j = 0; j < s_aHeritages.size(); ++j)
		{
			if (aszNames[i] == CvWString(s_aHeritages[j].szType))
			{
				s_aiSaved[i] = j;
			}
		}
	}
}

int CvHeritage::fromSave(int iHeritage)
{
	return iHeritage < 0 || iHeritage >= FOREIGN_NATION ? iHeritage : iHeritage < static_cast<int>(s_aiSaved.size()) ? s_aiSaved[iHeritage] : NO_HERITAGE;
}

void CvHeritage::convertSavedPeople(std::vector<int>& aiPeople)
{
	for (size_t i = 0; i < aiPeople.size(); ++i)
	{
		aiPeople[i] = fromSave(aiPeople[i]);
	}
}

// what a colony remembers: moods and turns of all heritages first, then the rest, which has not changed
void CvHeritage::convertSavedStates(std::vector<int>& aiStates)
{
	const int iRest = NUM_STATES - STATE_DEMAND_HERITAGE;
	int iPlaces = NUM_HERITAGES;
	if (aiStates.size() == 2 * (NUM_OLD_HERITAGES - 1) + iRest - 1) // before the last of the old ones was added
	{
		iPlaces = NUM_OLD_HERITAGES - 1;
		aiStates.push_back(0);
	}
	else if (aiStates.size() == 2 * NUM_OLD_HERITAGES + iRest - 1) // before the clan towns
	{
		iPlaces = NUM_OLD_HERITAGES;
		aiStates.push_back(0);
	}
	else if (static_cast<int>(aiStates.size()) > iRest && (aiStates.size() - iRest) % 2 == 0) // (NUM_HERITAGES was smaller)
	{
		iPlaces = std::min<int>(NUM_HERITAGES, (aiStates.size() - iRest) / 2);
	}
	else
	{
		aiStates.clear();
		return;
	}
	std::vector<int> aiNew(NUM_STATES, 0);
	for (int i = 0; i < iPlaces; ++i)
	{
		const int iHeritage = fromSave(i);
		if (iHeritage >= 0)
		{
			aiNew[STATE_MOOD + iHeritage] = aiStates[i];
			aiNew[STATE_MOOD_TURNS + iHeritage] = aiStates[iPlaces + i];
		}
	}
	for (int i = 0; i < iRest; ++i)
	{
		aiNew[STATE_DEMAND_HERITAGE + i] = aiStates[2 * iPlaces + i];
	}
	static const int aiWithHeritage[] = { STATE_DEMAND_HERITAGE, STATE_DEMAND_HERITAGE + 1, STATE_PROMISE_HERITAGE, STATE_CLAN };
	for (int i = 0; i < 4; ++i)
	{
		int& iState = aiNew[aiWithHeritage[i]];
		const bool bBefore = iState > 0;
		iState = bBefore ? fromSave(iState - 1) + 1 : 0;
		if (bBefore && iState == 0) // that group is no longer in the XML
		{
			for (int j = STATE_DEMAND_HERITAGE; j <= STATE_PROMISE_TURNS; ++j)
			{
				aiNew[j] = 0;
			}
		}
	}
	aiStates.swap(aiNew);
}

static const int MIN_MAJORITY = 3; // people, and a third of the colony
static const int WAVE_PERCENT = 50; // so many of those who arrive are of the region that people leave at the time
static const int WAVE_TURNS = 20;
static const int MIN_TO_LEAVE = 5; // nobody leaves a smaller colony
static const int MIN_GROUP = 2; // people who can want something
static const int MIXED_CULTURE_BONUS = 10;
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
	return eCivilization != NO_CIVILIZATION && getInfo(iHeritage).iCivilization == eCivilization;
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
	return gDLL->getText(CvString::format("%s%s", getInfo(iHeritage).szText.c_str(), szSuffix).c_str(), iData1, iData2);
}

static bool isEnslaved(const CvUnit& kUnit)
{
	return kUnit.getUnitClassType() == GLOBAL_DEFINE_UNITCLASS_AFRICAN_SLAVE || kUnit.getUnitClassType() == GLOBAL_DEFINE_UNITCLASS_NATIVE_SLAVE;
}

// bFree: only those who may ask for something
static void countPeople(const CvCity& kCity, int aiCount[CvHeritage::NUM_HERITAGES], bool bFree = false)
{
	std::fill(aiCount, aiCount + CvHeritage::NUM_HERITAGES, 0);
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getHeritage() >= 0 && pUnit->getHeritage() < CvHeritage::NUM_HERITAGES && !(bFree && isEnslaved(*pUnit)))
		{
			++aiCount[pUnit->getHeritage()];
		}
	}
}

CvWString CvHeritage::getName(int iHeritage)
{
	return !getInfo(iHeritage).szText.empty() ? getHeritageText(iHeritage, "") : CvWString();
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
		const HeritageInfo& kInfo = getInfo(i);
		if (isOfNation(i, eCivilization) && iYear >= kInfo.iYear)
		{
			aiWeights[i] = std::max(0, kInfo.iWeight + (iYear >= kInfo.iMoreYear ? kInfo.iMoreWeight : 0));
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

bool CvHeritage::isAfrican(int iHeritage)
{
	return !getInfo(iHeritage).aszCarriers.empty();
}

// one of those the ships of the player's nation carry these years
static int chooseAfrican(PlayerTypes ePlayer)
{
	const CivilizationTypes eCivilization = GET_PLAYER(ePlayer).getCivilizationType();
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	int aiWeights[CvHeritage::NUM_HERITAGES] = { 0 };
	int iTotal = 0;
	for (int i = 0; i < CvHeritage::NUM_HERITAGES; ++i)
	{
		const HeritageInfo& kInfo = getInfo(i);
		if (kInfo.aiCarriers.empty() || iYear < kInfo.iYear)
		{
			continue;
		}
		int iWeight = kInfo.iWeight;
		for (size_t j = 0; j < kInfo.aiCarriers.size(); ++j)
		{
			if (kInfo.aiCarriers[j].first == eCivilization)
			{
				iWeight = kInfo.aiCarriers[j].second;
			}
		}
		aiWeights[i] = std::max(0, iWeight + (iYear >= kInfo.iMoreYear ? kInfo.iMoreWeight : 0));
		iTotal += aiWeights[i];
	}
	return iTotal > 0 ? pick(aiWeights, GC.getGameINLINE().getSorenRandNum(iTotal, "Menfolk African heritage")) : CvHeritage::NO_HERITAGE;
}

// a European from across the sea
static int chooseArrival(PlayerTypes ePlayer)
{
	const int iLetters = getLetters(ePlayer);
	if (iLetters != CvHeritage::NO_HERITAGE)
	{
		return iLetters;
	}
	if (GC.getGameINLINE().getSorenRandNum(100, "Menfolk heritage wave") < WAVE_PERCENT)
	{
		return getWave(ePlayer);
	}
	int aiWeights[CvHeritage::NUM_HERITAGES];
	const int iTotal = getArrivals(ePlayer, aiWeights);
	return iTotal > 0 ? pick(aiWeights, GC.getGameINLINE().getSorenRandNum(iTotal, "Menfolk heritage")) : CvHeritage::NO_HERITAGE;
}

// (a new unit is not on the map yet)
void CvHeritage::assign(CvUnit& kUnit, const CvPlot* pPlot)
{
	if (kUnit.getEthnicity() == ETHNICITY_INDIO && hasHeritages(kUnit.getOwnerINLINE()))
	{
		findTribe(kUnit, pPlot);
		return;
	}
	const bool bAfrican = kUnit.getEthnicity() == ETHNICITY_AFRICAN;
	if ((kUnit.getEthnicity() != ETHNICITY_EUROPEAN && !bAfrican) || !hasHeritages(kUnit.getOwnerINLINE()))
	{
		return;
	}
	if (!bAfrican && kUnit.getCharacter() == CHARACTER_UNKNOWN)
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
	if (pCity != NULL && pCity->getOwnerINLINE() == kUnit.getOwnerINLINE() && !(bAfrican && isEnslaved(kUnit))) // (those are bought, not born there)
	{
		countPeople(*pCity, aiWeights);
		for (int i = 0; i < NUM_HERITAGES; ++i)
		{
			if (isAfrican(i) != bAfrican)
			{
				aiWeights[i] = 0;
			}
			iTotal += aiWeights[i];
		}
	}
	if (iTotal == 0) // from across the sea
	{
		kUnit.setHeritage(bAfrican ? chooseAfrican(kUnit.getOwnerINLINE()) : chooseArrival(kUnit.getOwnerINLINE()));
		return;
	}
	kUnit.setHeritage(pick(aiWeights, GC.getGameINLINE().getSorenRandNum(iTotal, "Menfolk heritage")));
}

// ---- who waits on the dock of Europe and on the beach of Africa ----

static const int BEACH_CHANGE_PERCENT = 8; // each turn, for each of the places

static void fillDock(CvPlayer& kPlayer)
{
	if (!kPlayer.isHuman() || !hasHeritages(kPlayer.getID()))
	{
		return;
	}
	kPlayer.m_aiDocksHeritage.resize(kPlayer.CivEffect().getNumUnitsOnDock(), CvHeritage::NO_HERITAGE);
	for (size_t i = 0; i < kPlayer.m_aiDocksHeritage.size(); ++i)
	{
		const UnitTypes eUnit = kPlayer.getDocksNextUnit(i);
		if (kPlayer.m_aiDocksHeritage[i] == CvHeritage::NO_HERITAGE && eUnit != NO_UNIT && GC.getUnitInfo(eUnit).getEthnicity() == ETHNICITY_EUROPEAN)
		{
			kPlayer.m_aiDocksHeritage[i] = chooseArrival(kPlayer.getID());
		}
	}
}

void CvHeritage::removeDock(CvPlayer& kPlayer, int iIndex)
{
	if (iIndex >= 0 && iIndex < static_cast<int>(kPlayer.m_aiDocksHeritage.size()))
	{
		kPlayer.m_aiDocksHeritage.erase(kPlayer.m_aiDocksHeritage.begin() + iIndex);
	}
}

void CvHeritage::leaveDock(CvPlayer& kPlayer, int iIndex, CvUnit* pUnit)
{
	if (iIndex >= 0 && iIndex < static_cast<int>(kPlayer.m_aiDocksHeritage.size()))
	{
		int& iHeritage = kPlayer.m_aiDocksHeritage[iIndex];
		if (iHeritage != NO_HERITAGE && pUnit != NULL && pUnit->getEthnicity() == ETHNICITY_EUROPEAN)
		{
			pUnit->setHeritage(iHeritage);
		}
		iHeritage = NO_HERITAGE;
		fillDock(kPlayer);
	}
}

CvWString CvHeritage::getOneName(int iHeritage)
{
	return !getInfo(iHeritage).szText.empty() ? getHeritageText(iHeritage, "_ONE") : CvWString();
}

CvWString CvHeritage::getHomeText(const CvUnit& kUnit)
{
	return getInfo(kUnit.getHeritage()).szText.empty() ? CvWString() : getHeritageText(kUnit.getHeritage(), "_HOME");
}

CvWString CvHeritage::getDockHelp(const CvPlayer& kPlayer, int iIndex)
{
	const int iHeritage = iIndex >= 0 && iIndex < static_cast<int>(kPlayer.m_aiDocksHeritage.size()) ? kPlayer.m_aiDocksHeritage[iIndex] : NO_HERITAGE;
	const CvWString szName = getOneName(iHeritage);
	if (szName.empty())
	{
		return szName;
	}
	CvWString szText = gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", szName.GetCString());
	szText += L"\n" + getHeritageText(iHeritage, "_HOME");
	return szText;
}

static void fillBeach(CvPlayer& kPlayer)
{
	if (!kPlayer.isHuman() || !hasHeritages(kPlayer.getID()))
	{
		return;
	}
	kPlayer.m_aiBeachHeritage.resize(CvHeritage::NUM_BEACH_PLACES, CvHeritage::NO_HERITAGE);
	for (int i = 0; i < CvHeritage::NUM_BEACH_PLACES; ++i)
	{
		if (kPlayer.m_aiBeachHeritage[i] == CvHeritage::NO_HERITAGE)
		{
			kPlayer.m_aiBeachHeritage[i] = chooseAfrican(kPlayer.getID());
		}
	}
}

UnitTypes CvHeritage::getBeachUnit(const CvPlayer& kPlayer)
{
	return kPlayer.getUnitType(GLOBAL_DEFINE_UNITCLASS_AFRICAN_SLAVE);
}

bool CvHeritage::isForSale(const CvPlayer& kPlayer, int iPlace)
{
	const UnitTypes eUnit = getBeachUnit(kPlayer);
	return iPlace >= 0 && iPlace < static_cast<int>(kPlayer.m_aiBeachHeritage.size()) && isAfrican(kPlayer.m_aiBeachHeritage[iPlace])
		&& eUnit != NO_UNIT && kPlayer.canTradeWithAfrica() && kPlayer.getAfricaUnitBuyPrice(eUnit) >= 0;
}

CvWString CvHeritage::getBeachHelp(const CvPlayer& kPlayer, int iPlace)
{
	if (!isForSale(kPlayer, iPlace))
	{
		return CvWString();
	}
	const UnitTypes eUnit = getBeachUnit(kPlayer);
	const int iHeritage = kPlayer.m_aiBeachHeritage[iPlace];
	CvWString szText = GC.getUnitInfo(eUnit).getDescription();
	szText += L"\n" + gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", getOneName(iHeritage).GetCString());
	szText += L"\n" + getHeritageText(iHeritage, "_HOME");
	szText += L"\n" + gDLL->getText("TXT_KEY_MISC_HURRY_GOLD", kPlayer.getAfricaUnitBuyPrice(eUnit));
	return szText;
}

void CvHeritage::leaveBeach(CvPlayer& kPlayer, int iPlace, CvUnit& kUnit)
{
	if (iPlace >= 0 && iPlace < static_cast<int>(kPlayer.m_aiBeachHeritage.size()) && isAfrican(kPlayer.m_aiBeachHeritage[iPlace]))
	{
		kUnit.setHeritage(kPlayer.m_aiBeachHeritage[iPlace]);
		kPlayer.m_aiBeachHeritage[iPlace] = NO_HERITAGE;
		fillBeach(kPlayer);
	}
}

int CvHeritage::getClergyDiscount(const CvUnit& kUnit)
{
	return getInfo(kUnit.getHeritage()).iClergyDiscount;
}

void CvHeritage::inherit(CvUnit& kUnit, const CvUnit& kFrom)
{
	kUnit.setHeritage(kFrom.getHeritage());
	if (kUnit.getHeritage() == NO_HERITAGE && kFrom.getEthnicity() == ETHNICITY_EUROPEAN)
	{
		setNation(kUnit, kFrom.getOwnerINLINE());
	}
}

void CvHeritage::setNation(CvUnit& kUnit, PlayerTypes eFrom)
{
	if (eFrom == NO_PLAYER || kUnit.getEthnicity() != ETHNICITY_EUROPEAN)
	{
		return;
	}
	const CivilizationTypes eCivilization = GET_PLAYER(eFrom).getCivilizationType();
	if (eCivilization == NO_CIVILIZATION || eCivilization == GET_PLAYER(kUnit.getOwnerINLINE()).getCivilizationType() || !GC.getCivilizationInfo(eCivilization).isPlayable())
	{
		return;
	}
	kUnit.setHeritage(FOREIGN_NATION + eCivilization);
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
		int iMood = bAny && !isEnslaved(*pUnit) ? aiMoods[pUnit->getHeritage()] : 0; // (nobody promised them anything)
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
		const std::vector< std::pair<int, int> >& aiYields = getInfo(iMajority).aiYields;
		for (size_t i = 0; i < aiYields.size(); ++i)
		{
			if (aiYields[i].first == eYield)
			{
				iModifier += getBonus(kCity, aiYields[i].second);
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
	return iMajority >= 0 ? getBonus(kCity, getInfo(iMajority).iTrade) : 0;
}

int CvHeritage::getWorkModifier(const CvUnit& kUnit)
{
	const int iForestWork = getInfo(kUnit.getHeritage()).iForestWork;
	if (iForestWork == 0)
	{
		return 0;
	}
	const CvPlot* pPlot = kUnit.plot();
	if (pPlot == NULL || pPlot->getFeatureType() == NO_FEATURE)
	{
		return 0;
	}
	return strstr(GC.getFeatureInfo(pPlot->getFeatureType()).getType(), "FOREST") != NULL ? iForestWork : 0;
}

int CvHeritage::getPayDiscount(const CvUnit& kUnit)
{
	return getInfo(kUnit.getHeritage()).iPayDiscount;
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

static BuildingTypes getWishBuilding(int iWish)
{
	const int iBuilding = iWish - 1;
	return iBuilding >= 0 && iBuilding < GC.getNumBuildingInfos() ? (BuildingTypes)iBuilding : NO_BUILDING;
}

// (conceptual: a larger building of the same kind will do)
static bool isBuilt(const CvCity& kCity, BuildingTypes eBuilding)
{
	return kCity.isHasBuilding(eBuilding) || kCity.isHasConceptualBuilding(eBuilding);
}

// A wish is a building + 1, or a master of some trade: PERSON_WISH + his unit class. 0: none
static const int PERSON_WISH = 1000;

static UnitTypes getWishUnit(const CvCity& kCity, int iWish)
{
	const int iClass = iWish - PERSON_WISH;
	return iClass >= 0 && iClass < GC.getNumUnitClassInfos() ? (UnitTypes)GC.getCivilizationInfo(kCity.getCivilizationType()).getCivilizationUnits((UnitClassTypes)iClass) : NO_UNIT;
}

static bool isWish(const CvCity& kCity, int iWish)
{
	return getWishBuilding(iWish) != NO_BUILDING || getWishUnit(kCity, iWish) != NO_UNIT;
}

static const wchar* getWishText(const CvCity& kCity, int iWish)
{
	const UnitTypes eUnit = getWishUnit(kCity, iWish);
	return eUnit != NO_UNIT ? GC.getUnitInfo(eUnit).getTextKeyWide() : GC.getBuildingInfo(getWishBuilding(iWish)).getTextKeyWide();
}

int CvHeritage::getPromiseTurnsLeft(const CvCity& kCity)
{
	const int iPromised = kCity.getHeritageState(STATE_PROMISE_HERITAGE) - 1;
	if (iPromised < 0 || iPromised >= NUM_HERITAGES || !isWish(kCity, kCity.getHeritageState(STATE_PROMISE_BUILDING)))
	{
		return 0;
	}
	return std::max(1, kCity.getHeritageState(STATE_PROMISE_TURNS));
}

CvWString CvHeritage::getPromiseText(const CvCity& kCity, int iForm)
{
	const int iTurns = getPromiseTurnsLeft(kCity);
	if (iTurns <= 0)
	{
		return CvWString();
	}
	const char* const szKey = iForm == 0 ? "TXT_KEY_MENFOLK_PROMISE_LINE" : iForm == 1 ? "TXT_KEY_MENFOLK_PROMISE_SHORT" : "TXT_KEY_MENFOLK_PROMISE_HELP";
	return gDLL->getText(szKey, getName(kCity.getHeritageState(STATE_PROMISE_HERITAGE) - 1).GetCString(),
		getWishText(kCity, kCity.getHeritageState(STATE_PROMISE_BUILDING)), iTurns, kCity.getNameKey());
}

// is one of that trade among the people of the colony
static bool isLivingHere(const CvCity& kCity, int iUnitClass)
{
	for (int i = 0; i < kCity.getPopulation(); ++i)
	{
		const CvUnit* const pUnit = kCity.getPopulationUnitByIndex(i);
		if (pUnit != NULL && pUnit->getUnitClassType() == iUnitClass)
		{
			return true;
		}
	}
	return false;
}

static bool isGranted(const CvCity& kCity, int iWish)
{
	const BuildingTypes eBuilding = getWishBuilding(iWish);
	return eBuilding != NO_BUILDING ? isBuilt(kCity, eBuilding) : isLivingHere(kCity, iWish - PERSON_WISH);
}

// is there a house in the colony where he can follow his trade
static bool hasWorkplace(const CvCity& kCity, UnitTypes eUnit)
{
	const CvUnitInfo& kUnit = GC.getUnitInfo(eUnit);
	for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
	{
		const CvProfessionInfo& kProfession = GC.getProfessionInfo((ProfessionTypes)i);
		if (!kProfession.isCitizen() || kProfession.isWorkPlot())
		{
			continue;
		}
		for (int j = 0; j < kProfession.getNumYieldsProduced(); ++j)
		{
			const int iYield = kProfession.getYieldsProduced(j);
			if (iYield >= 0 && kUnit.getYieldModifier(iYield) > 0 && kCity.getNumProfessionBuildingSlots((ProfessionTypes)i) > 0)
			{
				return true;
			}
		}
	}
	return false;
}

// only those who can be hired in Europe
static int findPersonWish(const CvCity& kCity, int iHeritage, int iNotThis)
{
	std::vector<int> aiWishes;
	const std::vector<int>& aiClasses = getInfo(iHeritage).aiPeopleWishes;
	for (size_t i = 0; i < aiClasses.size(); ++i)
	{
		const int iWish = PERSON_WISH + aiClasses[i];
		const UnitTypes eUnit = getWishUnit(kCity, iWish);
		if (eUnit != NO_UNIT && iWish != iNotThis && GC.getUnitInfo(eUnit).getEuropeCost() > 0 && !isGranted(kCity, iWish) && hasWorkplace(kCity, eUnit))
		{
			aiWishes.push_back(iWish);
		}
	}
	return aiWishes.empty() ? 0 : aiWishes[GC.getGameINLINE().getSorenRandNum(aiWishes.size(), "Menfolk heritage person")];
}

static int findBuildingWish(const CvCity& kCity, int iHeritage, BuildingTypes eNotThis)
{
	std::vector<BuildingTypes> aeWishes;
	const CvCivilizationInfo& kCivilization = GC.getCivilizationInfo(kCity.getCivilizationType());
	const std::vector<int>& aiWishes = getInfo(iHeritage).aiWishes;
	for (size_t i = 0; i < aiWishes.size(); ++i)
	{
		const BuildingTypes eBuilding = (BuildingTypes)kCivilization.getCivilizationBuildings((BuildingClassTypes)aiWishes[i]);
		if (eBuilding == NO_BUILDING || eBuilding == eNotThis || isBuilt(kCity, eBuilding) || kCity.getFirstBuildingOrder(eBuilding) != -1)
		{
			continue;
		}
		if (kCity.canConstruct(eBuilding) && kCity.getProductionTurnsLeft(eBuilding, 0) <= MAX_BUILD_TURNS)
		{
			aeWishes.push_back(eBuilding);
		}
	}
	return aeWishes.empty() ? 0 : aeWishes[GC.getGameINLINE().getSorenRandNum(aeWishes.size(), "Menfolk heritage wish")] + 1;
}

// the AI is asked for buildings only, it would not send for anybody
static int findWish(const CvCity& kCity, int iHeritage, int iNotThis)
{
	int iWish = 0;
	const bool bPerson = kCity.isHuman() && GC.getGameINLINE().getSorenRandNum(100, "Menfolk heritage kind") < GC.getDefineINT("MENFOLK_HERITAGE_PEOPLE_PERCENT");
	if (bPerson)
	{
		iWish = findPersonWish(kCity, iHeritage, iNotThis);
	}
	if (iWish == 0)
	{
		iWish = findBuildingWish(kCity, iHeritage, getWishBuilding(iNotThis));
	}
	if (iWish == 0 && !bPerson && kCity.isHuman())
	{
		iWish = findPersonWish(kCity, iHeritage, iNotThis);
	}
	return iWish;
}

static void ask(const CvCity& kCity)
{
	gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_HERITAGE, kCity.getID()), kCity.getOwnerINLINE());
}

static bool createDemand(CvCity& kCity)
{
	int aiCount[CvHeritage::NUM_HERITAGES];
	countPeople(kCity, aiCount, true);
	int iFound = 0;
	int iFirst = 0;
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
		const int iWish = findWish(kCity, iBest, iFirst);
		if (iWish != 0)
		{
			kCity.setHeritageState(CvHeritage::STATE_DEMAND_HERITAGE + iFound, iBest + 1);
			kCity.setHeritageState(CvHeritage::STATE_DEMAND_BUILDING + iFound, iWish);
			iFirst = iWish;
			++iFound;
		}
	}
	return iFound > 0;
}

// somebody of the group whose promise was broken moves to another colony, best to one with many of the same people
// a human takes them there himself: they only leave their work and wait in the town. Those of the AI are there at once, it would put them to work again
static void goTo(CvUnit& kUnit, const CvCity& kFrom, const CvCity& kTo)
{
	if (!kFrom.isHuman())
	{
		kUnit.jumpTo(kTo.coord());
	}
}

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
		if (pLoopUnit != NULL && pLoopUnit->getHeritage() == iHeritage && !isEnslaved(*pLoopUnit) && pLoopUnit->canHaveProfession(eProfession, false))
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
				goTo(*pUnit, kCity, *pBestCity);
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
			&& pUnit->getCharacter() != CvHeritage::CHARACTER_NONCONFORMIST && !isEnslaved(*pUnit) && !pUnit->isColonistLocked() && pUnit->canHaveProfession(eProfession, false))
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
		goTo(*pUnit, kCity, kNewHome);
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
				if (pUnit != NULL && pUnit->getHeritage() == iMajority && !isEnslaved(*pUnit) && (pUnit->getCharacter() == CvHeritage::CHARACTER_NONE || CvHeritage::isAfrican(iMajority)))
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

// what was asked and what we answered, for the event log (major events stay in it for good)
static void logAnswer(const CvCity& kCity, const char* szKey, int iHeritage, int iWish)
{
	if (kCity.isHuman() && iHeritage >= 0 && isWish(kCity, iWish))
	{
		gDLL->UI().addPlayerMessage(kCity.getOwnerINLINE(), true, GC.getEVENT_MESSAGE_TIME(), gDLL->getText(CvString::format("%s%s", szKey, iWish >= PERSON_WISH ? "_PERSON" : "").c_str(), CvHeritage::getName(iHeritage).GetCString(),
			kCity.getNameKey(), getWishText(kCity, iWish)), kCity.coord(), NULL, MESSAGE_TYPE_MAJOR_EVENT);
	}
}

// the turns we have to keep our word (a poor colony gets the time it needs)
static int getPromiseTurns(const CvCity& kCity, int iWish)
{
	const BuildingTypes eBuilding = getWishBuilding(iWish);
	if (eBuilding == NO_BUILDING)
	{
		return GC.getDefineINT("MENFOLK_HERITAGE_PROMISE");
	}
	const int iTurns = std::max(GC.getDefineINT("MENFOLK_HERITAGE_PROMISE"), kCity.getProductionTurnsLeft(eBuilding, 0) * 3);
	return std::min(iTurns, MAX_BUILD_TURNS * 3);
}

void CvHeritage::answer(CvCity& kCity, int iChoice)
{
	if (kCity.getHeritageState(STATE_DEMAND_HERITAGE) == 0)
	{
		return; // (answered already)
	}
	int aiHeritages[2];
	int aiWishes[2];
	for (int i = 0; i < 2; ++i)
	{
		aiHeritages[i] = kCity.getHeritageState(STATE_DEMAND_HERITAGE + i) - 1;
		aiWishes[i] = kCity.getHeritageState(STATE_DEMAND_BUILDING + i);
	}
	const bool bPromise = (iChoice == 0 || iChoice == 1) && aiHeritages[iChoice] >= 0 && isWish(kCity, aiWishes[iChoice]);
	clearDemand(kCity);
	for (int i = 0; i < 2; ++i)
	{
		if (!bPromise || i != iChoice)
		{
			setMood(kCity, aiHeritages[i], getMood(kCity, aiHeritages[i], MOOD_REFUSED), MOOD_REFUSED_TURNS);
			logAnswer(kCity, "TXT_KEY_MENFOLK_HERITAGE_LOG_REFUSED", aiHeritages[i], aiWishes[i]);
		}
	}
	if (bPromise)
	{
		const int iWish = aiWishes[iChoice];
		const BuildingTypes eBuilding = getWishBuilding(iWish);
		logAnswer(kCity, "TXT_KEY_MENFOLK_HERITAGE_LOG_PROMISED", aiHeritages[iChoice], iWish);
		kCity.setHeritageState(STATE_PROMISE_HERITAGE, aiHeritages[iChoice] + 1);
		kCity.setHeritageState(STATE_PROMISE_BUILDING, iWish);
		kCity.setHeritageState(STATE_PROMISE_TURNS, getPromiseTurns(kCity, iWish));
		if (eBuilding != NO_BUILDING && kCity.getFirstBuildingOrder(eBuilding) == -1 && kCity.canConstruct(eBuilding))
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
			gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_WAVE", szName.GetCString()), NULL, MESSAGE_TYPE_MAJOR_EVENT);
		}
	}
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	fillDock(kPlayer);
	for (size_t i = 0; i < kPlayer.m_aiBeachHeritage.size() && kPlayer.isHuman(); ++i)
	{
		if (GC.getGameINLINE().getSorenRandNum(100, "Menfolk beach") < BEACH_CHANGE_PERCENT)
		{
			kPlayer.m_aiBeachHeritage[i] = NO_HERITAGE; // sold to somebody else
		}
	}
	fillBeach(kPlayer);
	// those of games that began without it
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
		const int iWish = kCity.getHeritageState(STATE_PROMISE_BUILDING);
		const int iTurns = kCity.getHeritageState(STATE_PROMISE_TURNS) - 1;
		if (!isWish(kCity, iWish))
		{
			clearPromise(kCity);
		}
		else if (isGranted(kCity, iWish))
		{
			clearPromise(kCity);
			setMood(kCity, iPromised, getMood(kCity, iPromised, MOOD_KEPT), MOOD_KEPT_TURNS);
			sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_KEPT", getName(iPromised).GetCString(), kCity.getNameKey(), getWishText(kCity, iWish)), true);
		}
		else if (iTurns <= 0)
		{
			clearPromise(kCity);
			setMood(kCity, iPromised, getMood(kCity, iPromised, MOOD_BROKEN), MOOD_BROKEN_TURNS);
			sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_BROKEN", getName(iPromised).GetCString(), kCity.getNameKey(), getWishText(kCity, iWish)), false);
			leave(kCity, iPromised);
		}
		else
		{
			kCity.setHeritageState(STATE_PROMISE_TURNS, iTurns);
			if (iTurns == 5)
			{
				sendMessage(kCity, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_WAITING", getName(iPromised).GetCString(), kCity.getNameKey(), getWishText(kCity, iWish), iTurns), false);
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
			int iBestTurns = GC.getDefineINT("MENFOLK_HERITAGE_PROMISE") / 2;
			for (int i = 0; i < 2; ++i)
			{
				const BuildingTypes eBuilding = getWishBuilding(kCity.getHeritageState(STATE_DEMAND_BUILDING + i));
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
	countPeople(*pCity, aiCount, true);
	int aiHeritages[2];
	int aiWishes[2];
	for (int i = 0; i < 2; ++i)
	{
		aiHeritages[i] = pCity->getHeritageState(STATE_DEMAND_HERITAGE + i) - 1;
		aiWishes[i] = pCity->getHeritageState(STATE_DEMAND_BUILDING + i);
		if (aiHeritages[i] >= 0 && isWish(*pCity, aiWishes[i]))
		{
			if (!szBody.empty())
			{
				szBody += L"\n";
			}
			szBody += gDLL->getText(aiWishes[i] >= PERSON_WISH ? "TXT_KEY_MENFOLK_HERITAGE_WANTS_PERSON" : "TXT_KEY_MENFOLK_HERITAGE_WANTS", getName(aiHeritages[i]).GetCString(), getWishText(*pCity, aiWishes[i]), aiCount[aiHeritages[i]], getWork(*pCity, aiHeritages[i]).GetCString());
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
		if (aiHeritages[i] >= 0 && isWish(*pCity, aiWishes[i]))
		{
			const UnitTypes eUnit = getWishUnit(*pCity, aiWishes[i]);
			const char* const szButton = eUnit != NO_UNIT ? GC.getUnitInfo(eUnit).getButton() : GC.getBuildingInfo(getWishBuilding(aiWishes[i])).getButton();
			pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_PROMISE", getName(aiHeritages[i]).GetCString(), getWishText(*pCity, aiWishes[i]), getPromiseTurns(*pCity, aiWishes[i])), szButton, i);
		}
	}
	pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_REFUSE"), NULL, 2);
	pInterface->popupLaunch(pPopup, false, POPUPSTATE_IMMEDIATE);
	return true;
}

// ---- the tribe of a converted native, stored like the nation of a foreigner ----

void CvHeritage::setTribe(CvUnit& kUnit, PlayerTypes eTribe)
{
	if (eTribe != NO_PLAYER && kUnit.getEthnicity() == ETHNICITY_INDIO && GET_PLAYER(eTribe).isNative())
	{
		kUnit.setHeritage(FOREIGN_NATION + GET_PLAYER(eTribe).getCivilizationType());
	}
}

PlayerTypes CvHeritage::getTribe(const CvUnit& kUnit)
{
	for (int i = 0; i < MAX_PLAYERS && kUnit.getHeritage() >= FOREIGN_NATION; ++i)
	{
		const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
		if (kPlayer.isAlive() && kPlayer.isNative() && FOREIGN_NATION + kPlayer.getCivilizationType() == kUnit.getHeritage())
		{
			return kPlayer.getID();
		}
	}
	return NO_PLAYER;
}

// if nobody told us: from the nearest village, else from the tribe where most of our missions are
void CvHeritage::findTribe(CvUnit& kUnit, const CvPlot* pPlot)
{
	if (kUnit.getHeritage() != NO_HERITAGE)
	{
		return;
	}
	PlayerTypes eBest = NO_PLAYER;
	int iMost = 0;
	int iNearest = MAX_INT;
	for (int i = 0; i < MAX_PLAYERS; ++i)
	{
		const CvPlayer& kPlayer = GET_PLAYER((PlayerTypes)i);
		if (!kPlayer.isAlive() || !kPlayer.isNative())
		{
			continue;
		}
		int iMissions = 0;
		int iLoop;
		for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
		{
			if (pPlot != NULL)
			{
				const int iDistance = plotDistance(pPlot->getX_INLINE(), pPlot->getY_INLINE(), pCity->getX_INLINE(), pCity->getY_INLINE());
				if (iDistance < iNearest)
				{
					iNearest = iDistance;
					eBest = kPlayer.getID();
				}
			}
			else if (pCity->getMissionaryPlayer() == kUnit.getOwnerINLINE())
			{
				++iMissions;
			}
		}
		if (iMissions > iMost)
		{
			iMost = iMissions;
			eBest = kPlayer.getID();
		}
	}
	setTribe(kUnit, eBest);
}

int CvHeritage::getMissionBonus(const CvUnit& kUnit, PlayerTypes eTribe)
{
	return eTribe != NO_PLAYER && CvUniversity::isClergy(kUnit.getUnitType()) && getTribe(kUnit) == eTribe ? GC.getDefineINT("MENFOLK_NATIVE_PRIEST_BONUS") : 0;
}

CvWString CvHeritage::getEthnicityHelp(const CvUnit& kUnit)
{
	if (kUnit.getHeritage() >= FOREIGN_NATION)
	{
		const int iCivilization = kUnit.getHeritage() - FOREIGN_NATION;
		return iCivilization < GC.getNumCivilizationInfos() ? gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", GC.getCivilizationInfo((CivilizationTypes)iCivilization).getAdjective()) : CvWString();
	}
	if (kUnit.getEthnicity() == ETHNICITY_INDIO && GET_PLAYER(kUnit.getOwnerINLINE()).isNative())
	{
		return gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", GC.getCivilizationInfo(GET_PLAYER(kUnit.getOwnerINLINE()).getCivilizationType()).getAdjective());
	}
	if (getInfo(kUnit.getHeritage()).szText.empty())
	{
		return CvWString();
	}
	return gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_ETHNICITY", getHeritageText(kUnit.getHeritage(), "_ONE").GetCString());
}

void CvHeritage::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const int iForestWork = getInfo(kUnit.getHeritage()).iForestWork;
	if (iForestWork > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_FORESTS", iForestWork));
	}
	if (getPayDiscount(kUnit) > 0)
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
		const std::vector< std::pair<int, int> >& aiYields = getInfo(iMajority).aiYields;
		for (size_t i = 0; i < aiYields.size(); ++i)
		{
			const CvYieldInfo& kYield = GC.getYieldInfo((YieldTypes)aiYields[i].first);
			szBonus += CvWString::format(L"%s+%d%%%c %s", szBonus.empty() ? L"" : L", ", getBonus(kCity, aiYields[i].second), kYield.getChar(), kYield.getDescription());
		}
		if (getInfo(iMajority).iTrade > 0)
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
	const int iWish = kCity.getHeritageState(STATE_PROMISE_BUILDING);
	if (iPromised >= 0 && isWish(kCity, iWish))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_HERITAGE_PROMISED", getName(iPromised).GetCString(), getWishText(kCity, iWish), kCity.getHeritageState(STATE_PROMISE_TURNS)));
	}
}
