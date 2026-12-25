#include "CvGameCoreDLL.h"
#include "CvColonySkills.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvCity.h"
#include "CvPopupInfo.h"
#include "CvSpoilage.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	const int TENTHS = 10;
	const int ASK_TURNS = 10; // after "later"
	const int TOWN_OF_MASTERS = 10; // colonists

	enum PopupButtons // of the overview (the choice of a step has its two choices as 0 and 1)
	{
		BUTTON_CLOSE = -1,
		BUTTON_STEP = 0, // + field
		BUTTON_SCHOOL = 10, // + field
	};

	const char* const PERK_KEYS[CvColonySkills::NUM_PERKS] = { "DRY_HOLDS", "TARRED_HULLS", "SHIPWRIGHTS", "CAREENING", "GUNNERY", "TRADE_WINDS",
		"BUILDERS", "APPRENTICES", "SMITHS", "FINE_GOODS", "MASTERS", "COTTAGE_WORK" };
	const char* const DEED_KEYS[CvColonySkills::NUM_DEEDS] = { "CROSSING", "PORT_ROYAL", "SHIP_BUILT", "SEA_FIGHT", "BUILDING" };

	int getNumber(const char* szKey)
	{
		return GC.getDefineINT(CvString::format("MENFOLK_SKILL_%s", szKey).c_str());
	}

	// asked for every yield of every city: not by name each time
	int getPerkNumber(int iPerk)
	{
		static int s_aiNumbers[CvColonySkills::NUM_PERKS];
		static bool s_bRead = false;
		if (!s_bRead)
		{
			for (int i = 0; i < CvColonySkills::NUM_PERKS; ++i)
			{
				s_aiNumbers[i] = getNumber(PERK_KEYS[i]);
			}
			s_bRead = true;
		}
		return s_aiNumbers[iPerk];
	}

	bool isSmithGood(YieldTypes eYield)
	{
		return eYield == YIELD_TOOLS || eYield == YIELD_BLADES || eYield == YIELD_MUSKETS || eYield == YIELD_CANNONS;
	}
}

bool CvColonySkills::isActive(const CvPlayer& kPlayer)
{
	static const bool s_bActive = GC.getDefineINT("MENFOLK_SKILLS") != 0;
	return s_bActive && kPlayer.isColonialNation();
}

int CvColonySkills::getData(const CvPlayer& kPlayer, int iField, FieldData eData)
{
	return kPlayer.m_aiSkills.size() < NUM_DATA ? 0 : kPlayer.m_aiSkills[iField * NUM_FIELD_DATA + eData];
}

void CvColonySkills::addPoints(CvPlayer& kPlayer, int iField, int iTenths)
{
	if (iTenths > 0 && isActive(kPlayer))
	{
		if (kPlayer.m_aiSkills.size() < NUM_DATA)
		{
			kPlayer.m_aiSkills.resize(NUM_DATA, 0);
		}
		kPlayer.m_aiSkills[iField * NUM_FIELD_DATA + DATA_POINTS] += iTenths;
	}
}

int CvColonySkills::getSteps(const CvPlayer& kPlayer, int iField)
{
	int iSteps = 0;
	for (int iChoices = getData(kPlayer, iField, DATA_CHOICES); iChoices > 0; iChoices >>= 2)
	{
		++iSteps;
	}
	return iSteps;
}

int CvColonySkills::getDiscount(const CvPlayer& kPlayer, int iField)
{
	const int iSteps = getSteps(kPlayer, iField);
	int iDiscount = 0;
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		if (eOther != kPlayer.getID() && kOther.isAlive() && kOther.isColonialNation() && getSteps(kOther, iField) > iSteps
			&& GET_TEAM(kPlayer.getTeam()).isHasMet(kOther.getTeam()))
		{
			iDiscount += GC.getDefineINT("MENFOLK_SKILL_CATCH_UP");
		}
	}
	return std::min(iDiscount, GC.getDefineINT("MENFOLK_SKILL_CATCH_UP_MAX"));
}

int CvColonySkills::getCost(const CvPlayer& kPlayer, int iField)
{
	const int iSteps = getSteps(kPlayer, iField);
	if (iSteps >= NUM_STEPS)
	{
		return MAX_INT;
	}
	const int iCost = getNumber(CvString::format("STEP%d", iSteps + 1).c_str()) * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent() / 100;
	return std::max(1, iCost * (100 - getDiscount(kPlayer, iField)) / 100);
}

