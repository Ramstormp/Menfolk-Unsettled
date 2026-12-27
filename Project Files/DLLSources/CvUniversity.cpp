#include "CvGameCoreDLL.h"
#include "CvUniversity.h"
#include "CvContentLimit.h"
#include "CvPlayerAI.h"
#include "CvCity.h"
#include "CvHeritage.h"
#include "CvChurchNames.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvPopupInfo.h"
#include "CvDLLInterfaceIFaceBase.h"

namespace
{
	const int PRICE_CONVERT = 50; // percent, the mission pays the rest
	const int PRICE_SLOW = 110; // percent, for servants and criminals
	const int TURNS_SLOW = 125;
	const int WISH_CHANCE = 5; // percent each turn
	const int WISH_TOWN = 60; // percent, if there is such a town
	const int WISH_CHURCH = 40; // percent, the others share the rest
	const int WISH_FIRST = 10; // turns
	const int REMIND_TURNS = 10;

	bool isSlave(UnitTypes eUnit)
	{
		static const int s_iAfrican = GC.getInfoTypeForString("UNIT_AFRICAN_SLAVE", true);
		static const int s_iNative = GC.getInfoTypeForString("UNIT_NATIVE_SLAVE", true);
		return eUnit == s_iAfrican || eUnit == s_iNative;
	}
}

bool CvUniversity::isConvert(const CvUnit& kUnit)
{
	return kUnit.getUnitClassType() == GLOBAL_DEFINE_UNITCLASS_CONVERTED_NATIVE;
}

bool CvUniversity::isChurchWish(const CvPlayer& kPlayer)
{
	return hasWish(kPlayer) && kPlayer.m_aiStudyWish[WISH_CITY] == ASKED_BY_CHURCH && kPlayer.m_aiStudyWish[WISH_STUDENT] < 0;
}

// the archbishop, a missionary society or the bishop
CvWString CvUniversity::getChurchText(const CvPlayer& kPlayer, const char* szKey)
{
	return gDLL->getText(CvString::format("%s_%d", szKey, static_cast<int>(CvChurchNames::getChurch(kPlayer.getID()))).c_str());
}

int CvUniversity::getChurchGold()
{
	return GC.getDefineINT("MENFOLK_STUDY_WISH_CHURCH_GOLD") * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent() / 100;
}

void CvUniversity::changeChurchAttitude(const CvPlayer& kPlayer, int iChange)
{
	if (GC.getGameINLINE().hasChurchPlayer())
	{
		GET_PLAYER(GC.getGameINLINE().getChurchPlayer()).AI_changeAttitudeExtra(kPlayer.getID(), iChange);
	}
}

bool CvUniversity::dies(CvPlayer& kPlayer, CvUnit* pStudent)
{
	if (!hasWish(kPlayer) || kPlayer.m_aiStudyWish[WISH_CITY] != ASKED_BY_CHURCH || kPlayer.m_aiStudyWish[WISH_STUDENT] != pStudent->getID()
		|| GC.getGameINLINE().getSorenRandNum(100, "Study death") >= GC.getDefineINT("MENFOLK_STUDY_WISH_CHURCH_DEATH"))
	{
		return false;
	}
	CvWString szText = gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_DIED");
	const PlayerTypes eTribe = CvHeritage::getTribe(*pStudent);
	if (eTribe != NO_PLAYER)
	{
		GET_PLAYER(eTribe).AI_changeAttitudeExtra(kPlayer.getID(), -2);
		szText += L" " + gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_MOURN", GET_PLAYER(eTribe).getCivilizationShortDescriptionKey());
	}
	message(kPlayer, szText, pStudent->getButton(), true);
	endWish(kPlayer);
	pStudent->updateOwnerCache(-1);
	SAFE_DELETE(pStudent);
	return true;
}

