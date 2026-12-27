#include "CvGameCoreDLL.h"
#include "CvInventions.h"
#include "CvTactics.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvCity.h"
#include "CvUnit.h"
#include "CvPopupInfo.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <algorithm>

static const int TENTHS = 10; // the points are saved in tenths
static const int MAX_CHANCE = 500; // of 10000
static const int RARE_YEARS = 60; // so long before the year of the building it is as good as impossible
static const int FORECAST_TURNS = 30; // for the words in the overview
static const int MAX_SHOWN = 8;

static int getNumber(const char* szKey)
{
	return GC.getDefineINT(CvString::format("MENFOLK_INVENTION_%s", szKey).c_str());
}

static int getSpeedPercent()
{
	return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent());
}

static void addYield(std::vector<YieldTypes>& aeYields, int iYield)
{
	const YieldTypes eYield = static_cast<YieldTypes>(iYield);
	if (iYield >= 0 && iYield < NUM_CARGO_YIELD_TYPES && eYield != YIELD_FOOD && eYield != YIELD_LUMBER && std::find(aeYields.begin(), aeYields.end(), eYield) == aeYields.end())
	{
		aeYields.push_back(eYield);
	}
}

const std::vector<CvInventions::Trade>& CvInventions::getTrades()
{
	static std::vector<Trade> s_aTrades;
	static bool s_bRead = false;
	if (s_bRead)
	{
		return s_aTrades;
	}
	s_bRead = true;

	std::vector<YieldTypes> aeMade; // in any workshop
	for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
	{
		const CvProfessionInfo& kProfession = GC.getProfessionInfo(static_cast<ProfessionTypes>(i));
		for (int j = 0; j < kProfession.getNumYieldsProduced() && kProfession.isCitizen() && !kProfession.isWorkPlot(); ++j)
		{
			addYield(aeMade, kProfession.getYieldsProduced(j));
		}
	}

	for (int iBuilding = 0; iBuilding < GC.getNumBuildingInfos(); ++iBuilding)
	{
		const CvBuildingInfo& kBuilding = GC.getBuildingInfo(static_cast<BuildingTypes>(iBuilding));
		if (!kBuilding.isInvention() || kBuilding.getSpecialBuildingType() == NO_SPECIALBUILDING)
		{
			continue;
		}
		Trade kTrade;
		kTrade.eBuilding = static_cast<BuildingTypes>(iBuilding);
		kTrade.eWorkshop = NO_BUILDINGCLASS;
		kTrade.iSpecialBuilding = kBuilding.getSpecialBuildingType();
		for (int i = 0; i < GC.getNumBuildingInfos(); ++i)
		{
			const CvBuildingInfo& kOther = GC.getBuildingInfo(static_cast<BuildingTypes>(i));
			if (kOther.getSpecialBuildingType() == kTrade.iSpecialBuilding && kOther.getSpecialBuildingPriority() == kBuilding.getSpecialBuildingPriority() - 1)
			{
				kTrade.eWorkshop = static_cast<BuildingClassTypes>(kOther.getBuildingClassType());
				break;
			}
		}
		for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
		{
			const CvProfessionInfo& kProfession = GC.getProfessionInfo(static_cast<ProfessionTypes>(i));
			if (kProfession.getSpecialBuilding() != kTrade.iSpecialBuilding)
			{
				continue;
			}
			for (int j = 0; j < kProfession.getNumYieldsProduced(); ++j)
			{
				bool bUsed = false; // the cattle of the dairy is not made there
				for (int k = 0; k < kProfession.getNumYieldsConsumed(); ++k)
				{
					bUsed = bUsed || kProfession.getYieldsConsumed(k) == kProfession.getYieldsProduced(j);
				}
				if (!bUsed)
				{
					addYield(kTrade.aeGoods, kProfession.getYieldsProduced(j));
				}
			}
			for (int j = 0; j < kProfession.getNumYieldsConsumed(); ++j)
			{
				const YieldTypes eYield = static_cast<YieldTypes>(kProfession.getYieldsConsumed(j));
				if (std::find(aeMade.begin(), aeMade.end(), eYield) == aeMade.end())
				{
					addYield(kTrade.aeRaw, eYield);
				}
			}
		}
		s_aTrades.push_back(kTrade);
	}
	return s_aTrades;
}