bool CvColonySkills::canChoose(const CvPlayer& kPlayer, int iField)
{
	return isActive(kPlayer) && getSteps(kPlayer, iField) < NUM_STEPS && getData(kPlayer, iField, DATA_POINTS) / TENTHS >= getCost(kPlayer, iField);
}

CvColonySkills::PerkTypes CvColonySkills::getPerkOf(int iField, int iStep, int iChoice)
{
	return (PerkTypes)((iField * NUM_STEPS + iStep) * NUM_CHOICES + iChoice);
}

int CvColonySkills::getPerk(const CvPlayer& kPlayer, PerkTypes ePerk)
{
	if (kPlayer.m_aiSkills.size() < NUM_DATA)
	{
		return 0;
	}
	const int iStep = ePerk / NUM_CHOICES;
	const int iChoices = kPlayer.m_aiSkills[iStep / NUM_STEPS * NUM_FIELD_DATA + DATA_CHOICES];
	return ((iChoices >> (2 * (iStep % NUM_STEPS))) & 3) == ePerk % NUM_CHOICES + 1 ? getPerkNumber(ePerk) : 0;
}

int CvColonySkills::getSpoilage(const CvPlayer& kPlayer)
{
	return -getPerk(kPlayer, PERK_DRY_HOLDS);
}

int CvColonySkills::getOceanHealth(const CvPlayer& kPlayer)
{
	return !CvSpoilage::isActive() && getPerk(kPlayer, PERK_DRY_HOLDS) > 0 ? getNumber("DARING") : 0;
}

int CvColonySkills::getTravelTime(const CvPlayer& kPlayer, int iTurns)
{
	return iTurns > 1 ? std::max(1, iTurns - getPerk(kPlayer, PERK_TRADE_WINDS)) : iTurns;
}

// made in a building from another good
bool CvColonySkills::isWorkshopGood(YieldTypes eYield)
{
	static bool s_abGoods[NUM_YIELD_TYPES];
	static bool s_bRead = false;
	if (!s_bRead)
	{
		for (int i = 0; i < NUM_YIELD_TYPES; ++i)
		{
			s_abGoods[i] = false;
		}
		for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
		{
			const CvProfessionInfo& kProfession = GC.getProfessionInfo((ProfessionTypes)i);
			if (!kProfession.isCitizen() || kProfession.isWorkPlot() || kProfession.getNumYieldsConsumed() <= 0 || kProfession.getYieldsConsumed(0) == NO_YIELD)
			{
				continue;
			}
			for (int j = 0; j < kProfession.getNumYieldsProduced(); ++j)
			{
				const YieldTypes eProduced = (YieldTypes)kProfession.getYieldsProduced(j);
				if (eProduced != NO_YIELD && eProduced != kProfession.getYieldsConsumed(0) && eProduced != YIELD_HAMMERS && eProduced != YIELD_FOOD && GC.getYieldInfo(eProduced).isCargo())
				{
					s_abGoods[eProduced] = true;
				}
			}
		}
		s_bRead = true;
	}
	return s_abGoods[eYield];
}

int CvColonySkills::getYieldModifier(const CvCity& kCity, YieldTypes eYield)
{
	const CvPlayer& kPlayer = GET_PLAYER(kCity.getOwnerINLINE());
	if (kPlayer.m_aiSkills.size() < NUM_DATA || kPlayer.m_aiSkills[FIELD_CRAFTS * NUM_FIELD_DATA + DATA_CHOICES] == 0 || !isWorkshopGood(eYield))
	{
		return 0;
	}
	int iModifier = getPerk(kPlayer, isSmithGood(eYield) ? PERK_SMITHS : PERK_FINE_GOODS) + getPerk(kPlayer, PERK_COTTAGE_WORK);
	if (kCity.getPopulation() >= TOWN_OF_MASTERS)
	{
		iModifier += getPerk(kPlayer, PERK_MASTERS);
	}
	return iModifier;
}