int CvUniversity::getStage()
{
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	if (iYear >= GC.getDefineINT("MENFOLK_STUDY_UNIVERSITY_YEAR"))
	{
		return 3;
	}
	return iYear >= GC.getDefineINT("MENFOLK_STUDY_CRAFTS_YEAR") ? 2 : 1;
}

bool CvUniversity::isClergy(UnitTypes eExpert)
{
	static const int s_iPreacher = GC.getInfoTypeForString("UNITCLASS_PREACHER", true);
	static const int s_iMissionary = GC.getInfoTypeForString("UNITCLASS_CHRISTIAN_MISSIONARY", true);
	const int iClass = GC.getUnitInfo(eExpert).getUnitClassType();
	return iClass >= 0 && (iClass == s_iPreacher || iClass == s_iMissionary);
}

CvWString CvUniversity::getName(bool bChurch)
{
	if (bChurch)
	{
		return gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH");
	}
	const int iStage = getStage();
	return gDLL->getText(iStage == 1 ? "TXT_KEY_MENFOLK_STUDY_GUILD" : (iStage == 2 ? "TXT_KEY_MENFOLK_STUDY_CRAFTS" : "TXT_KEY_MENFOLK_STUDY_UNIVERSITY"));
}

const char* CvUniversity::getButton()
{
	const int iStage = getStage();
	const int iBuilding = GC.getInfoTypeForString(iStage == 1 ? "BUILDING_SCHOOLHOUSE" : (iStage == 2 ? "BUILDING_COLLEGE" : "BUILDING_UNIVERSITY"), true);
	return iBuilding >= 0 ? GC.getBuildingInfo((BuildingTypes)iBuilding).getButton() : "";
}

int CvUniversity::getPlaces(bool bChurch)
{
	return std::max(0, GC.getDefineINT(bChurch ? "MENFOLK_STUDY_PLACES_CHURCH" : "MENFOLK_STUDY_PLACES"));
}

int CvUniversity::getNumStudents(const CvPlayer& kPlayer, bool bChurch)
{
	int iCount = 0;
	for (size_t i = 0; i < kPlayer.m_aStudents.size(); ++i)
	{
		if (isClergy((UnitTypes)kPlayer.m_aiStudies[2 * i]) == bChurch)
		{
			++iCount;
		}
	}
	return iCount;
}

CvUnit* CvUniversity::getStudent(const CvPlayer& kPlayer, int iIndex, bool bChurch)
{
	for (size_t i = 0; i < kPlayer.m_aStudents.size(); ++i)
	{
		if (isClergy((UnitTypes)kPlayer.m_aiStudies[2 * i]) == bChurch && iIndex-- == 0)
		{
			return kPlayer.m_aStudents[i];
		}
	}
	return NULL;
}

bool CvUniversity::canStudy(const CvPlayer& kPlayer, const CvUnit& kUnit)
{
	return kPlayer.isHuman() && kUnit.getUnitInfo().getStudentWeight() > 0 && !isSlave(kUnit.getUnitType());
}

bool CvUniversity::isTaught(const CvPlayer& kPlayer, UnitTypes eExpert, bool bChurch)
{
	if (eExpert < 0 || eExpert >= GC.getNumUnitInfos() || isClergy(eExpert) != bChurch)
	{
		return false;
	}
	const CvUnitInfo& kExpert = GC.getUnitInfo(eExpert);
	const int iLevel = kExpert.NBMOD_GetTeachLevel();
	// (a cost of -1: not known in Europe, like the planters of the new world. Other negative ones only come as immigrants, but they can be taught)
	if (iLevel < 1 || iLevel > (bChurch ? 3 : getStage()) || std::abs(kExpert.getEuropeCost()) <= 1 || kExpert.getStudentWeight() > 0)
	{
		return false;
	}
	// no soldiers
	const ProfessionTypes eProfession = (ProfessionTypes)kExpert.getDefaultProfession();
	if (eProfession == NO_PROFESSION || (!GC.getProfessionInfo(eProfession).isUnarmed() && !GC.getProfessionInfo(eProfession).isCitizen()))
	{
		return false;
	}
	static const int s_iHarlot = GC.getInfoTypeForString("UNIT_HARLOT", true);
	if (eExpert == s_iHarlot || !CvContentLimit::isUnitAllowed(eExpert) || !kPlayer.isUnitWithinGameYearWindow(eExpert))
	{
		return false;
	}
	// the expert of the own nation
	return GC.getCivilizationInfo(kPlayer.getCivilizationType()).getCivilizationUnits(kExpert.getUnitClassType()) == eExpert;
}