bool CvInventions::isActive(const CvPlayer& kPlayer)
{
	static const bool s_bActive = GC.getDefineINT("MENFOLK_INVENTIONS") != 0;
	return s_bActive && kPlayer.isColonialNation();
}

bool CvInventions::isNeeded(const CvPlayer& kPlayer, BuildingTypes eBuilding)
{
	const CvBuildingInfo& kBuilding = GC.getBuildingInfo(eBuilding);
	return kBuilding.isInvention() && kBuilding.getSpecialBuildingType() != NO_SPECIALBUILDING && isActive(kPlayer);
}

bool CvInventions::isInvented(const CvPlayer& kPlayer, BuildingTypes eBuilding)
{
	return kPlayer.m_em_iInventionCity.get(eBuilding) != 0;
}

int CvInventions::getTownBonus(const CvCity& kCity, BuildingTypes eBuilding)
{
	return GC.getBuildingInfo(eBuilding).isInvention() && GET_PLAYER(kCity.getOwnerINLINE()).m_em_iInventionCity.get(eBuilding) == kCity.getID() + 1 ? getNumber("TOWN_BONUS") : 0;
}

// ---- the points ----

bool CvInventions::isWorker(const CvUnit& kUnit, const Trade& kTrade, bool& bMaster)
{
	if (kUnit.getProfession() == NO_PROFESSION || GC.getProfessionInfo(kUnit.getProfession()).getSpecialBuilding() != kTrade.iSpecialBuilding)
	{
		return false;
	}
	bMaster = GC.getProfessionInfo(kUnit.getProfession()).LbD_getExpert() == kUnit.getUnitClassType();
	return true;
}

bool CvInventions::hasWorkshop(const CvCity& kCity, const Trade& kTrade)
{
	if (kTrade.eWorkshop == NO_BUILDINGCLASS)
	{
		return false;
	}
	const BuildingTypes eWorkshop = GC.getCivilizationInfo(kCity.getCivilizationType()).getCivilizationBuildings(kTrade.eWorkshop);
	return eWorkshop != NO_BUILDING && kCity.isHasConceptualBuilding(eWorkshop);
}

CvInventions::Work CvInventions::getWork(const CvPlayer& kPlayer, const Trade& kTrade)
{
	Work kWork = { 0, 0, 0, NULL, NULL };
	int iMost = 0;
	int iLoop;
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		int iHere = 0;
		CvUnit* pBest = NULL;
		bool bBestMaster = false;
		for (int i = 0; i < pCity->getPopulation(); ++i)
		{
			CvUnit* const pUnit = pCity->getPopulationUnitByIndex(i);
			bool bMaster = false;
			if (pUnit != NULL && isWorker(*pUnit, kTrade, bMaster))
			{
				++kWork.iWorkers;
				kWork.iMasters += bMaster ? 1 : 0;
				iHere += bMaster ? 2 : 1;
				if (pBest == NULL || (bMaster && !bBestMaster))
				{
					pBest = pUnit;
					bBestMaster = bMaster;
				}
			}
		}
		kWork.iWorkshops += hasWorkshop(*pCity, kTrade) ? 1 : 0;
		if (iHere > iMost)
		{
			iMost = iHere;
			kWork.pCity = pCity;
			kWork.pUnit = pBest;
		}
	}
	return kWork;
}