void CvColonySkills::doCityTurn(const CvCity& kCity, const int* aiProduced)
{
	CvPlayer& kPlayer = GET_PLAYER(kCity.getOwnerINLINE());
	if (!isActive(kPlayer))
	{
		return;
	}
	int iGoods = 0;
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		if (aiProduced[eYield] > 0 && isWorkshopGood(eYield))
		{
			iGoods += aiProduced[eYield];
		}
	}
	addPoints(kPlayer, FIELD_CRAFTS, iGoods * TENTHS / std::max(1, getNumber("GOODS")));

	if (aiProduced[YIELD_EDUCATION] > 0)
	{
		const int iSchool = kPlayer.m_aiSkills.size() < NUM_DATA ? 0 : kPlayer.m_aiSkills[DATA_SCHOOL];
		addPoints(kPlayer, range(iSchool, 0, NUM_FIELDS - 1), aiProduced[YIELD_EDUCATION] * TENTHS / std::max(1, getNumber("SCHOOL")));
	}
}

void CvColonySkills::onDeed(CvPlayer& kPlayer, DeedTypes eDeed)
{
	if (!isActive(kPlayer))
	{
		return;
	}
	int iTenths = getNumber(DEED_KEYS[eDeed]) * TENTHS;
	if (eDeed == DEED_CROSSING && !kPlayer.isHuman())
	{
		iTenths /= 3; // the ships of the AI need only one turn for it
	}
	addPoints(kPlayer, eDeed == DEED_BUILDING ? FIELD_CRAFTS : FIELD_SEAFARING, iTenths);
}

void CvColonySkills::choose(CvPlayer& kPlayer, int iField, int iChoice)
{
	kPlayer.m_aiSkills[iField * NUM_FIELD_DATA + DATA_CHOICES] |= (iChoice + 1) << (2 * getSteps(kPlayer, iField));
	kPlayer.m_aiSkills[iField * NUM_FIELD_DATA + DATA_ASKED] = 0;
	kPlayer.invalidateYieldRankCache();
	if (kPlayer.getID() == GC.getGameINLINE().getActivePlayer())
	{
		gDLL->getInterfaceIFace()->setDirty(CityScreen_DIRTY_BIT, true);
		gDLL->getInterfaceIFace()->setDirty(InfoPane_DIRTY_BIT, true);
	}
}

int CvColonySkills::chooseAI(const CvPlayer& kPlayer, int iField)
{
	bool bWar = false; // (not with the natives, that is common)
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES && !bWar; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		bWar = kOther.isAlive() && (kOther.isColonialNation() || kOther.isEurope()) && ::atWar(kPlayer.getTeam(), kOther.getTeam());
	}
	switch (getPerkOf(iField, getSteps(kPlayer, iField), 0))
	{
	case PERK_DRY_HOLDS:
		return 1; // its goods do not spoil
	case PERK_SHIPWRIGHTS:
		return kPlayer.getNumCities() >= 4 ? 0 : 1;
	case PERK_GUNNERY:
		return 0; // its ships need only one turn already
	case PERK_BUILDERS:
		return kPlayer.getNumCities() >= 4 ? 1 : 0;
	case PERK_SMITHS:
		return bWar ? 0 : 1;
	case PERK_MASTERS:
	{
		int iTowns = 0;
		int iLoop;
		for (const CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
		{
			iTowns += pCity->getPopulation() >= TOWN_OF_MASTERS ? 1 : 0;
		}
		return iTowns * 2 > kPlayer.getNumCities() ? 0 : 1;
	}
	default:
		FAssertMsg(false, "unknown step");
		return 0;
	}
}

void CvColonySkills::doTurn(CvPlayer& kPlayer)
{
	if (!isActive(kPlayer))
	{
		return;
	}
	const int iTurn = GC.getGameINLINE().getGameTurn();
	for (int iField = 0; iField < NUM_FIELDS; ++iField)
	{
		if (!canChoose(kPlayer, iField))
		{
			continue;
		}
		if (!kPlayer.isHuman())
		{
			choose(kPlayer, iField, chooseAI(kPlayer, iField));
			continue;
		}
		const int iAsked = getData(kPlayer, iField, DATA_ASKED);
		if (iAsked == 0 || iTurn >= iAsked + ASK_TURNS)
		{
			kPlayer.m_aiSkills[iField * NUM_FIELD_DATA + DATA_ASKED] = std::max(1, iTurn);
			gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_COLONY_SKILLS, iField), kPlayer.getID());
		}
	}
	if (!kPlayer.isHuman() && kPlayer.m_aiSkills.size() >= NUM_DATA)
	{
		kPlayer.m_aiSkills[DATA_SCHOOL] = getSteps(kPlayer, FIELD_CRAFTS) <= getSteps(kPlayer, FIELD_SEAFARING) ? FIELD_CRAFTS : FIELD_SEAFARING;
	}
}