int CvUniversity::getPrice(const CvPlayer& kPlayer, const CvUnit& kUnit, UnitTypes eExpert)
{
	if (isChurchWish(kPlayer) && isConvert(kUnit) && isClergy(eExpert))
	{
		return 0;
	}
	const CvUnitInfo& kExpert = GC.getUnitInfo(eExpert);
	// (the Church bears most of the cost for its own)
	int iPrice = std::abs(kExpert.getEuropeCost()) * (isClergy(eExpert) ? GC.getDefineINT("MENFOLK_STUDY_PRICE_PERCENT_CHURCH") : GC.getDefineINT("MENFOLK_STUDY_PRICE_PERCENT") + 10 * kExpert.NBMOD_GetTeachLevel()) / 100;
	iPrice = iPrice * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent() / 100;
	iPrice = iPrice * (isConvert(kUnit) ? PRICE_CONVERT : (kUnit.getUnitInfo().getStudentWeight() >= 1000 ? 100 : PRICE_SLOW)) / 100;
	if (isClergy(eExpert) && CvChurchNames::getChurch(kPlayer.getID()) == CvChurchNames::CHURCH_MONASTIC)
	{
		iPrice = iPrice * (100 - CvHeritage::getClergyDiscount(kUnit)) / 100; // the Kongo had its own bishop
	}
	return std::max(10, (iPrice + 5) / 10 * 10);
}

int CvUniversity::getTurns(const CvUnit& kUnit, UnitTypes eExpert)
{
	int iTurns = GC.getDefineINT("MENFOLK_STUDY_TURNS") * (1 + GC.getUnitInfo(eExpert).NBMOD_GetTeachLevel());
	iTurns = iTurns * (isConvert(kUnit) || kUnit.getUnitInfo().getStudentWeight() >= 1000 ? 100 : TURNS_SLOW) / 100;
	iTurns = iTurns * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent() / 100;
	return std::max(1, iTurns);
}

void CvUniversity::enroll(CvPlayer& kPlayer, int iUnitId, UnitTypes eExpert)
{
	CvUnit* const pUnit = kPlayer.getEuropeUnitById(iUnitId);
	const bool bChurch = eExpert >= 0 && eExpert < GC.getNumUnitInfos() && isClergy(eExpert);
	// (checked again: the message may come later than the click)
	if (pUnit == NULL || !kPlayer.canTradeWithEurope() || !canStudy(kPlayer, *pUnit) || !isTaught(kPlayer, eExpert, bChurch) || getNumStudents(kPlayer, bChurch) >= getPlaces(bChurch))
	{
		return;
	}
	const int iPrice = getPrice(kPlayer, *pUnit, eExpert);
	if (iPrice > kPlayer.getGold())
	{
		return;
	}
	kPlayer.changeGold(-iPrice);
	kPlayer.m_aEuropeUnits.erase(std::remove(kPlayer.m_aEuropeUnits.begin(), kPlayer.m_aEuropeUnits.end(), pUnit), kPlayer.m_aEuropeUnits.end());
	kPlayer.m_aStudents.push_back(pUnit);
	kPlayer.m_aiStudies.push_back(eExpert);
	kPlayer.m_aiStudies.push_back(GC.getGameINLINE().getGameTurn() + getTurns(*pUnit, eExpert));
	if (isConvert(*pUnit))
	{
		CvHeritage::findTribe(*pUnit);
		if (isChurchWish(kPlayer))
		{
			if (bChurch)
			{
				kPlayer.m_aiStudyWish[WISH_STUDENT] = iUnitId;
				kPlayer.changeGold(getChurchGold());
				message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_PAID", getChurchText(kPlayer, "TXT_KEY_MENFOLK_STUDY_CHURCH_NAME").GetCString(), getChurchGold()), pUnit->getButton(), true);
			}
		}
		else if (hasWish(kPlayer) && kPlayer.m_aiStudyWish[WISH_STUDENT] < 0)
		{
			kPlayer.m_aiStudyWish[WISH_STUDENT] = iUnitId;
		}
	}
	gDLL->getInterfaceIFace()->setDirty(EuropeScreen_DIRTY_BIT, true);
	gDLL->getInterfaceIFace()->setDirty(GameData_DIRTY_BIT, true);
}