void CvInventions::doCityTurn(const CvCity& kCity, const int* aiProduced)
{
	CvPlayer& kPlayer = GET_PLAYER(kCity.getOwnerINLINE());
	if (!isActive(kPlayer))
	{
		return;
	}
	const std::vector<Trade>& aTrades = getTrades();
	for (uint iTrade = 0; iTrade < aTrades.size(); ++iTrade)
	{
		const Trade& kTrade = aTrades[iTrade];
		if (isInvented(kPlayer, kTrade.eBuilding))
		{
			continue;
		}
		int iTenths = 0;
		for (int i = 0; i < kCity.getPopulation(); ++i)
		{
			const CvUnit* const pUnit = kCity.getPopulationUnitByIndex(i);
			bool bMaster = false;
			if (pUnit != NULL && isWorker(*pUnit, kTrade, bMaster))
			{
				iTenths += bMaster ? 2 * TENTHS : TENTHS;
			}
		}
		if (iTenths == 0)
		{
			continue;
		}
		for (uint i = 0; i < kTrade.aeGoods.size(); ++i)
		{
			iTenths += std::max(0, aiProduced[kTrade.aeGoods[i]]) * TENTHS / std::max(1, getNumber("GOODS"));
		}
		if (hasWorkshop(kCity, kTrade))
		{
			iTenths += TENTHS;
		}
		iTenths += iTenths * range(aiProduced[YIELD_EDUCATION] * 2, 0, 50) / 100;
		kPlayer.m_em_iInventionPoints.add(kTrade.eBuilding, iTenths);
	}
}

void CvInventions::onSold(CvPlayer& kPlayer, YieldTypes eYield, int iAmount)
{
	if (iAmount <= 0 || !isActive(kPlayer))
	{
		return;
	}
	const int iPerPoint = std::max(1, getNumber("SOLD"));
	const std::vector<Trade>& aTrades = getTrades();
	for (uint i = 0; i < aTrades.size(); ++i)
	{
		const Trade& kTrade = aTrades[i];
		if (isInvented(kPlayer, kTrade.eBuilding))
		{
			continue;
		}
		int iTenths = 0;
		if (std::find(kTrade.aeGoods.begin(), kTrade.aeGoods.end(), eYield) != kTrade.aeGoods.end())
		{
			iTenths = iAmount * TENTHS / iPerPoint;
		}
		else if (std::find(kTrade.aeRaw.begin(), kTrade.aeRaw.end(), eYield) != kTrade.aeRaw.end())
		{
			iTenths = iAmount * TENTHS / iPerPoint / 2;
		}
		if (iTenths > 0)
		{
			kPlayer.m_em_iInventionPoints.add(kTrade.eBuilding, iTenths);
		}
	}
}

// ---- the chance ----

int CvInventions::getSpread(const CvPlayer& kPlayer, BuildingTypes eBuilding)
{
	int iNations = 0;
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		if (eOther != kPlayer.getID() && kOther.isAlive() && kOther.isColonialNation() && isInvented(kOther, eBuilding) && GET_TEAM(kPlayer.getTeam()).isHasMet(kOther.getTeam()))
		{
			++iNations;
		}
	}
	return iNations;
}

int CvInventions::getChance(const CvPlayer& kPlayer, const Trade& kTrade)
{
	const int iPoints = std::min(100000, kPlayer.m_em_iInventionPoints.get(kTrade.eBuilding) / TENTHS);
	if (iPoints <= 0)
	{
		return 0;
	}
	const int iYears = GC.getGameINLINE().getGameTurnYear() - GC.getBuildingInfo(kTrade.eBuilding).getGameYearAvailable();
	int iPercent = 100 + 3 * iYears;
	if (iYears < 0)
	{
		const int iClose = std::max(0, RARE_YEARS + iYears);
		iPercent = std::max(2, 100 * iClose * iClose / (RARE_YEARS * RARE_YEARS));
	}
	iPercent = std::min(400, iPercent) * (100 + std::min(200, getSpread(kPlayer, kTrade.eBuilding) * getNumber("SPREAD"))) / 100;
	const int iSpeed = getSpeedPercent();
	return std::min(MAX_CHANCE, iPoints * iPercent / 100 * 100 / iSpeed * 100 / iSpeed / std::max(1, getNumber("DIFFICULTY")));
}

// ---- the inventions ----

void CvInventions::start(CvPlayer& kPlayer)
{
	// a game which starts late, or a save from before the inventions: what was there by year stays
	const CvGame& kGame = GC.getGameINLINE();
	const std::vector<Trade>& aTrades = getTrades();
	for (uint i = 0; i < aTrades.size(); ++i)
	{
		const Trade& kTrade = aTrades[i];
		if (kGame.getGameTurnYear() >= GC.getBuildingInfo(kTrade.eBuilding).getGameYearAvailable())
		{
			kPlayer.m_em_iInventionCity.set(kTrade.eBuilding, -1);
		}
		else if (kGame.getElapsedGameTurns() > 0)
		{
			const Work kWork = getWork(kPlayer, kTrade);
			kPlayer.m_em_iInventionPoints.set(kTrade.eBuilding, (kWork.iWorkers + kWork.iMasters) * TENTHS * std::min(200, kGame.getElapsedGameTurns()) / 2);
		}
	}
}