void CvColonySkills::onAction(CvPlayer& kPlayer, int iField, int iStep, int iChoice)
{
	if (iField == -1)
	{
		if (iStep >= 0 && iStep < NUM_FIELDS && isActive(kPlayer))
		{
			kPlayer.m_aiSkills.resize(NUM_DATA, 0);
			kPlayer.m_aiSkills[DATA_SCHOOL] = iStep;
		}
	}
	else if (iField >= 0 && iField < NUM_FIELDS && iChoice >= 0 && iChoice < NUM_CHOICES && iStep == getSteps(kPlayer, iField) && canChoose(kPlayer, iField))
	{
		choose(kPlayer, iField, iChoice);
	}
}

CvWString CvColonySkills::getPerkText(PerkTypes ePerk, bool bHelp)
{
	const bool bDaring = ePerk == PERK_DRY_HOLDS && !CvSpoilage::isActive();
	const char* const szKey = bDaring ? "DARING" : PERK_KEYS[ePerk];
	const CvString szTag = CvString::format(bHelp ? "TXT_KEY_MENFOLK_SKILL_%s_HELP" : "TXT_KEY_MENFOLK_SKILL_%s", szKey);
	return bHelp ? gDLL->getText(szTag.c_str(), getNumber(szKey)) : gDLL->getText(szTag.c_str());
}

CvWString CvColonySkills::getFieldName(int iField)
{
	return gDLL->getText(iField == FIELD_SEAFARING ? "TXT_KEY_MENFOLK_SKILL_SEAFARING" : "TXT_KEY_MENFOLK_SKILL_CRAFTS");
}

const char* CvColonySkills::getFieldButton(int iField)
{
	static const BuildingTypes s_aeBuildings[NUM_FIELDS] = { (BuildingTypes)GC.getInfoTypeForString("BUILDING_SHIPYARD"), (BuildingTypes)GC.getInfoTypeForString("BUILDING_BLACKSMITH_SHOP") };
	return GC.getBuildingInfo(s_aeBuildings[iField]).getButton();
}

CvWString CvColonySkills::getOverview(const CvPlayer& kPlayer)
{
	CvWString szText;
	if (!isActive(kPlayer))
	{
		return szText;
	}
	for (int iField = 0; iField < NUM_FIELDS; ++iField)
	{
		const int iSteps = getSteps(kPlayer, iField);
		const int iPoints = getData(kPlayer, iField, DATA_POINTS) / TENTHS;
		if (iField > 0)
		{
			szText += L"\n\n";
		}
		const CvWString szName = getFieldName(iField);
		szText += iSteps >= NUM_STEPS ? gDLL->getText("TXT_KEY_MENFOLK_SKILL_ALL_STEPS", szName.GetCString())
			: gDLL->getText("TXT_KEY_MENFOLK_SKILL_PROGRESS", szName.GetCString(), iSteps + 1, iPoints, getCost(kPlayer, iField));
		const int iDiscount = iSteps >= NUM_STEPS ? 0 : getDiscount(kPlayer, iField);
		if (iDiscount > 0)
		{
			szText += L"\n" + gDLL->getText("TXT_KEY_MENFOLK_SKILL_DISCOUNT", iDiscount);
		}
		for (int iStep = 0; iStep < iSteps; ++iStep)
		{
			const int iChoice = ((getData(kPlayer, iField, DATA_CHOICES) >> (2 * iStep)) & 3) - 1;
			const PerkTypes ePerk = getPerkOf(iField, iStep, iChoice);
			szText += CvWString::format(L"\n%c%s: %s", GC.getSymbolID(BULLET_CHAR), getPerkText(ePerk, false).GetCString(), getPerkText(ePerk, true).GetCString());
		}
		if (iSteps < NUM_STEPS)
		{
			szText += L"\n" + gDLL->getText(iField == FIELD_SEAFARING ? "TXT_KEY_MENFOLK_SKILL_SEAFARING_HELP" : "TXT_KEY_MENFOLK_SKILL_CRAFTS_HELP");
		}
	}
	const int iSchool = kPlayer.m_aiSkills.size() < NUM_DATA ? 0 : kPlayer.m_aiSkills[DATA_SCHOOL];
	return szText + L"\n\n" + gDLL->getText("TXT_KEY_MENFOLK_SKILL_SCHOOLS", getFieldName(range(iSchool, 0, NUM_FIELDS - 1)).GetCString());
}