void CvUniversity::doTurn(CvPlayer& kPlayer)
{
	for (size_t i = 0; i < kPlayer.m_aStudents.size();)
	{
		if (kPlayer.m_aiStudies[2 * i + 1] > GC.getGameINLINE().getGameTurn())
		{
			++i;
			continue;
		}
		CvUnit* const pStudent = kPlayer.m_aStudents[i];
		const UnitTypes eExpert = (UnitTypes)kPlayer.m_aiStudies[2 * i];
		kPlayer.m_aStudents.erase(kPlayer.m_aStudents.begin() + i);
		kPlayer.m_aiStudies.erase(kPlayer.m_aiStudies.begin() + 2 * i, kPlayer.m_aiStudies.begin() + 2 * i + 2);

		if (dies(kPlayer, pStudent))
		{
			gDLL->getInterfaceIFace()->setDirty(EuropeScreen_DIRTY_BIT, true);
			continue;
		}
		const CvWString szName = pStudent->getName();
		const int iStudentId = pStudent->getID();
		CvUnit* const pExpert = kPlayer.initUnit(eExpert, NO_PROFESSION, Coordinates::invalidCoord());
		if (pExpert == NULL)
		{
			kPlayer.m_aEuropeUnits.push_back(pStudent);
			continue;
		}
		kPlayer.unloadUnitToEurope(pExpert);
		pExpert->convert(pStudent, true); // (deletes the student)

		message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_DONE", szName.GetCString(), GC.getUnitInfo(eExpert).getTextKeyWide()), GC.getUnitInfo(eExpert).getButton(), false);
		if (hasWish(kPlayer) && kPlayer.m_aiStudyWish[WISH_STUDENT] == iStudentId)
		{
			thank(kPlayer, *pExpert);
		}
		gDLL->getInterfaceIFace()->setDirty(EuropeScreen_DIRTY_BIT, true);
	}
	doWish(kPlayer);
}

void CvUniversity::message(const CvPlayer& kPlayer, const CvWString& szText, const char* szButton, bool bMajor)
{
	gDLL->UI().addPlayerMessage(kPlayer.getID(), bMajor, GC.getEVENT_MESSAGE_TIME(), szText, Coordinates::invalidCoord(), "AS2D_CULTUREEXPANDS", bMajor ? MESSAGE_TYPE_MAJOR_EVENT : MESSAGE_TYPE_MINOR_EVENT, szButton, COLOR_WHITE, false, false);
}

bool CvUniversity::hasWish(const CvPlayer& kPlayer)
{
	return kPlayer.m_aiStudyWish.size() == NUM_WISH_DATA && kPlayer.m_aiStudyWish[WISH_LAST_TURN] > 0;
}

void CvUniversity::endWish(CvPlayer& kPlayer)
{
	kPlayer.m_aiStudyWish[WISH_LAST_TURN] = 0;
	kPlayer.m_aiStudyWish[WISH_STUDENT] = -1;
	kPlayer.m_aiStudyWish[WISH_NEXT_TURN] = GC.getGameINLINE().getGameTurn() + GC.getDefineINT("MENFOLK_STUDY_WISH_PAUSE");
}