void CvInventions::invent(CvPlayer& kPlayer, const Trade& kTrade)
{
	const Work kWork = getWork(kPlayer, kTrade);
	if (kWork.pCity == NULL || kWork.pUnit == NULL)
	{
		return; // (only where people work in this trade)
	}
	bool bFirst = true;
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		bFirst = bFirst && !(GET_PLAYER(eOther).isColonialNation() && isInvented(GET_PLAYER(eOther), kTrade.eBuilding));
	}
	kPlayer.m_em_iInventionCity.set(kTrade.eBuilding, kWork.pCity->getID() + 1);

	const CvBuildingInfo& kBuilding = GC.getBuildingInfo(kTrade.eBuilding);
	const CvString szClass = GC.getBuildingClassInfo(static_cast<BuildingClassTypes>(kBuilding.getBuildingClassType())).getType();
	const CvWString szIdea = gDLL->getText(CvString::format("TXT_KEY_MENFOLK_IDEA_%s", szClass.substr(szClass.find('_') + 1).c_str()).c_str());
	if (kPlayer.isHuman())
	{
		const CvWString szText = gDLL->getText("TXT_KEY_MENFOLK_INVENTION_DONE", kWork.pCity->getNameKey(), kWork.pUnit->getUnitInfo().getDescription(), szIdea.GetCString(),
			kBuilding.getDescription(), getNumber("TOWN_BONUS"));
		gDLL->UI().addPlayerMessage(kPlayer.getID(), true, GC.getEVENT_MESSAGE_TIME(), szText, kWork.pCity->coord(), "AS2D_POSITIVE_DINK", MESSAGE_TYPE_MAJOR_EVENT, kBuilding.getButton(), COLOR_GREEN, true, true);
		CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
		pInfo->setText(szText);
		gDLL->getInterfaceIFace()->addPopup(pInfo, kPlayer.getID());
	}
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES && bFirst; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		if (eOther != kPlayer.getID() && kOther.isAlive() && kOther.isHuman() && kOther.isColonialNation() && kOther.m_em_iInventionPoints.get(kTrade.eBuilding) > 0
			&& GET_TEAM(kOther.getTeam()).isHasMet(kPlayer.getTeam()))
		{
			gDLL->UI().addPlayerMessage(eOther, false, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_INVENTION_RIVAL", kPlayer.getCivilizationShortDescription(), szIdea.GetCString(),
				kBuilding.getDescription()), Coordinates::invalidCoord(), NULL, MESSAGE_TYPE_MINOR_EVENT, kBuilding.getButton());
		}
	}
	if (kPlayer.getID() == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(CityScreen_DIRTY_BIT, true);
	}
}

void CvInventions::doTurn(CvPlayer& kPlayer)
{
	if (!isActive(kPlayer))
	{
		return;
	}
	if (!kPlayer.m_bInventions)
	{
		kPlayer.m_bInventions = true;
		start(kPlayer);
	}
	const std::vector<Trade>& aTrades = getTrades();
	for (uint i = 0; i < aTrades.size(); ++i)
	{
		const int iChance = isInvented(kPlayer, aTrades[i].eBuilding) ? 0 : getChance(kPlayer, aTrades[i]);
		if (iChance > 0 && static_cast<int>(GC.getGameINLINE().getSorenRandNum(10000, "Menfolk invention")) < iChance)
		{
			invent(kPlayer, aTrades[i]);
		}
	}
}

// ---- texts ----

CvWString CvInventions::getLikelihood(int iChance)
{
	double fNone = 1.0;
	for (int i = 0; i < FORECAST_TURNS; ++i)
	{
		fNone *= 1.0 - iChance / 10000.0;
	}
	return gDLL->getText(fNone > 0.95 ? "TXT_KEY_MENFOLK_INVENTION_HARDLY" : fNone > 0.75 ? "TXT_KEY_MENFOLK_INVENTION_POSSIBLE" : fNone > 0.4 ? "TXT_KEY_MENFOLK_INVENTION_LIKELY" : "TXT_KEY_MENFOLK_INVENTION_SOON");
}