void CvColonySkills::openOverview(PlayerTypes ePlayer)
{
	gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_COLONY_SKILLS, -1), ePlayer, true);
}

bool CvColonySkills::launchPopup(CvPopup* pPopup, CvPopupInfo& info)
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	if (ePlayer == NO_PLAYER || !isActive(GET_PLAYER(ePlayer)))
	{
		return false;
	}
	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	CvDLLInterfaceIFaceBase* const pInterface = gDLL->getInterfaceIFace();
	const int iField = info.getData1();
	if (iField >= 0)
	{
		if (iField >= NUM_FIELDS || !canChoose(kPlayer, iField))
		{
			return false;
		}
		const int iStep = getSteps(kPlayer, iField);
		info.setData2(iStep);
		const CvWString szName = getFieldName(iField);
		pInterface->popupSetHeaderString(pPopup, szName);
		pInterface->popupSetBodyString(pPopup, gDLL->getText("TXT_KEY_MENFOLK_SKILL_CHOOSE", szName.GetCString(), iStep + 1));
		for (int iChoice = 0; iChoice < NUM_CHOICES; ++iChoice)
		{
			const PerkTypes ePerk = getPerkOf(iField, iStep, iChoice);
			pInterface->popupAddGenericButton(pPopup, getPerkText(ePerk, false) + L": " + getPerkText(ePerk, true), getFieldButton(iField), iChoice);
		}
		pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_SKILL_LATER"), ARTFILEMGR.getInterfaceArtInfo("INTERFACE_BUTTONS_CANCEL")->getPath(), BUTTON_CLOSE);
	}
	else
	{
		pInterface->popupSetHeaderString(pPopup, gDLL->getText("TXT_KEY_MENFOLK_SKILLS"));
		pInterface->popupSetBodyString(pPopup, getOverview(kPlayer));
		const int iSchool = kPlayer.m_aiSkills.size() < NUM_DATA ? 0 : kPlayer.m_aiSkills[DATA_SCHOOL];
		for (int i = 0; i < NUM_FIELDS; ++i)
		{
			if (canChoose(kPlayer, i))
			{
				pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_SKILL_TAKE_STEP", getFieldName(i).GetCString()), getFieldButton(i), BUTTON_STEP + i);
			}
		}
		for (int i = 0; i < NUM_FIELDS; ++i)
		{
			if (i != iSchool)
			{
				pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_MENFOLK_SKILL_SET_SCHOOLS", getFieldName(i).GetCString()), getFieldButton(i), BUTTON_SCHOOL + i);
			}
		}
		pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_NEVER_MIND"), ARTFILEMGR.getInterfaceArtInfo("INTERFACE_BUTTONS_CANCEL")->getPath(), BUTTON_CLOSE);
	}
	pInterface->popupLaunch(pPopup, false, POPUPSTATE_IMMEDIATE);
	return true;
}

void CvColonySkills::onPopup(const CvPopupInfo& info, int iButton)
{
	if (iButton < 0)
	{
		return;
	}
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	if (info.getData1() >= 0)
	{
		gDLL->sendPlayerAction(ePlayer, PLAYER_ACTION_COLONY_SKILL, info.getData1(), info.getData2(), iButton);
	}
	else if (iButton >= BUTTON_SCHOOL)
	{
		gDLL->sendPlayerAction(ePlayer, PLAYER_ACTION_COLONY_SKILL, -1, iButton - BUTTON_SCHOOL, -1);
	}
	else
	{
		gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_COLONY_SKILLS, iButton - BUTTON_STEP), ePlayer, true);
	}
}