int CvUniversity::getGift(bool bKing, int iLevel)
{
	const int iGift = GC.getDefineINT(bKing ? "MENFOLK_STUDY_WISH_KING_GOLD" : "MENFOLK_STUDY_WISH_TOWN_GOLD") * (2 + iLevel) / 3;
	return iGift * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getTrainPercent() / 100;
}

void CvUniversity::doWish(CvPlayer& kPlayer)
{
	if (!kPlayer.isHuman() || !kPlayer.canTradeWithEurope() || kPlayer.getParent() == NO_PLAYER)
	{
		return;
	}
	const int iTurn = GC.getGameINLINE().getGameTurn();
	std::vector<int>& aiWish = kPlayer.m_aiStudyWish;
	if (aiWish.size() != NUM_WISH_DATA)
	{
		aiWish.assign(NUM_WISH_DATA, 0);
		aiWish[WISH_STUDENT] = -1;
		aiWish[WISH_NEXT_TURN] = iTurn + WISH_FIRST;
		return;
	}
	if (hasWish(kPlayer))
	{
		if (aiWish[WISH_STUDENT] >= 0)
		{
			return;
		}
		const int iLeft = aiWish[WISH_LAST_TURN] - iTurn;
		if (iLeft < 0 || (aiWish[WISH_CITY] >= 0 && kPlayer.getCity(aiWish[WISH_CITY]) == NULL))
		{
			if (aiWish[WISH_CITY] == ASKED_BY_CHURCH)
			{
				changeChurchAttitude(kPlayer, -1);
				message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_OVER", getChurchText(kPlayer, "TXT_KEY_MENFOLK_STUDY_CHURCH_NAME").GetCString()), getButton(), true);
			}
			else
			{
				message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_WISH_OVER"), getButton(), false);
			}
			endWish(kPlayer);
		}
		else if (iLeft == REMIND_TURNS)
		{
			message(kPlayer, getWishText(kPlayer), getButton(), false);
		}
		return;
	}
	if (iTurn < aiWish[WISH_NEXT_TURN] || kPlayer.getUnitClassCount((UnitClassTypes)GLOBAL_DEFINE_UNITCLASS_CONVERTED_NATIVE) <= 0
		|| GC.getGameINLINE().getSorenRandNum(100, "Study wish") >= WISH_CHANCE)
	{
		return;
	}
	std::vector<CvCity*> apTowns;
	int iLoop;
	for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
	{
		if (pCity->getHeritageMajority() >= 0)
		{
			apTowns.push_back(pCity);
		}
	}
	aiWish[WISH_CITY] = ASKED_BY_KING;
	aiWish[WISH_HERITAGE] = -1;
	if (getPlaces(true) > 0 && GC.getGameINLINE().getSorenRandNum(100, "Study wish church") < WISH_CHURCH)
	{
		aiWish[WISH_CITY] = ASKED_BY_CHURCH;
	}
	else if (!apTowns.empty() && GC.getGameINLINE().getSorenRandNum(100, "Study wish town") < WISH_TOWN)
	{
		const CvCity& kCity = *apTowns[GC.getGameINLINE().getSorenRandNum(apTowns.size(), "Study wish which town")];
		aiWish[WISH_CITY] = kCity.getID();
		aiWish[WISH_HERITAGE] = kCity.getHeritageMajority();
	}
	aiWish[WISH_STUDENT] = -1;
	aiWish[WISH_LAST_TURN] = iTurn + GC.getDefineINT("MENFOLK_STUDY_WISH_TURNS") * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent() / 100;
	message(kPlayer, getWishText(kPlayer), getButton(), true);
	if (aiWish[WISH_CITY] == ASKED_BY_CHURCH) // a letter
	{
		CvPopupInfo* const pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
		pInfo->setText(getWishText(kPlayer));
		gDLL->getInterfaceIFace()->addPopup(pInfo, kPlayer.getID());
	}
}