static bool isLikelier(const std::pair<int, int>& kFirst, const std::pair<int, int>& kSecond)
{
	return kFirst.first > kSecond.first || (kFirst.first == kSecond.first && kFirst.second < kSecond.second);
}

CvWString CvInventions::getOverview(const CvPlayer& kPlayer)
{
	CvWString szText;
	if (!isActive(kPlayer))
	{
		return szText;
	}
	const std::vector<Trade>& aTrades = getTrades();
	CvWString szInvented;
	std::vector<std::pair<int, int> > aOpen; // points and trade
	for (uint i = 0; i < aTrades.size(); ++i)
	{
		if (isInvented(kPlayer, aTrades[i].eBuilding))
		{
			szInvented += szInvented.empty() ? L"" : L", ";
			szInvented += GC.getBuildingInfo(aTrades[i].eBuilding).getDescription();
		}
		else if (kPlayer.m_em_iInventionPoints.get(aTrades[i].eBuilding) > 0)
		{
			aOpen.push_back(std::make_pair(getChance(kPlayer, aTrades[i]) * 10000 + std::min(9999, kPlayer.m_em_iInventionPoints.get(aTrades[i].eBuilding) / TENTHS), static_cast<int>(i)));
		}
	}
	std::sort(aOpen.begin(), aOpen.end(), isLikelier);

	szText = gDLL->getText("TXT_KEY_MENFOLK_INVENTION_INTRO");
	for (uint i = 0; i < aOpen.size() && i < MAX_SHOWN; ++i)
	{
		const Trade& kTrade = aTrades[aOpen[i].second];
		const Work kWork = getWork(kPlayer, kTrade);
		szText += L"\n\n";
		// without people at work nobody invents anything
		szText += gDLL->getText("TXT_KEY_MENFOLK_INVENTION_LINE", GC.getBuildingInfo(kTrade.eBuilding).getDescription(),
			(kWork.iWorkers > 0 ? getLikelihood(getChance(kPlayer, kTrade)) : gDLL->getText("TXT_KEY_MENFOLK_INVENTION_NOBODY")).GetCString());
		if (kWork.iWorkers > 0)
		{
			szText += L"\n";
			szText += gDLL->getText("TXT_KEY_MENFOLK_INVENTION_REASONS", kWork.iWorkers, kWork.iMasters, kWork.iWorkshops);
		}
		const int iNations = getSpread(kPlayer, kTrade.eBuilding);
		if (iNations > 0)
		{
			szText += L"\n";
			szText += gDLL->getText("TXT_KEY_MENFOLK_INVENTION_NATIONS", iNations);
		}
	}
	if (aOpen.empty())
	{
		szText += L"\n\n";
		szText += gDLL->getText("TXT_KEY_MENFOLK_INVENTION_NO_TRADE");
	}
	if (!szInvented.empty())
	{
		szText += L"\n\n";
		szText += gDLL->getText("TXT_KEY_MENFOLK_INVENTION_KNOWN", szInvented.GetCString());
	}
	return szText;
}

void CvInventions::openOverview(PlayerTypes ePlayer)
{
	CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
	pInfo->setText(getOverview(GET_PLAYER(ePlayer)) + CvTactics::getOverview(GET_PLAYER(ePlayer)));
	gDLL->getInterfaceIFace()->addPopup(pInfo, ePlayer, true);
}

CvWString CvInventions::getHelp(const CvPlayer& kPlayer, BuildingTypes eBuilding)
{
	const std::vector<Trade>& aTrades = getTrades();
	for (uint i = 0; i < aTrades.size() && isNeeded(kPlayer, eBuilding) && !isInvented(kPlayer, eBuilding); ++i)
	{
		if (aTrades[i].eBuilding == eBuilding)
		{
			return gDLL->getText("TXT_KEY_MENFOLK_INVENTION_MISSING", getLikelihood(getChance(kPlayer, aTrades[i])).GetCString());
		}
	}
	return CvWString();
}