CvWString CvUniversity::getWishText(const CvPlayer& kPlayer)
{
	if (!hasWish(kPlayer))
	{
		return CvWString();
	}
	const std::vector<int>& aiWish = kPlayer.m_aiStudyWish;
	const CvCity* const pCity = aiWish[WISH_CITY] >= 0 ? kPlayer.getCity(aiWish[WISH_CITY]) : NULL;
	const bool bKing = aiWish[WISH_CITY] == ASKED_BY_KING;
	if (aiWish[WISH_CITY] >= 0 && pCity == NULL)
	{
		return CvWString();
	}
	if (aiWish[WISH_STUDENT] >= 0)
	{
		return gDLL->getText("TXT_KEY_MENFOLK_STUDY_WISH_BEGUN");
	}
	const int iLeft = std::max(0, aiWish[WISH_LAST_TURN] - GC.getGameINLINE().getGameTurn());
	if (aiWish[WISH_CITY] == ASKED_BY_CHURCH)
	{
		return getChurchText(kPlayer, "TXT_KEY_MENFOLK_STUDY_CHURCH_LETTER") + L" " + gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_TERMS", iLeft, getChurchGold());
	}
	if (bKing)
	{
		return gDLL->getText("TXT_KEY_MENFOLK_STUDY_WISH_KING", getName().GetCString(), iLeft, getGift(true, 1), getGift(true, 3));
	}
	return gDLL->getText("TXT_KEY_MENFOLK_STUDY_WISH_TOWN", CvHeritage::getName(aiWish[WISH_HERITAGE]).GetCString(), pCity->getNameKey(), getName().GetCString(), iLeft, getGift(false, 1), getGift(false, 3));
}

void CvUniversity::thank(CvPlayer& kPlayer, const CvUnit& kExpert)
{
	if (kPlayer.m_aiStudyWish[WISH_CITY] == ASKED_BY_CHURCH)
	{
		endWish(kPlayer);
		changeChurchAttitude(kPlayer, 2);
		message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_CHURCH_THANKS", getChurchText(kPlayer, "TXT_KEY_MENFOLK_STUDY_CHURCH_NAME").GetCString()), kExpert.getButton(), true);
		return;
	}
	const UnitTypes eExpert = kExpert.getUnitType();
	const bool bKing = kPlayer.m_aiStudyWish[WISH_CITY] < 0;
	const int iHeritage = kPlayer.m_aiStudyWish[WISH_HERITAGE];
	CvCity* const pCity = bKing ? NULL : kPlayer.getCity(kPlayer.m_aiStudyWish[WISH_CITY]);
	endWish(kPlayer);
	if (!bKing && pCity == NULL)
	{
		return; // the town is lost
	}
	const int iGold = getGift(bKing, GC.getUnitInfo(eExpert).NBMOD_GetTeachLevel());
	kPlayer.changeGold(iGold);
	if (bKing)
	{
		GET_PLAYER(kPlayer.getParent()).AI_changeAttitudeExtra(kPlayer.getID(), 2);
		message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_THANKS_KING", iGold), getButton(), true);
	}
	else
	{
		CvHeritage::pleased(*pCity, iHeritage);
		message(kPlayer, gDLL->getText("TXT_KEY_MENFOLK_STUDY_THANKS_TOWN", CvHeritage::getName(iHeritage).GetCString(), pCity->getNameKey(), iGold), getButton(), true);
	}
}

void CvUniversity::onLoad(CvPlayer& kPlayer)
{
	if (hasWish(kPlayer) && kPlayer.m_aiStudyWish[WISH_CITY] >= 0)
	{
		int& iHeritage = kPlayer.m_aiStudyWish[WISH_HERITAGE];
		iHeritage = CvHeritage::fromSave(iHeritage);
		if (iHeritage < 0)
		{
			kPlayer.m_aiStudyWish.clear(); // no longer in the XML
		}
	}
}

void CvUniversity::clear(CvPlayer& kPlayer)
{
	for (size_t i = 0; i < kPlayer.m_aStudents.size(); ++i)
	{
		SAFE_DELETE(kPlayer.m_aStudents[i]);
	}
	kPlayer.m_aStudents.clear();
	kPlayer.m_aiStudies.clear();
	kPlayer.m_aiStudyWish.clear();
}

void CvUniversity::close(CvPlayer& kPlayer)
{
	for (size_t i = 0; i < kPlayer.m_aStudents.size(); ++i)
	{
		kPlayer.m_aStudents[i]->updateOwnerCache(-1);
	}
	clear(kPlayer);
}

CvWString CvUniversity::getStudentList(const CvPlayer& kPlayer, bool bChurch)
{
	CvWString szList;
	for (size_t i = 0; i < kPlayer.m_aStudents.size(); ++i)
	{
		if (isClergy((UnitTypes)kPlayer.m_aiStudies[2 * i]) != bChurch)
		{
			continue;
		}
		szList += L"\n" + gDLL->getText("TXT_KEY_MENFOLK_STUDY_STUDENT", kPlayer.m_aStudents[i]->getName().GetCString(), GC.getUnitInfo((UnitTypes)kPlayer.m_aiStudies[2 * i]).getTextKeyWide(),
			std::max(1, kPlayer.m_aiStudies[2 * i + 1] - GC.getGameINLINE().getGameTurn()));
	}
	return szList;
}

CvWString CvUniversity::getHelp(const CvPlayer& kPlayer, bool bChurch)
{
	return getName(bChurch) + L"\n" + gDLL->getText(bChurch ? "TXT_KEY_MENFOLK_STUDY_CHURCH_HELP" : "TXT_KEY_MENFOLK_STUDY_HELP", getNumStudents(kPlayer, bChurch), getPlaces(bChurch)) + getStudentList(kPlayer, bChurch) + (hasWish(kPlayer) ? L"\n\n" + getWishText(kPlayer) : CvWString());
}

void CvUniversity::openPopup(PlayerTypes ePlayer, int iUnitId, bool bChurch)
{
	gDLL->getInterfaceIFace()->addPopup(new CvPopupInfo(BUTTONPOPUP_STUDY, iUnitId, bChurch ? 1 : 0), ePlayer, true);
}

bool CvUniversity::launchPopup(CvPopup* pPopup, CvPopupInfo& info)
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	if (ePlayer == NO_PLAYER || !GET_PLAYER(ePlayer).canTradeWithEurope())
	{
		return false;
	}
	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	CvDLLInterfaceIFaceBase* const pInterface = gDLL->getInterfaceIFace();
	const CvUnit* pUnit = info.getData1() >= 0 ? kPlayer.getEuropeUnitById(info.getData1()) : NULL;
	const bool bChurch = info.getData2() == 1;
	const bool bFull = getNumStudents(kPlayer, bChurch) >= getPlaces(bChurch);
	CvWString szBody;
	if (pUnit != NULL && (bFull || !canStudy(kPlayer, *pUnit)))
	{
		if (!bFull)
		{
			szBody = gDLL->getText("TXT_KEY_MENFOLK_STUDY_CANNOT", pUnit->getName().GetCString()) + L"\n\n";
		}
		pUnit = NULL; // tell why, and who can
		info.setData1(-1);
	}

	pInterface->popupSetHeaderString(pPopup, getName(bChurch));
	if (pUnit == NULL)
	{
		szBody += gDLL->getText("TXT_KEY_MENFOLK_STUDY_PLACES", getNumStudents(kPlayer, bChurch), getPlaces(bChurch)) + getStudentList(kPlayer, bChurch) + L"\n\n";
		if (hasWish(kPlayer))
		{
			szBody += getWishText(kPlayer) + L"\n\n";
		}
		int iWaiting = 0;
		for (int i = 0; i < kPlayer.getNumEuropeUnits(); ++i)
		{
			if (canStudy(kPlayer, *kPlayer.getEuropeUnit(i)))
			{
				++iWaiting;
			}
		}
		szBody += gDLL->getText(bFull ? "TXT_KEY_MENFOLK_STUDY_FULL" : (iWaiting == 0 ? "TXT_KEY_MENFOLK_STUDY_NOBODY" : "TXT_KEY_MENFOLK_STUDY_WHO"));
		pInterface->popupSetBodyString(pPopup, szBody);
		for (int i = 0; i < kPlayer.getNumEuropeUnits() && !bFull; ++i)
		{
			const CvUnit& kUnit = *kPlayer.getEuropeUnit(i);
			if (canStudy(kPlayer, kUnit))
			{
				pInterface->popupAddGenericButton(pPopup, kUnit.getName(), kUnit.getButton(), kUnit.getID());
			}
		}
	}
	else
	{
		int iTooExpensive = 0;
		int iCheapest = 0;
		std::vector< std::pair<std::pair<int, CvWString>, UnitTypes> > aSubjects; // sorted by price, then by name
		for (int i = 0; i < GC.getNumUnitInfos(); ++i)
		{
			const UnitTypes eExpert = (UnitTypes)i;
			if (!isTaught(kPlayer, eExpert, bChurch))
			{
				continue;
			}
			const int iPrice = getPrice(kPlayer, *pUnit, eExpert);
			if (iPrice > kPlayer.getGold())
			{
				++iTooExpensive;
				iCheapest = iCheapest == 0 ? iPrice : std::min(iCheapest, iPrice);
				continue;
			}
			aSubjects.push_back(std::make_pair(std::make_pair(iPrice, CvWString(GC.getUnitInfo(eExpert).getDescription())), eExpert));
		}
		std::sort(aSubjects.begin(), aSubjects.end());
		szBody = gDLL->getText("TXT_KEY_MENFOLK_STUDY_WHAT", pUnit->getName().GetCString());
		if (iTooExpensive > 0)
		{
			szBody += L"\n" + gDLL->getText("TXT_KEY_MENFOLK_STUDY_EXPENSIVE", iTooExpensive, iCheapest);
		}
		pInterface->popupSetBodyString(pPopup, szBody);
		for (size_t i = 0; i < aSubjects.size(); ++i)
		{
			const UnitTypes eExpert = aSubjects[i].second;
			const CvWString szSubject = aSubjects[i].first.first > 0
				? gDLL->getText("TXT_KEY_MENFOLK_STUDY_SUBJECT", GC.getUnitInfo(eExpert).getTextKeyWide(), aSubjects[i].first.first, getTurns(*pUnit, eExpert))
				: gDLL->getText("TXT_KEY_MENFOLK_STUDY_SUBJECT_FREE", GC.getUnitInfo(eExpert).getTextKeyWide(), getTurns(*pUnit, eExpert));
			pInterface->popupAddGenericButton(pPopup, szSubject, GC.getUnitInfo(eExpert).getButton(), eExpert);
		}
	}
	pInterface->popupAddGenericButton(pPopup, gDLL->getText("TXT_KEY_NEVER_MIND"), ARTFILEMGR.getInterfaceArtInfo("INTERFACE_BUTTONS_CANCEL")->getPath(), -1);
	pInterface->popupLaunch(pPopup, false, POPUPSTATE_IMMEDIATE);
	return true;
}

void CvUniversity::onPopup(const CvPopupInfo& info, int iButton)
{
	if (iButton < 0)
	{
		return;
	}
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	if (info.getData1() < 0)
	{
		openPopup(ePlayer, iButton, info.getData2() == 1);
	}
	else
	{
		gDLL->sendPlayerAction(ePlayer, PLAYER_ACTION_STUDY, info.getData1(), iButton, -1);
	}
}
