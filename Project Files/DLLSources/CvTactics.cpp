#include "CvGameCoreDLL.h"
#include "CvTactics.h"
#include "CvMorale.h"
#include "CvBattlefield.h"
#include "CvUnitAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvInfos.h"
#include "CvPopupInfo.h"
#include "CvDLLInterfaceIFaceBase.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <set>

// (not every unit combat is known by name when the DLL is compiled)
enum BranchTypes
{
	BRANCH_NONE,
	BRANCH_GUN,
	BRANCH_MELEE,
	BRANCH_MOUNTED,
	BRANCH_SIEGE,
};

static BranchTypes getBranch(const CvUnit& kUnit)
{
	static const int iGun = GC.getInfoTypeForString("UNITCOMBAT_GUN");
	static const int iMelee = GC.getInfoTypeForString("UNITCOMBAT_MELEE");
	static const int iMounted = GC.getInfoTypeForString("UNITCOMBAT_MOUNTED");
	static const int iSiege = GC.getInfoTypeForString("UNITCOMBAT_SIEGE");
	const int iCombat = kUnit.getUnitCombatType();
	return iCombat < 0 ? BRANCH_NONE : iCombat == iGun ? BRANCH_GUN : iCombat == iMelee ? BRANCH_MELEE : iCombat == iMounted ? BRANCH_MOUNTED
		: iCombat == iSiege ? BRANCH_SIEGE : BRANCH_NONE;
}

static BranchTypes getBranchByName(const std::string& szName)
{
	return szName == "GUN" ? BRANCH_GUN : szName == "MELEE" ? BRANCH_MELEE : szName == "MOUNTED" ? BRANCH_MOUNTED : szName == "SIEGE" ? BRANCH_SIEGE : BRANCH_NONE;
}

struct PhaseInfo
{
	std::string szName; // TXT_KEY_MENFOLK_PHASE_...
	int iCavalry; // defense against cavalry, foot soldiers, artillery (percent)
	int iFoot;
	int iArtillery;
	int iAttack; // strength when it attacks (percent)
	int iVolley; // health an attacker loses before the fight (percent)
	int iShot; // health the enemy loses before this unit attacks (percent)
	int iEscape; // chance to get away when its attack fails (percent)
	int iFlank; // strength when it attacks from the side (percent)
	int iRoom; // so many more have room on the plot
	int iWarCry; // morale the enemies next to it lose when the phase begins
	int iTrap; // health an enemy loses who comes to a plot next to it (percent)
	bool bReload; // after its volley the unit starts again at phase 1
	bool bShare; // its defense protects everybody on the plot
	bool bStop; // who walks into the ambush cannot move on
	bool bHeal;
	bool bVolleyCavalry; // the volley is only for cavalry
};

struct FromInfo
{
	int iTactic;
	int iFirst; // phases
	int iLast;
};

struct TacticInfo
{
	std::string szName; // TXT_KEY_MENFOLK_TACTIC_..., COMMAND_TACTIC_...
	int iYear; // nobody has it before (0: there from the start)
	int iCommonYear; // everybody has it from then on
	bool bNative; // who can have it
	bool bEuropean;
	bool abBranches[BRANCH_SIEGE + 1];
	bool bCover;
	bool bRiding; // a unit that stands still loses a phase
	bool bOverview; // its last phases need somebody who sees the enemy
	bool bFirm; // artillery does not break it up
	int iMarchPhases; // up to here it also builds up on the move
	int iMovedPhase; // where a unit in the last phase falls back to when it moves
	int iLoopPhase; // the phase after the last one (PHASES: stays there)
	int iCommand; // CommandTypes
	std::vector<int> aiReplacedBy;
	std::vector<FromInfo> aFrom; // not empty: a follow-up
	std::vector<int> aiPromotions; // PromotionTypes: the training for it
	std::vector<bool> abOutmaneuvers; // of each tactic
	std::vector<int> aiPairs; // with each tactic on the same plot (percent)
	std::vector<std::pair<int, int> > aFathers; // FatherTypes, percent
	std::vector<std::pair<int, int> > aNations; // CivilizationTypes, percent
	PhaseInfo aPhases[CvTactics::PHASES];
};

struct Rules
{
	bool bTactics;
	int iOutmaneuveredPercent;
	int iOutmaneuverBonus;
	int iHealPercent;
	int iFatherYears;
	int iMilitaryFather;
	int iBaseChance;
	int iChancePerYear;
	int iChancePerExperience;
	int iMostFromExperience;
	int iSpread;
	int iCrowdStart;
	int iCrowdMost;
	int iCrowdArtillery;
	int iCrowdPenalty;
	int iCrowdMostPenalty;
	int iMostPairs;
	int iFlank;
	int iScreen;
	int iFlankPhase;
	int iDrillPercent;
	int iDrillMost;
	std::vector<int> aiLeaders; // PromotionTypes: a step in every tactic for the unit itself
	std::vector<int> aiLeadership; // and for all beside it
	std::vector<int> aiMarch; // and a phase more on the march
};

static std::vector<TacticInfo> aTactics;
static Rules kRules;

// ---- Tactics.xml ----

static std::string trim(const std::string& szText)
{
	const std::string::size_type iFirst = szText.find_first_not_of(" \t\r\n");
	return iFirst == std::string::npos ? std::string() : szText.substr(iFirst, szText.find_last_not_of(" \t\r\n") - iFirst + 1);
}

// what stands between <tag> and </tag>, from iPos on; iPos is then behind it
static bool readTag(const std::string& szText, const char* szTag, std::string::size_type& iPos, std::string& szValue)
{
	const std::string szOpen = std::string("<") + szTag + ">";
	const std::string szClose = std::string("</") + szTag + ">";
	const std::string::size_type iOpen = szText.find(szOpen, iPos);
	const std::string::size_type iClose = iOpen == std::string::npos ? iOpen : szText.find(szClose, iOpen);
	if (iClose == std::string::npos)
	{
		return false;
	}
	szValue = trim(szText.substr(iOpen + szOpen.size(), iClose - iOpen - szOpen.size()));
	iPos = iClose + szClose.size();
	return true;
}

static std::string getTag(const std::string& szText, const char* szTag)
{
	std::string::size_type iPos = 0;
	std::string szValue;
	readTag(szText, szTag, iPos, szValue);
	return szValue;
}

static int getInt(const std::string& szText, const char* szTag, int iDefault = 0)
{
	const std::string szValue = getTag(szText, szTag);
	return szValue.empty() ? iDefault : atoi(szValue.c_str());
}

static std::vector<std::string> getList(const std::string& szText, const char* szTag)
{
	std::vector<std::string> aszList;
	std::stringstream list(getTag(szText, szTag));
	std::string szItem;
	while (std::getline(list, szItem, ','))
	{
		if (!trim(szItem).empty())
		{
			aszList.push_back(trim(szItem));
		}
	}
	return aszList;
}

static std::vector<int> getPromotions(const std::string& szText, const char* szTag)
{
	std::vector<int> aiPromotions;
	const std::vector<std::string> aszNames = getList(szText, szTag);
	for (uint i = 0; i < aszNames.size(); ++i)
	{
		const int iPromotion = GC.getInfoTypeForString(aszNames[i].c_str(), true);
		FAssertMsg(iPromotion >= 0, "Tactics.xml: unknown promotion");
		if (iPromotion >= 0)
		{
			aiPromotions.push_back(iPromotion);
		}
	}
	return aiPromotions;
}

static int findTactic(const std::string& szType)
{
	for (uint i = 0; i < aTactics.size(); ++i)
	{
		if ("TACTIC_" + aTactics[i].szName == szType)
		{
			return i;
		}
	}
	FAssertMsg(false, "Tactics.xml: unknown tactic");
	return CvTactics::NO_TACTIC;
}

// everything it replaces, directly or not, is outmaneuvered
static void addLine(std::vector<bool>& abOutmaneuvers, int iTactic)
{
	for (uint iOld = 0; iOld < aTactics.size(); ++iOld)
	{
		const std::vector<int>& aiNew = aTactics[iOld].aiReplacedBy;
		if (static_cast<int>(iOld) != iTactic && !abOutmaneuvers[iOld] && std::find(aiNew.begin(), aiNew.end(), iTactic) != aiNew.end())
		{
			abOutmaneuvers[iOld] = true;
			addLine(abOutmaneuvers, iOld);
		}
	}
}

static void readTactics()
{
	static bool bRead = false;
	if (bRead)
	{
		return;
	}
	bRead = true;
	std::ifstream input((std::string(gDLL->getModName()) + "Assets/XML/Units/Tactics.xml").c_str());
	std::stringstream buffer;
	buffer << input.rdbuf();
	std::string szText = buffer.str();
	std::string::size_type iComment;
	while ((iComment = szText.find("<!--")) != std::string::npos)
	{
		const std::string::size_type iEnd = szText.find("-->", iComment);
		szText.erase(iComment, iEnd == std::string::npos ? std::string::npos : iEnd + 3 - iComment);
	}

	const std::string szRules = getTag(szText, "Rules");
	kRules.iOutmaneuveredPercent = getInt(szRules, "iOutmaneuveredPercent", 25);
	kRules.iOutmaneuverBonus = getInt(szRules, "iOutmaneuverBonus", 15);
	kRules.iHealPercent = getInt(szRules, "iHealPercent", 5);
	kRules.iFatherYears = getInt(szRules, "iFatherYears", 20);
	kRules.iMilitaryFather = getInt(szRules, "iMilitaryFather", 10);
	kRules.iBaseChance = getInt(szRules, "iBaseChance", 15);
	kRules.iChancePerYear = getInt(szRules, "iChancePerYear", 4);
	kRules.iChancePerExperience = getInt(szRules, "iChancePerExperience", 6);
	kRules.iMostFromExperience = getInt(szRules, "iMostFromExperience", 300);
	kRules.iSpread = getInt(szRules, "iSpread", 60);
	kRules.iCrowdStart = std::max(0, getInt(szRules, "iCrowdStart", 3));
	kRules.iCrowdMost = std::max(kRules.iCrowdStart, getInt(szRules, "iCrowdMost", 6));
	kRules.iCrowdArtillery = std::max(1, getInt(szRules, "iCrowdArtillery", 2));
	kRules.iCrowdPenalty = std::max(0, getInt(szRules, "iCrowdPenalty", 8));
	kRules.iCrowdMostPenalty = std::max(0, getInt(szRules, "iCrowdMostPenalty", 40));
	kRules.iMostPairs = std::max(0, getInt(szRules, "iMostPairs", 25));
	kRules.iFlank = getInt(szRules, "iFlank", 15);
	kRules.iScreen = getInt(szRules, "iScreen", 15);
	kRules.iFlankPhase = getInt(szRules, "iFlankPhase", 3);
	kRules.iDrillPercent = std::max(0, getInt(szRules, "iDrillPercent", 10));
	kRules.iDrillMost = std::max(0, getInt(szRules, "iDrillMost", 4));
	kRules.aiLeaders = getPromotions(szRules, "Leaders");
	kRules.aiLeadership = getPromotions(szRules, "Leadership");
	kRules.aiMarch = getPromotions(szRules, "LeadershipOnTheMarch");

	CvBattlefield::Rules& kField = CvBattlefield::getRules();
	kField.iOverviewPhase = range(getInt(szRules, "iOverviewPhase", 3), 2, CvTactics::PHASES + 0);
	kField.iOverviewNear = range(getInt(szRules, "iOverviewNear", 2), 0, 5);
	kField.iOverviewSight = range(getInt(szRules, "iOverviewSight", 3), 0, 5);
	kField.iOverviewHill = range(getInt(szRules, "iOverviewHill", 2), 0, 5);
	kField.iOrdersTurns = std::max(0, getInt(szRules, "iOrdersTurns", 2));
	kField.iOrdersMorale = std::max(0, getInt(szRules, "iOrdersMorale", 10));
	kField.iLeaderMorale = std::max(0, getInt(szRules, "iLeaderMorale", 20));
	kField.iOrdersMostMorale = range(getInt(szRules, "iOrdersMostMorale", 85), 0, 100);
	kField.iScoutSight = range(getInt(szRules, "iScoutSight", 2), 0, 4);
	kField.iPromotionSight = range(getInt(szRules, "iPromotionSight", 1), 0, 4);
	kField.aiSightPromotions = getPromotions(szRules, "LongSight");

	std::vector<std::string> aszTactics;
	std::string::size_type iPos = 0;
	std::string szTactic;
	while (readTag(szText, "Tactic", iPos, szTactic))
	{
		TacticInfo kTactic;
		const std::string szType = getTag(szTactic, "Type");
		kTactic.szName = szType.substr(std::min<std::string::size_type>(szType.size(), 7)); // TACTIC_
		kTactic.iYear = getInt(szTactic, "iYear");
		kTactic.iCommonYear = getInt(szTactic, "iCommonYear");
		const std::string szWho = getTag(szTactic, "Who");
		kTactic.bNative = szWho == "NATIVE" || szWho == "ALL";
		kTactic.bEuropean = szWho != "NATIVE";
		for (int i = 0; i <= BRANCH_SIEGE; ++i)
		{
			kTactic.abBranches[i] = false;
		}
		const std::vector<std::string> aszCombats = getList(szTactic, "Combats");
		for (uint i = 0; i < aszCombats.size(); ++i)
		{
			kTactic.abBranches[getBranchByName(aszCombats[i])] = true;
		}
		kTactic.abBranches[BRANCH_NONE] = false;
		kTactic.bCover = getInt(szTactic, "bCover") != 0;
		kTactic.bRiding = getInt(szTactic, "bRiding") != 0;
		kTactic.bOverview = getInt(szTactic, "bOverview") != 0;
		kTactic.bFirm = getInt(szTactic, "bFirm") != 0;
		kTactic.iMarchPhases = range(getInt(szTactic, "iMarchPhases", 1), 1, CvTactics::PHASES + 0);
		kTactic.iMovedPhase = range(getInt(szTactic, "iMovedPhase", kTactic.iMarchPhases), 1, CvTactics::PHASES + 0);
		kTactic.iLoopPhase = range(getInt(szTactic, "iLoopPhase", CvTactics::PHASES), 1, CvTactics::PHASES + 0);
		kTactic.iCommand = GC.getInfoTypeForString(("COMMAND_" + szType).c_str(), true);
		kTactic.aiPromotions = getPromotions(szTactic, "Promotions");
		const std::vector<std::string> aszBreeding = getList(szTactic, "Inspiration");
		for (uint i = 0; i < aszBreeding.size(); ++i)
		{
			const std::string::size_type iColon = aszBreeding[i].find(':');
			const std::string szWhose = trim(aszBreeding[i].substr(0, iColon));
			const int iPercent = iColon == std::string::npos ? 100 : atoi(aszBreeding[i].substr(iColon + 1).c_str());
			const int iType = GC.getInfoTypeForString(szWhose.c_str(), true);
			FAssertMsg(iType >= 0, "Tactics.xml: unknown father or nation");
			if (iType >= 0)
			{
				(szWhose.compare(0, 7, "FATHER_") == 0 ? kTactic.aFathers : kTactic.aNations).push_back(std::make_pair(iType, iPercent));
			}
		}

		std::string::size_type iPhasePos = 0;
		std::string szPhase;
		for (int iPhase = 0; iPhase < CvTactics::PHASES; ++iPhase)
		{
			if (!readTag(szTactic, "Phase", iPhasePos, szPhase))
			{
				FAssertMsg(false, "Tactics.xml: a tactic needs five phases");
				szPhase.clear();
			}
			PhaseInfo& kPhase = kTactic.aPhases[iPhase];
			kPhase.szName = getTag(szPhase, "Name");
			kPhase.iCavalry = getInt(szPhase, "iCavalry");
			kPhase.iFoot = getInt(szPhase, "iFoot");
			kPhase.iArtillery = getInt(szPhase, "iArtillery");
			kPhase.iAttack = getInt(szPhase, "iAttack");
			kPhase.iVolley = getInt(szPhase, "iVolley");
			kPhase.iShot = getInt(szPhase, "iShot");
			kPhase.iEscape = getInt(szPhase, "iEscape");
			kPhase.iTrap = getInt(szPhase, "iTrap");
			kPhase.iFlank = getInt(szPhase, "iFlank");
			kPhase.iRoom = getInt(szPhase, "iRoom");
			kPhase.iWarCry = getInt(szPhase, "iWarCry");
			kPhase.bReload = getInt(szPhase, "bReload") != 0;
			kPhase.bShare = getInt(szPhase, "bShare") != 0;
			kPhase.bStop = getInt(szPhase, "bStop") != 0;
			kPhase.bHeal = getInt(szPhase, "bHeal") != 0;
			kPhase.bVolleyCavalry = getInt(szPhase, "bVolleyCavalry") != 0;
		}
		aTactics.push_back(kTactic);
		aszTactics.push_back(szTactic);
	}

	// now all the names are known
	for (uint i = 0; i < aTactics.size(); ++i)
	{
		const std::vector<std::string> aszNew = getList(aszTactics[i], "ReplacedBy");
		for (uint j = 0; j < aszNew.size(); ++j)
		{
			const int iNew = findTactic(aszNew[j]);
			if (iNew != CvTactics::NO_TACTIC)
			{
				aTactics[i].aiReplacedBy.push_back(iNew);
			}
		}
	}
	for (uint i = 0; i < aTactics.size(); ++i)
	{
		const std::vector<std::string> aszFrom = getList(aszTactics[i], "From"); // TACTIC_X:first phase:last phase
		for (uint j = 0; j < aszFrom.size(); ++j)
		{
			const std::string::size_type iColon = aszFrom[j].find(':');
			const std::string::size_type iSecond = iColon == std::string::npos ? iColon : aszFrom[j].find(':', iColon + 1);
			FromInfo kFrom;
			kFrom.iTactic = findTactic(trim(aszFrom[j].substr(0, iColon)));
			kFrom.iFirst = iColon == std::string::npos ? 1 : range(atoi(aszFrom[j].substr(iColon + 1).c_str()), 1, CvTactics::PHASES + 0);
			kFrom.iLast = iSecond == std::string::npos ? CvTactics::PHASES + 0 : range(atoi(aszFrom[j].substr(iSecond + 1).c_str()), kFrom.iFirst, CvTactics::PHASES + 0);
			if (kFrom.iTactic != CvTactics::NO_TACTIC && kFrom.iTactic != static_cast<int>(i))
			{
				aTactics[i].aFrom.push_back(kFrom);
			}
		}
	}
	for (uint i = 0; i < aTactics.size(); ++i) // (a line that leads back to its beginning would never end)
	{
		std::vector<bool> abBefore(aTactics.size(), false);
		addLine(abBefore, i);
		for (uint j = 0; j < aTactics[i].aiReplacedBy.size(); ++j)
		{
			if (aTactics[i].aiReplacedBy[j] == static_cast<int>(i) || abBefore[aTactics[i].aiReplacedBy[j]])
			{
				FAssertMsg(false, "Tactics.xml: a tactic is replaced by one that came before it");
				aTactics[i].aiReplacedBy.clear();
			}
		}
	}
	for (uint i = 0; i < aTactics.size(); ++i)
	{
		aTactics[i].abOutmaneuvers.assign(aTactics.size(), false);
		addLine(aTactics[i].abOutmaneuvers, i);
		const std::vector<std::string> aszOld = getList(aszTactics[i], "Outmaneuvers");
		for (uint j = 0; j < aszOld.size(); ++j)
		{
			const int iOld = findTactic(aszOld[j]);
			if (iOld != CvTactics::NO_TACTIC)
			{
				aTactics[i].abOutmaneuvers[iOld] = true;
			}
		}
	}
	for (uint i = 0; i < aTactics.size(); ++i)
	{
		aTactics[i].aiPairs.assign(aTactics.size(), 0);
	}
	std::string::size_type iPairPos = 0;
	std::string szPair;
	while (readTag(szText, "Pair", iPairPos, szPair)) // TACTIC_X, TACTIC_Y: percent
	{
		const std::string::size_type iComma = szPair.find(',');
		const std::string::size_type iColon = szPair.find(':');
		if (iComma == std::string::npos || iColon == std::string::npos || iColon < iComma)
		{
			FAssertMsg(false, "Tactics.xml: a pair is TACTIC_X, TACTIC_Y: percent");
			continue;
		}
		const int iFirst = findTactic(trim(szPair.substr(0, iComma)));
		const int iSecond = findTactic(trim(szPair.substr(iComma + 1, iColon - iComma - 1)));
		if (iFirst != CvTactics::NO_TACTIC && iSecond != CvTactics::NO_TACTIC)
		{
			aTactics[iFirst].aiPairs[iSecond] = aTactics[iSecond].aiPairs[iFirst] = atoi(szPair.substr(iColon + 1).c_str());
		}
	}
	kRules.bTactics = !aTactics.empty() && getInt(szRules, "bTactics", 1) != 0;
}

static int getNumTactics()
{
	readTactics();
	return aTactics.size();
}

static bool isTactic(int iTactic)
{
	return iTactic >= 0 && iTactic < getNumTactics();
}

bool CvTactics::isActive()
{
	readTactics();
	return kRules.bTactics;
}

static CvWString getTacticName(int iTactic)
{
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_TACTIC_%s", aTactics[iTactic].szName.c_str()).c_str());
}

static CvWString getPhaseName(int iTactic, int iPhase)
{
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_PHASE_%s", aTactics[iTactic].aPhases[iPhase - 1].szName.c_str()).c_str());
}

// (NULL: nothing is in effect)
static const PhaseInfo* getPhaseInfo(const CvUnit& kUnit)
{
	const int iPhase = kUnit.getTacticPhase();
	return iPhase > 0 && iPhase <= CvTactics::PHASES && isTactic(kUnit.getTactic()) ? &aTactics[kUnit.getTactic()].aPhases[iPhase - 1] : NULL;
}

// the weak points of an outmaneuvered tactic stay
static int getReduced(int iValue, int iStrength)
{
	return iValue > 0 ? iValue * iStrength / 100 : iValue;
}

static int getNextPhase(int iTactic, int iPhase)
{
	return iPhase >= CvTactics::PHASES ? aTactics[iTactic].iLoopPhase : iPhase + 1;
}

static CvWString getPhases(const FromInfo& kFrom)
{
	return kFrom.iFirst == kFrom.iLast ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_ONE_PHASE", kFrom.iFirst) : gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASES", kFrom.iFirst, kFrom.iLast);
}

// what the follow-up grows out of
static CvWString getSources(int iTactic)
{
	CvWString szList;
	const std::vector<FromInfo>& aFrom = aTactics[iTactic].aFrom;
	for (uint i = 0; i < aFrom.size(); ++i)
	{
		if (GC.getGameINLINE().getGameTurnYear() >= aTactics[aFrom[i].iTactic].iYear)
		{
			szList += (szList.empty() ? L"" : L", ") + getTacticName(aFrom[i].iTactic) + L" (" + getPhases(aFrom[i]) + L")";
		}
	}
	return szList;
}

// (it has attacked in its last turn, or bears wounds)
bool CvTactics::isSecret(const CvUnit& kUnit)
{
	return isTactic(kUnit.getTactic()) && aTactics[kUnit.getTactic()].bCover && !kUnit.isMadeAttack() && !kUnit.isHurt();
}

static const int BROKEN_PHASES = 2; // lost under artillery fire

static int getBrokenPhase(int iTactic, int iPhase)
{
	return aTactics[iTactic].bFirm ? iPhase : std::max(std::min(1, iPhase), iPhase - BROKEN_PHASES);
}

static int getSpeedPercent()
{
	return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent());
}

// ---- training ----

static bool hasOneOf(const CvUnit& kUnit, const std::vector<int>& aiPromotions)
{
	for (uint i = 0; i < aiPromotions.size(); ++i)
	{
		if (kUnit.isHasPromotion(static_cast<PromotionTypes>(aiPromotions[i])))
		{
			return true;
		}
	}
	return false;
}

bool CvTactics::isLeader(const CvUnit& kUnit)
{
	return isActive() && (kUnit.getLeaderUnitType() != NO_UNIT || hasOneOf(kUnit, kRules.aiLeaders) || hasOneOf(kUnit, kRules.aiLeadership));
}

bool CvTactics::isMounted(const CvUnit& kUnit)
{
	return getBranch(kUnit) == BRANCH_MOUNTED;
}

// (a group moves one after the other: its leader may still be behind, or ahead already)
static bool isLedBy(const CvUnit& kUnit, const std::vector<int>& aiPromotions)
{
	if (aiPromotions.empty())
	{
		return false;
	}
	if (hasOneOf(kUnit, aiPromotions))
	{
		return true;
	}
	const CvPlot* const pPlot = kUnit.plot();
	if (pPlot != NULL && pPlot->getNumUnits() > 1)
	{
		CLLNode<IDInfo>* pNode = pPlot->headUnitNode();
		while (pNode != NULL)
		{
			const CvUnit* const pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pPlot->nextUnitNode(pNode);
			if (pLoopUnit != NULL && pLoopUnit->getTeam() == kUnit.getTeam() && pLoopUnit->getDomainType() == DOMAIN_LAND && !pLoopUnit->isCargo() && hasOneOf(*pLoopUnit, aiPromotions))
			{
				return true;
			}
		}
	}
	const CvSelectionGroup* const pGroup = kUnit.getGroup();
	if (pGroup != NULL && pGroup->getNumUnits() > 1)
	{
		CLLNode<IDInfo>* pNode = pGroup->headUnitNode();
		while (pNode != NULL)
		{
			const CvUnit* const pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pGroup->nextUnitNode(pNode);
			if (pLoopUnit != NULL && hasOneOf(*pLoopUnit, aiPromotions))
			{
				return true;
			}
		}
	}
	return false;
}

int CvTactics::getDrill(const CvUnit& kUnit, int iTactic, CvWString* pszNames)
{
	if (!isTactic(iTactic) || kRules.iDrillMost <= 0)
	{
		return 0;
	}
	const std::vector<int>& aiPromotions = aTactics[iTactic].aiPromotions;
	int iDrill = 0;
	for (uint i = 0; i < aiPromotions.size(); ++i)
	{
		if (kUnit.isHasPromotion(static_cast<PromotionTypes>(aiPromotions[i])))
		{
			++iDrill;
			if (pszNames != NULL)
			{
				*pszNames += (pszNames->empty() ? L"" : L", ") + CvWString(GC.getPromotionInfo(static_cast<PromotionTypes>(aiPromotions[i])).getDescription());
			}
		}
	}
	if (hasOneOf(kUnit, kRules.aiLeaders))
	{
		++iDrill;
		if (pszNames != NULL)
		{
			*pszNames += (pszNames->empty() ? L"" : L", ") + gDLL->getText("TXT_KEY_MENFOLK_TACTIC_DRILL_LEADER");
		}
	}
	const bool bLeadership = (pszNames != NULL || iDrill < kRules.iDrillMost) && isLedBy(kUnit, kRules.aiLeadership);
	if (bLeadership || kUnit.isLed())
	{
		++iDrill;
		if (pszNames != NULL)
		{
			*pszNames += (pszNames->empty() ? L"" : L", ") + gDLL->getText(bLeadership ? "TXT_KEY_MENFOLK_TACTIC_DRILL_LEADERSHIP" : "TXT_KEY_MENFOLK_TACTIC_DRILL_ORDERS");
		}
	}
	return std::min(iDrill, kRules.iDrillMost);
}

int CvTactics::getDrillPercent(const CvUnit& kUnit, int iTactic)
{
	return 100 + kRules.iDrillPercent * getDrill(kUnit, iTactic);
}

int CvTactics::getStartPhase(const CvUnit& kUnit, int iTactic)
{
	return getDrill(kUnit, iTactic) > 0 ? 2 : 1;
}

int CvTactics::getMarchPhases(const CvUnit& kUnit, int iTactic)
{
	const int iPhases = aTactics[iTactic].iMarchPhases;
	return iPhases < PHASES - 1 && isLedBy(kUnit, kRules.aiMarch) ? iPhases + 1 : iPhases;
}

// the phase in which the next turn begins, going by what the unit has done in this one
int CvTactics::getTurnPhase(const CvUnit& kUnit, int iTactic, int iPhase, bool bMarched, bool* pbHeldBack)
{
	const int iNext = getFreePhase(kUnit, iTactic, iPhase, bMarched);
	const int iMost = CvBattlefield::getRules().iOverviewPhase;
	if (aTactics[iTactic].bOverview && iNext > iPhase && iNext > iMost && !CvBattlefield::hasOverview(kUnit))
	{
		if (pbHeldBack != NULL)
		{
			*pbHeldBack = true;
		}
		return std::max(iPhase, iMost);
	}
	return iNext;
}

int CvTactics::getFreePhase(const CvUnit& kUnit, int iTactic, int iPhase, bool bMarched)
{
	const TacticInfo& kTactic = aTactics[iTactic];
	if (iPhase == 0)
	{
		return getStartPhase(kUnit, iTactic);
	}
	if (kUnit.isMadeAttack())
	{
		return iPhase;
	}
	if (bMarched)
	{
		return iPhase < getMarchPhases(kUnit, iTactic) || kTactic.iMarchPhases == PHASES ? getNextPhase(iTactic, iPhase) : iPhase;
	}
	return kTactic.bRiding ? std::max(1, iPhase - 1) : getNextPhase(iTactic, iPhase);
}

// ---- who knows what ----

bool CvTactics::isForPlayer(const CvPlayer& kPlayer, int iTactic)
{
	return kPlayer.isNative() ? aTactics[iTactic].bNative : aTactics[iTactic].bEuropean;
}

// CvPlayer::m_aiTactics: -1 for a tactic the nation has, otherwise its experience with it
bool CvTactics::isKnown(const CvPlayer& kPlayer, int iTactic)
{
	if (!isTactic(iTactic) || !isForPlayer(kPlayer, iTactic))
	{
		return false;
	}
	if (!kPlayer.isNative() && !kPlayer.isColonialNation()) // the king's army goes with the times
	{
		return GC.getGameINLINE().getGameTurnYear() >= aTactics[iTactic].iYear;
	}
	if (iTactic >= static_cast<int>(kPlayer.m_aiTactics.size())) // the first turn of a game which starts late, see start()
	{
		return GC.getGameINLINE().getGameTurnYear() >= aTactics[iTactic].iYear;
	}
	return aTactics[iTactic].iYear <= 0 || kPlayer.m_aiTactics[iTactic] < 0;
}

bool CvTactics::isFatherIn(const CvPlayer& kPlayer, int iTactic)
{
	const std::vector<std::pair<int, int> >& aFathers = aTactics[iTactic].aFathers;
	for (uint i = 0; i < aFathers.size(); ++i)
	{
		if (GC.getGameINLINE().getFatherTeam(static_cast<FatherTypes>(aFathers[i].first)) == kPlayer.getTeam())
		{
			return true;
		}
	}
	return false;
}

int CvTactics::getInspiration(const CvPlayer& kPlayer, int iTactic)
{
	static const int iMilitary = GC.getInfoTypeForString("FATHERCATEGORY_MILITARY");
	const TacticInfo& kTactic = aTactics[iTactic];
	int iPercent = 0;
	for (uint i = 0; i < kTactic.aNations.size(); ++i)
	{
		if (kTactic.aNations[i].first == static_cast<int>(kPlayer.getCivilizationType()))
		{
			iPercent += kTactic.aNations[i].second;
		}
	}
	for (int iFather = 0; iFather < GC.getNumFatherInfos(); ++iFather)
	{
		const FatherTypes eFather = static_cast<FatherTypes>(iFather);
		if (GC.getGameINLINE().getFatherTeam(eFather) != kPlayer.getTeam())
		{
			continue;
		}
		if (static_cast<int>(GC.getFatherInfo(eFather).getFatherCategory()) == iMilitary)
		{
			iPercent += kRules.iMilitaryFather;
		}
		for (uint i = 0; i < kTactic.aFathers.size(); ++i)
		{
			if (kTactic.aFathers[i].first == iFather)
			{
				iPercent += kTactic.aFathers[i].second;
			}
		}
	}
	return iPercent;
}

int CvTactics::getChance(const CvPlayer& kPlayer, int iTactic)
{
	const TacticInfo& kTactic = aTactics[iTactic];
	int iYears = GC.getGameINLINE().getGameTurnYear() - kTactic.iYear;
	if (iYears < 0 && (iYears < -kRules.iFatherYears || !isFatherIn(kPlayer, iTactic))) // a great soldier is ahead of his time
	{
		return 0;
	}
	iYears = std::max(0, iYears);

	int iNations = 0;
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		if (eOther != kPlayer.getID() && kOther.isAlive() && kOther.isNative() == kPlayer.isNative() && (kOther.isNative() || kOther.isColonialNation())
			&& GET_TEAM(kPlayer.getTeam()).isHasMet(kOther.getTeam()) && isKnown(kOther, iTactic))
		{
			++iNations;
		}
	}
	const int iExperience = iTactic < static_cast<int>(kPlayer.m_aiTactics.size()) ? std::max(0, kPlayer.m_aiTactics[iTactic]) : 0;
	const int iChance = kRules.iBaseChance + kRules.iChancePerYear * iYears + kRules.iSpread * std::min(3, iNations)
		+ std::min(kRules.iMostFromExperience, std::min(10000, iExperience) * kRules.iChancePerExperience);
	return std::min(5000, iChance * (100 + getInspiration(kPlayer, iTactic)) / 100 * 100 / getSpeedPercent());
}

void CvTactics::start(CvPlayer& kPlayer)
{
	// a game which starts late, or a save from before: what is halfway from its first year to the year when everybody has it is known,
	// what is newer still has to be devised
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	for (int iTactic = kPlayer.m_aiTactics.size(); iTactic < getNumTactics(); ++iTactic)
	{
		kPlayer.m_aiTactics.push_back(2 * iYear >= aTactics[iTactic].iYear + aTactics[iTactic].iCommonYear ? -1 : 0);
	}
}

void CvTactics::learn(CvPlayer& kPlayer, int iTactic, bool bInvented)
{
	bool bFirst = true;
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		bFirst = bFirst && !(kOther.isAlive() && kOther.isNative() == kPlayer.isNative() && (kOther.isNative() || kOther.isColonialNation()) && isKnown(kOther, iTactic));
	}
	kPlayer.m_aiTactics[iTactic] = -1;

	// the men are drilled in the new manner
	int iDrilled = 0;
	int iLoop;
	for (CvUnit* pUnit = kPlayer.firstUnit(&iLoop); pUnit != NULL; pUnit = kPlayer.nextUnit(&iLoop))
	{
		const int iOld = pUnit->getTactic();
		if (!aTactics[iTactic].aFrom.empty() || !isTactic(iOld) || !canHave(*pUnit, iTactic))
		{
			continue;
		}
		const std::vector<int>& aiNew = aTactics[iOld].aiReplacedBy;
		if (std::find(aiNew.begin(), aiNew.end(), iTactic) != aiNew.end())
		{
			pUnit->setTactic(iTactic, std::min(1, pUnit->getTacticPhase()));
			++iDrilled;
		}
	}

	if (kPlayer.isHuman())
	{
		CvWString szText = gDLL->getText(bInvented ? "TXT_KEY_MENFOLK_TACTIC_INVENTED" : "TXT_KEY_MENFOLK_TACTIC_ADOPTED", getTacticName(iTactic).GetCString());
		if (iDrilled > 0)
		{
			szText += L" " + gDLL->getText("TXT_KEY_MENFOLK_TACTIC_DRILLED", iDrilled);
		}
		gDLL->UI().addPlayerMessage(kPlayer.getID(), true, GC.getEVENT_MESSAGE_TIME(), szText, Coordinates::invalidCoord(), "AS2D_POSITIVE_DINK", MESSAGE_TYPE_MAJOR_EVENT, getButton(iTactic), COLOR_GREEN);
		if (bInvented)
		{
			CvPopupInfo* pInfo = new CvPopupInfo(BUTTONPOPUP_TEXT);
			pInfo->setText(szText + (aTactics[iTactic].aFrom.empty() ? CvWString() : NEWLINE + gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_FROM", getSources(iTactic).GetCString())) + NEWLINE + NEWLINE + gDLL->getText(CvString::format("TXT_KEY_MENFOLK_TACTIC_HISTORY_%s", aTactics[iTactic].szName.c_str()).c_str()));
			gDLL->getInterfaceIFace()->addPopup(pInfo, kPlayer.getID());
		}
	}
	if (!bFirst || !bInvented)
	{
		return;
	}
	for (PlayerTypes eOther = FIRST_PLAYER; eOther < NUM_PLAYER_TYPES; ++eOther)
	{
		const CvPlayer& kOther = GET_PLAYER(eOther);
		if (eOther != kPlayer.getID() && kOther.isAlive() && kOther.isHuman() && GET_TEAM(kOther.getTeam()).isHasMet(kPlayer.getTeam()) && !isKnown(kOther, iTactic))
		{
			gDLL->UI().addPlayerMessage(eOther, false, GC.getEVENT_MESSAGE_TIME(), gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RIVAL", kPlayer.getCivilizationAdjectiveKey(), getTacticName(iTactic).GetCString()),
				Coordinates::invalidCoord(), NULL, MESSAGE_TYPE_MINOR_EVENT, getButton(iTactic));
		}
	}
}

// among the icons of the resources. The unit which is selected goes first, then our own, then an enemy whose tactic is no secret.
const char* CvTactics::getMapIcon(const CvPlot& kPlot, CvWStringBuffer& szHelp, bool& bEnemy)
{
	if (!isActive() || !kPlot.isActiveVisible(false))
	{
		return NULL;
	}
	const TeamTypes eTeam = GC.getGameINLINE().getActiveTeam();
	const CvUnit* pBest = NULL;
	int iBest = 0;
	for (int i = 0; i < kPlot.getNumUnits(); ++i)
	{
		const CvUnit* pUnit = kPlot.getUnitByIndex(i);
		if (pUnit == NULL || pUnit->getTacticPhase() <= 0 || !isTactic(pUnit->getTactic()) || pUnit->isInvisible(eTeam, false))
		{
			continue;
		}
		const bool bOurs = pUnit->getTeam() == eTeam;
		if (!bOurs && (isSecret(*pUnit) || !pUnit->isEnemy(eTeam)))
		{
			continue;
		}
		const int iValue = (bOurs ? 10 : 0) + (bOurs && pUnit->IsSelected() ? 100 : 0) + pUnit->getTacticPhase();
		if (iValue > iBest)
		{
			iBest = iValue;
			pBest = pUnit;
		}
	}
	if (pBest == NULL)
	{
		return NULL;
	}

	// (the game keeps the pointer for a while)
	static std::map<std::pair<int, int>, CvString> s_aszIcons;
	CvString& szIcon = s_aszIcons[std::make_pair(pBest->getTactic(), pBest->getTacticPhase())];
	if (szIcon.empty())
	{
		szIcon = getButton(pBest->getTactic());
		const std::string::size_type iEnd = szIcon.rfind(".dds");
		if (iEnd != std::string::npos && szIcon.find("Menfolk_tactic_") != std::string::npos)
		{
			szIcon.insert(iEnd, CvString::format("_%d", pBest->getTacticPhase()));
		}
	}
	bEnemy = pBest->getTeam() != eTeam;
	szHelp.append(pBest->getName());
	appendUnitHelp(szHelp, *pBest);
	return szIcon.c_str();
}

void CvTactics::doPlayerTurn(PlayerTypes ePlayer)
{
	CvMorale::startTurn();
	CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	if (!isActive() || (!kPlayer.isNative() && !kPlayer.isColonialNation()))
	{
		return;
	}
	start(kPlayer);
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		if (!isForPlayer(kPlayer, iTactic) || isKnown(kPlayer, iTactic))
		{
			continue;
		}
		if (iYear >= aTactics[iTactic].iCommonYear)
		{
			learn(kPlayer, iTactic, false);
			continue;
		}
		const int iChance = getChance(kPlayer, iTactic);
		if (iChance > 0 && static_cast<int>(GC.getGameINLINE().getSorenRandNum(10000, "Menfolk tactic")) < iChance)
		{
			learn(kPlayer, iTactic, true);
		}
	}
}

// The unit has fought: what does its nation learn from it?
void CvTactics::addExperience(const CvUnit& kUnit, const CvUnit& kEnemy)
{
	CvPlayer& kPlayer = GET_PLAYER(kUnit.getOwnerINLINE());
	if ((!kPlayer.isNative() && !kPlayer.isColonialNation()) || kEnemy.getUnitInfo().isAnimal())
	{
		return;
	}
	const bool bBeaten = isOutmaneuvered(kUnit, kEnemy);
	const int iEnemyTactic = kEnemy.getTacticPhase() > 0 ? kEnemy.getTactic() : NO_TACTIC;
	for (int iTactic = 0; iTactic < static_cast<int>(kPlayer.m_aiTactics.size()) && iTactic < getNumTactics(); ++iTactic)
	{
		if (kPlayer.m_aiTactics[iTactic] < 0 || !isForPlayer(kPlayer, iTactic))
		{
			continue;
		}
		const TacticInfo& kTactic = aTactics[iTactic];
		int iExperience = 0;
		if (iEnemyTactic == iTactic)
		{
			iExperience = bBeaten ? 6 : 4; // seen with their own eyes
		}
		else if (isTactic(iEnemyTactic) && kTactic.abOutmaneuvers[iEnemyTactic])
		{
			iExperience = bBeaten ? 4 : 2; // the answer to what they were up against
		}
		else if (canHave(kUnit, iTactic) && isTactic(kUnit.getTactic()) && kTactic.abOutmaneuvers[kUnit.getTactic()])
		{
			iExperience = 1; // the limits of the old way
		}
		// (what lies far ahead is not thought of yet)
		if (iExperience > 0 && GC.getGameINLINE().getGameTurnYear() >= kTactic.iYear - 2 * kRules.iFatherYears)
		{
			kPlayer.m_aiTactics[iTactic] = std::min(1000, kPlayer.m_aiTactics[iTactic] + iExperience);
		}
	}
}

// ---- the commands ----

const char* CvTactics::getButton(int iTactic)
{
	return isTactic(iTactic) && aTactics[iTactic].iCommand >= 0 ? GC.getCommandInfo(static_cast<CommandTypes>(aTactics[iTactic].iCommand)).getButton() : "";
}

bool CvTactics::isTacticCommand(CommandTypes eCommand)
{
	return eCommand == COMMAND_TACTIC_END || getCommandTactic(eCommand) != NO_TACTIC;
}

int CvTactics::getCommandTactic(CommandTypes eCommand)
{
	if (eCommand < 0)
	{
		return NO_TACTIC;
	}
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		if (aTactics[iTactic].iCommand == static_cast<int>(eCommand))
		{
			return iTactic;
		}
	}
	return NO_TACTIC;
}

bool CvTactics::isCover(const CvPlot* pPlot)
{
	if (pPlot == NULL || pPlot->isWater() || pPlot->isCity())
	{
		return false;
	}
	const FeatureTypes eFeature = pPlot->getFeatureType();
	if (eFeature == NO_FEATURE)
	{
		return false;
	}

	// by the names of the features, looked up once
	static std::vector<bool> abCover;
	if (abCover.empty())
	{
		const char* aszNames[] = { "FOREST", "JUNGLE", "GROVES", "MANGROVE", "SWAMP", "BOG", "THICKET" };
		for (int iFeature = 0; iFeature < GC.getNumFeatureInfos(); ++iFeature)
		{
			const char* szType = GC.getFeatureInfo((FeatureTypes)iFeature).getType();
			bool bCover = false;
			for (int i = 0; i < 7; ++i)
			{
				bCover = bCover || strstr(szType, aszNames[i]) != NULL;
			}
			abCover.push_back(bCover);
		}
	}
	return abCover[eFeature];
}

bool CvTactics::canHave(const CvUnit& kUnit, int iTactic)
{
	if (!isActive() || !isTactic(iTactic) || kUnit.getDomainType() != DOMAIN_LAND || kUnit.getUnitInfo().isAnimal() || !kUnit.canFight() || kUnit.isUnarmed()) // (no ambush by pioneers)
	{
		return false;
	}
	return isForPlayer(GET_PLAYER(kUnit.getOwnerINLINE()), iTactic) && aTactics[iTactic].abBranches[getBranch(kUnit)];
}

bool CvTactics::isSuperseded(const CvUnit& kUnit, int iTactic)
{
	const std::vector<int>& aiNew = aTactics[iTactic].aiReplacedBy;
	for (uint i = 0; i < aiNew.size(); ++i)
	{
		// (if the unit cannot have that one, perhaps one that comes after it)
		// (a follow-up needs the old one)
		if ((aTactics[aiNew[i]].aFrom.empty() && canHave(kUnit, aiNew[i]) && isKnown(GET_PLAYER(kUnit.getOwnerINLINE()), aiNew[i])) || isSuperseded(kUnit, aiNew[i]))
		{
			return true;
		}
	}
	return false;
}

int CvTactics::getEntryPhase(const CvUnit& kUnit, int iTactic)
{
	const std::vector<FromInfo>& aFrom = aTactics[iTactic].aFrom;
	const bool bRested = !kUnit.isMadeAttack() && !kUnit.hasMarchedOrFought(); // (nobody forms up faster by changing his mind after a fight)
	if (aFrom.empty())
	{
		return bRested ? getStartPhase(kUnit, iTactic) : 1;
	}
	const int iPhase = kUnit.getTacticPhase();
	for (uint i = 0; i < aFrom.size(); ++i)
	{
		if (kUnit.getTactic() == aFrom[i].iTactic && iPhase >= aFrom[i].iFirst && iPhase <= aFrom[i].iLast && isInEffect(kUnit)) // (nobody grows out of an ambush in the open)
		{
			const int iEntry = std::max(1, bRested && getDrill(kUnit, iTactic) > 0 ? iPhase : iPhase - 1); // (trained men lose nothing by the change)
			const int iMost = CvBattlefield::getRules().iOverviewPhase;
			return aTactics[iTactic].bOverview && iEntry > iMost && !CvBattlefield::hasOverview(kUnit) ? iMost : iEntry;
		}
	}
	return 0;
}

bool CvTactics::isWithinReach(const CvUnit& kUnit, int iTactic)
{
	const std::vector<FromInfo>& aFrom = aTactics[iTactic].aFrom;
	for (uint i = 0; i < aFrom.size(); ++i)
	{
		const int iFrom = aFrom[i].iTactic;
		if (kUnit.getTactic() == iFrom || (canHave(kUnit, iFrom) && isKnown(GET_PLAYER(kUnit.getOwnerINLINE()), iFrom) && !isSuperseded(kUnit, iFrom)))
		{
			return true;
		}
	}
	return aFrom.empty();
}

bool CvTactics::canChoose(const CvUnit& kUnit, int iTactic, bool bVisible)
{
	if (iTactic == NO_TACTIC)
	{
		return isActive() && kUnit.getTactic() != NO_TACTIC;
	}
	return kUnit.getTactic() != iTactic && canHave(kUnit, iTactic) && isKnown(GET_PLAYER(kUnit.getOwnerINLINE()), iTactic) && !isSuperseded(kUnit, iTactic) && !kUnit.isCargo() && kUnit.isOnMap()
		&& GET_TEAM(kUnit.getTeam()).getAtWarCount() > 0 && (bVisible ? isWithinReach(kUnit, iTactic) : getEntryPhase(kUnit, iTactic) > 0);
}

void CvTactics::choose(CvUnit& kUnit, int iTactic)
{
	if (!canChoose(kUnit, iTactic))
	{
		return;
	}

	kUnit.setTactic(iTactic, iTactic == NO_TACTIC ? 0 : getEntryPhase(kUnit, iTactic));

	// it is a way to fortify: no further order is needed
	if (iTactic != NO_TACTIC && !aTactics[iTactic].bRiding && kUnit.isHuman() && kUnit.canFortify(kUnit.plot()))
	{
		kUnit.getGroup()->setActivityType(ACTIVITY_SLEEP);
	}
}

void CvTactics::doTurn(CvUnit& kUnit)
{
	if (!isActive() || (kUnit.isHuman() && kUnit.getTactic() == NO_TACTIC) || !kUnit.isOnMap())
	{
		return;
	}

	const bool bWar = GET_TEAM(kUnit.getTeam()).getAtWarCount() > 0;
	int iTactic = kUnit.getTactic();
	int iPhase = kUnit.getTacticPhase();

	if (iTactic != NO_TACTIC && !canHave(kUnit, iTactic)) // (has another profession now)
	{
		iTactic = NO_TACTIC;
		iPhase = 0;
	}
	if (!bWar || kUnit.isCargo())
	{
		kUnit.setTactic(iTactic, 0);
		return;
	}
	if (!kUnit.isHuman() && (iPhase <= 1 || iTactic == NO_TACTIC || isSuperseded(kUnit, iTactic)))
	{
		const int iBest = AI_getBest(kUnit);
		if (iBest != iTactic)
		{
			iTactic = iBest;
			iPhase = 0;
		}
	}
	else if (!kUnit.isHuman())
	{
		const int iBest = AI_getBest(kUnit, true);
		if (iBest != iTactic && iBest != NO_TACTIC)
		{
			kUnit.setTactic(iBest, getEntryPhase(kUnit, iBest));
			return;
		}
	}
	if (iTactic == NO_TACTIC)
	{
		kUnit.setTactic(NO_TACTIC, 0);
		return;
	}

	iPhase = getTurnPhase(kUnit, iTactic, iPhase, kUnit.hasMarchedOrFought());
	if (!kUnit.hasMarchedOrFought() && kUnit.isHurt() && aTactics[iTactic].aPhases[iPhase - 1].bHeal)
	{
		kUnit.changeDamage(-kRules.iHealPercent * kUnit.maxHitPoints() / 100, NULL);
	}
	const bool bNew = iTactic != kUnit.getTactic() || iPhase != kUnit.getTacticPhase();
	kUnit.setTactic(iTactic, iPhase);
	if (bNew && aTactics[iTactic].aPhases[iPhase - 1].iWarCry > 0 && isInEffect(kUnit))
	{
		CvMorale::frighten(kUnit, aTactics[iTactic].aPhases[iPhase - 1].iWarCry);
	}
}

void CvTactics::onMoved(CvUnit& kUnit)
{
	if (!isActive() || !kUnit.isOnMap())
	{
		return;
	}

	if (kUnit.getTacticPhase() > 0 && isTactic(kUnit.getTactic()))
	{
		// (a marching square stays closed)
		const TacticInfo& kTactic = aTactics[kUnit.getTactic()];
		kUnit.setTactic(kUnit.getTactic(), std::min(kUnit.getTacticPhase(), kUnit.getTacticPhase() == PHASES ? std::max(kTactic.iMovedPhase, getMarchPhases(kUnit, kUnit.getTactic())) : getMarchPhases(kUnit, kUnit.getTactic())));
	}

	const CvPlot* pPlot = kUnit.plot();
	if (kUnit.getDomainType() != DOMAIN_LAND || kUnit.isCargo() || kUnit.getUnitInfo().isAnimal() || pPlot->isWater() || pPlot->isCity())
	{
		return;
	}

	for (DirectionTypes eDirection = FIRST_DIRECTION; eDirection < NUM_DIRECTION_TYPES; ++eDirection)
	{
		CvPlot* pAdjacent = plotDirection(pPlot->getX_INLINE(), pPlot->getY_INLINE(), eDirection);
		if (pAdjacent == NULL || pAdjacent->getNumUnits() == 0)
		{
			continue;
		}
		CLLNode<IDInfo>* pNode = pAdjacent->headUnitNode();
		while (pNode != NULL)
		{
			CvUnit* pAmbusher = ::getUnit(pNode->m_data);
			pNode = pAdjacent->nextUnitNode(pNode);
			// (one who is half dead already is left alone)
			if (pAmbusher != NULL && getTrap(*pAmbusher) > 0 && !pAmbusher->isCargo() && pAmbusher->isEnemy(kUnit.getTeam())
				&& !pAmbusher->isFighting() && kUnit.currHitPoints() * 2 > kUnit.maxHitPoints())
			{
				ambush(*pAmbusher, kUnit);
				return; // (one ambush for each who comes)
			}
		}
	}
}

// ---- in battle ----

bool CvTactics::isInEffect(const CvUnit& kUnit)
{
	return getPhaseInfo(kUnit) != NULL && (!aTactics[kUnit.getTactic()].bCover || isCover(kUnit.plot()));
}

bool CvTactics::isOutmaneuvering(const CvUnit& kUnit, const CvUnit& kEnemy)
{
	return kUnit.getTacticPhase() >= 2 && kEnemy.getTacticPhase() > 0 && isTactic(kEnemy.getTactic()) && isInEffect(kUnit) && aTactics[kUnit.getTactic()].abOutmaneuvers[kEnemy.getTactic()];
}

bool CvTactics::isOutmaneuvered(const CvUnit& kUnit, const CvUnit& kEnemy)
{
	return isOutmaneuvering(kEnemy, kUnit);
}

int CvTactics::getStrength(const CvUnit& kUnit, const CvUnit& kEnemy)
{
	return (isOutmaneuvered(kUnit, kEnemy) ? kRules.iOutmaneuveredPercent : 100) * getDrillPercent(kUnit, kUnit.getTactic()) / 100;
}

int CvTactics::getTrap(const CvUnit& kUnit)
{
	return isInEffect(kUnit) ? getPhaseInfo(kUnit)->iTrap : 0;
}

void CvTactics::ambush(CvUnit& kAmbusher, CvUnit& kTarget)
{
	const int iDamage = std::min(getReduced(getTrap(kAmbusher), getStrength(kAmbusher, kTarget)) * kTarget.maxHitPoints() / 100, kTarget.currHitPoints() - 1);
	const bool bStop = getPhaseInfo(kAmbusher)->bStop && !isOutmaneuvered(kAmbusher, kTarget);
	addExperience(kTarget, kAmbusher);
	kAmbusher.setTactic(kAmbusher.getTactic(), 1);
	if (iDamage <= 0)
	{
		return;
	}
	kTarget.changeDamage(iDamage, &kAmbusher);
	if (bStop)
	{
		kTarget.finishMoves();
	}

	const int iPercent = iDamage * 100 / kTarget.maxHitPoints();
	const CvPlot* pPlot = kTarget.plot();
	CvWString szBuffer = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_AMBUSH_OURS", kAmbusher.getNameKey(), kTarget.getNameKey(), iPercent);
	gDLL->UI().addPlayerMessage(kAmbusher.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, "AS2D_COMBAT", MESSAGE_TYPE_INFO, kAmbusher.getButton(), COLOR_GREEN, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
	szBuffer = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_AMBUSH_THEIRS", kTarget.getNameKey(), iPercent);
	if (bStop)
	{
		szBuffer += L" " + gDLL->getText("TXT_KEY_MENFOLK_TACTIC_STOPPED");
	}
	gDLL->UI().addPlayerMessage(kTarget.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, "AS2D_COMBAT", MESSAGE_TYPE_INFO, kAmbusher.getButton(), COLOR_RED, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
}

// ---- those who share a plot ----

// how much room it takes (0: no soldier)
static int getWeight(const CvUnit& kUnit)
{
	if (kUnit.getDomainType() != DOMAIN_LAND || kUnit.isCargo() || kUnit.getUnitInfo().isAnimal() || !kUnit.canFight() || kUnit.isUnarmed())
	{
		return 0;
	}
	return getBranch(kUnit) == BRANCH_SIEGE ? kRules.iCrowdArtillery : 1;
}

int CvTactics::getCrowdLimit(const CvPlayer& kPlayer)
{
	if (!isActive() || kRules.iCrowdStart <= 0)
	{
		return 0;
	}
	int iKnown = 0;
	int iAll = 0;
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		if (aTactics[iTactic].iYear > 0 && isForPlayer(kPlayer, iTactic))
		{
			++iAll;
			iKnown += isKnown(kPlayer, iTactic) ? 1 : 0;
		}
	}
	return kRules.iCrowdStart + (iAll == 0 ? 0 : ((kRules.iCrowdMost - kRules.iCrowdStart) * iKnown + iAll / 2) / iAll);
}

int CvTactics::getCrowd(const CvPlot& kPlot, TeamTypes eTeam, const CvSelectionGroup* pWithout)
{
	int iCrowd = 0;
	CLLNode<IDInfo>* pNode = kPlot.headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = kPlot.nextUnitNode(pNode);
		if (pLoopUnit != NULL && pLoopUnit->getTeam() == eTeam && (pWithout == NULL || pLoopUnit->getGroup() != pWithout))
		{
			iCrowd += getWeight(*pLoopUnit);
		}
	}
	return iCrowd;
}

int CvTactics::getCrowd(const CvSelectionGroup& kGroup)
{
	int iCrowd = 0;
	CLLNode<IDInfo>* pNode = kGroup.headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = kGroup.nextUnitNode(pNode);
		iCrowd += pLoopUnit != NULL ? getWeight(*pLoopUnit) : 0;
	}
	return iCrowd;
}

int CvTactics::getExcess(const CvPlot& kPlot, const CvPlayer& kPlayer, int iMore, const CvSelectionGroup* pWithout)
{
	if (!isActive() || kRules.iCrowdStart <= 0 || kPlot.isWater() || kPlot.isCity(true)) // (walls have room for everybody)
	{
		return 0;
	}
	const int iCrowd = iMore + getCrowd(kPlot, kPlayer.getTeam(), pWithout);
	return iCrowd <= kRules.iCrowdStart ? 0 : std::max(0, iCrowd - getCrowdLimit(kPlayer) - getRoom(kPlot, kPlayer.getTeam())); // (the limit takes longer to find out)
}

int CvTactics::getRoom(const CvPlot& kPlot, TeamTypes eTeam)
{
	int iRoom = 0;
	CLLNode<IDInfo>* pNode = kPlot.headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = kPlot.nextUnitNode(pNode);
		const PhaseInfo* pPhase = pLoopUnit != NULL && pLoopUnit->getTeam() == eTeam ? getPhaseInfo(*pLoopUnit) : NULL;
		iRoom = std::max(iRoom, pPhase != NULL ? pPhase->iRoom : 0);
	}
	return iRoom;
}

int CvTactics::getCrowdPenalty(int iExcess)
{
	return std::min(iExcess * kRules.iCrowdPenalty, kRules.iCrowdMostPenalty);
}

int CvTactics::getPairs(int iTactic, const std::vector<int>& aiOthers)
{
	int iSum = 0;
	for (uint i = 0; i < aiOthers.size(); ++i)
	{
		iSum += aTactics[iTactic].aiPairs[aiOthers[i]];
	}
	return range(iSum, -kRules.iMostPairs, kRules.iMostPairs);
}

// (each tactic once, however many units have it. bFormed: only where it is in effect)
static void collectTactics(const CvPlot& kPlot, const CvUnit& kUnit, bool bFormed, std::vector<int>& aiTactics)
{
	CLLNode<IDInfo>* pNode = kPlot.headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = kPlot.nextUnitNode(pNode);
		if (pLoopUnit != NULL && pLoopUnit != &kUnit && pLoopUnit->getTeam() == kUnit.getTeam() && !pLoopUnit->isCargo() && isTactic(pLoopUnit->getTactic())
			&& (!bFormed || pLoopUnit->getTacticPhase() > 0) && std::find(aiTactics.begin(), aiTactics.end(), pLoopUnit->getTactic()) == aiTactics.end())
		{
			aiTactics.push_back(pLoopUnit->getTactic());
		}
	}
}

int CvTactics::getPairModifier(const CvUnit& kUnit)
{
	const CvPlot* pPlot = kUnit.plot();
	if (!isActive() || pPlot == NULL || pPlot->getNumUnits() < 2 || getWeight(kUnit) == 0 || !isInEffect(kUnit))
	{
		return 0;
	}
	std::vector<int> aiOthers;
	collectTactics(*pPlot, kUnit, true, aiOthers);
	return getPairs(kUnit.getTactic(), aiOthers);
}

int CvTactics::getFormation(const CvUnit& kUnit)
{
	const CvPlot* pPlot = kUnit.plot();
	if (!isActive() || pPlot == NULL || pPlot->getNumUnits() < 2 || getWeight(kUnit) == 0)
	{
		return 0;
	}
	return getPairModifier(kUnit) - getCrowdPenalty(getExcess(*pPlot, GET_PLAYER(kUnit.getOwnerINLINE())));
}

// Our foot soldiers next to kEnemyPlot, but not on kOwnPlot. bBeside: next to that one as well
static bool hasFootBeside(TeamTypes eTeam, const CvPlot& kEnemyPlot, const CvPlot& kOwnPlot, bool bBeside)
{
	for (DirectionTypes eDirection = FIRST_DIRECTION; eDirection < NUM_DIRECTION_TYPES; ++eDirection)
	{
		const CvPlot* pLoopPlot = plotDirection(kEnemyPlot.getX_INLINE(), kEnemyPlot.getY_INLINE(), eDirection);
		if (pLoopPlot == NULL || pLoopPlot == &kOwnPlot || pLoopPlot->isWater() || pLoopPlot->getNumUnits() == 0
			|| (bBeside && ::plotDistance(pLoopPlot->getX_INLINE(), pLoopPlot->getY_INLINE(), kOwnPlot.getX_INLINE(), kOwnPlot.getY_INLINE()) > 1))
		{
			continue;
		}
		CLLNode<IDInfo>* pNode = pLoopPlot->headUnitNode();
		while (pNode != NULL)
		{
			const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pLoopPlot->nextUnitNode(pNode);
			if (pLoopUnit != NULL && pLoopUnit->getTeam() == eTeam && !pLoopUnit->isDead() && getWeight(*pLoopUnit) > 0 && (getBranch(*pLoopUnit) == BRANCH_GUN || getBranch(*pLoopUnit) == BRANCH_MELEE))
			{
				return true;
			}
		}
	}
	return false;
}

int CvTactics::getFlankModifier(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	if (!isActive() || kAttacker.isCargo() || kAttacker.plot() == NULL || kDefender.plot() == NULL || !isInEffect(kAttacker))
	{
		return 0;
	}
	const int iFlank = getPhaseInfo(kAttacker)->iFlank + (getBranch(kAttacker) == BRANCH_MOUNTED && kAttacker.getTacticPhase() >= kRules.iFlankPhase ? kRules.iFlank : 0);
	return iFlank > 0 && hasFootBeside(kAttacker.getTeam(), *kDefender.plot(), *kAttacker.plot(), false) ? iFlank : 0;
}

int CvTactics::getScreenModifier(const CvUnit& kUnit, const CvUnit& kEnemy)
{
	return isActive() && getBranch(kUnit) == BRANCH_SIEGE && kRules.iScreen != 0 && kUnit.getTacticPhase() >= kRules.iFlankPhase && !kUnit.isCargo() && kUnit.plot() != NULL && kEnemy.plot() != NULL
		&& hasFootBeside(kUnit.getTeam(), *kEnemy.plot(), *kUnit.plot(), true) ? kRules.iScreen : 0;
}

int CvTactics::AI_getPosition(const CvUnit& kUnit, const CvPlot& kPlot, const CvPlot& kTarget)
{
	if (!isActive())
	{
		return 0;
	}
	const BranchTypes eBranch = getBranch(kUnit);
	return eBranch == BRANCH_MOUNTED && hasFootBeside(kUnit.getTeam(), kTarget, kPlot, false) ? kRules.iFlank
		: eBranch == BRANCH_SIEGE && hasFootBeside(kUnit.getTeam(), kTarget, kPlot, true) ? kRules.iScreen : 0;
}

bool CvTactics::hasRoom(const CvUnit& kUnit)
{
	const CvPlot* pPlot = kUnit.plot();
	const CvPlayer& kPlayer = GET_PLAYER(kUnit.getOwnerINLINE());
	if (getExcess(*pPlot, kPlayer) == 0)
	{
		return true;
	}
	int iRoom = getCrowdLimit(kPlayer) + getRoom(*pPlot, kUnit.getTeam());
	CLLNode<IDInfo>* pNode = pPlot->headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = pPlot->nextUnitNode(pNode);
		if (pLoopUnit != NULL && pLoopUnit->getTeam() == kUnit.getTeam())
		{
			iRoom -= getWeight(*pLoopUnit);
			if (pLoopUnit == &kUnit)
			{
				return iRoom >= 0;
			}
		}
	}
	return true;
}

static int getDefenseAgainst(const PhaseInfo& kPhase, BranchTypes eAttacker)
{
	return eAttacker == BRANCH_SIEGE ? kPhase.iArtillery : eAttacker == BRANCH_MOUNTED ? kPhase.iCavalry : kPhase.iFoot;
}

int CvTactics::getDefenseModifier(const CvUnit& kDefender, const CvUnit& kAttacker)
{
	if (!isActive() || kDefender.getDomainType() != DOMAIN_LAND || kAttacker.getDomainType() != DOMAIN_LAND)
	{
		return 0;
	}

	const BranchTypes eAttacker = getBranch(kAttacker);
	const CvPlot* pPlot = kDefender.plot();
	int iModifier = 0;
	if (isInEffect(kDefender))
	{
		iModifier = getReduced(getDefenseAgainst(*getPhaseInfo(kDefender), eAttacker), getStrength(kDefender, kAttacker));
	}

	// the trenches of the others
	if (pPlot != NULL && hasRoom(kDefender))
	{
		CLLNode<IDInfo>* pNode = pPlot->headUnitNode();
		while (pNode != NULL)
		{
			const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pPlot->nextUnitNode(pNode);
			if (pLoopUnit != NULL && pLoopUnit->getTeam() == kDefender.getTeam())
			{
				const PhaseInfo* pLoopPhase = getPhaseInfo(*pLoopUnit);
				if (pLoopPhase != NULL && pLoopPhase->bShare)
				{
					iModifier = std::max(iModifier, getReduced(getDefenseAgainst(*pLoopPhase, eAttacker), getStrength(*pLoopUnit, kAttacker)));
				}
			}
		}
	}

	if (isOutmaneuvering(kDefender, kAttacker))
	{
		iModifier += kRules.iOutmaneuverBonus;
	}
	iModifier += getFormation(kDefender) + getScreenModifier(kDefender, kAttacker) + CvMorale::getStrengthModifier(kDefender);
	iModifier -= getFormation(kAttacker) + getScreenModifier(kAttacker, kDefender) + CvMorale::getStrengthModifier(kAttacker) + getFlankModifier(kAttacker, kDefender);
	return iModifier - getAttackModifier(kAttacker, kDefender);
}

int CvTactics::getAttackModifier(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	if (!isInEffect(kAttacker))
	{
		return 0;
	}
	return getReduced(getPhaseInfo(kAttacker)->iAttack, getStrength(kAttacker, kDefender)) + (isOutmaneuvering(kAttacker, kDefender) ? kRules.iOutmaneuverBonus : 0);
}

int CvTactics::getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker)
{
	const PhaseInfo* pPhase = getPhaseInfo(kDefender);
	const BranchTypes eAttacker = getBranch(kAttacker);
	// (artillery fires from farther away)
	if (!isActive() || pPhase == NULL || !isInEffect(kDefender) || pPhase->iVolley <= 0 || kAttacker.getDomainType() != DOMAIN_LAND || !kDefender.canDefend() || eAttacker == BRANCH_SIEGE
		|| (pPhase->bVolleyCavalry && eAttacker != BRANCH_MOUNTED))
	{
		return 0;
	}

	int iPercent = getReduced(pPhase->iVolley, getStrength(kDefender, kAttacker));
	if (eAttacker == BRANCH_MOUNTED && !pPhase->bVolleyCavalry) // (they are there before all have fired)
	{
		iPercent /= 2;
	}
	return std::max(0, std::min(iPercent * kAttacker.maxHitPoints() / 100, kAttacker.currHitPoints() - 1));
}

int CvTactics::getShotDamage(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	const PhaseInfo* pPhase = getPhaseInfo(kAttacker);
	if (!isActive() || pPhase == NULL || !isInEffect(kAttacker) || pPhase->iShot <= 0 || kDefender.getDomainType() != DOMAIN_LAND)
	{
		return 0;
	}
	return std::max(0, std::min(getReduced(pPhase->iShot, getStrength(kAttacker, kDefender)) * kDefender.maxHitPoints() / 100, kDefender.currHitPoints() - 1));
}

int CvTactics::getEscapeChance(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	return isActive() && isInEffect(kAttacker) ? std::min(95, getReduced(getPhaseInfo(kAttacker)->iEscape, getStrength(kAttacker, kDefender))) : 0;
}

// what afterCombat has to tell: the phases and the positions change with the battle
struct FightInfo
{
	int iShot; // health lost before the fight (percent)
	int iVolley;
	int iDefense;
	bool bFlank;
	bool abOutmaneuvered[2]; // the attacker, the defender
	bool abCrowded[2];
	bool abHelped[2];
	int aiPhases[2];
	CvMorale::StateTypes aeMorale[2];
};

static FightInfo kFight;

void CvTactics::beforeCombat(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	kFight = FightInfo();
	if (!isActive() || kAttacker.getDomainType() != DOMAIN_LAND || kDefender.getDomainType() != DOMAIN_LAND)
	{
		return;
	}
	kFight.iShot = getShotDamage(kAttacker, kDefender) * 100 / std::max(1, kDefender.maxHitPoints());
	kFight.iVolley = getVolleyDamage(kDefender, kAttacker) * 100 / std::max(1, kAttacker.maxHitPoints());
	kFight.iDefense = isInEffect(kDefender) ? getReduced(getDefenseAgainst(*getPhaseInfo(kDefender), getBranch(kAttacker)), getStrength(kDefender, kAttacker)) : 0;
	kFight.bFlank = getFlankModifier(kAttacker, kDefender) > 0;
	const CvUnit* apUnits[2] = { &kAttacker, &kDefender };
	for (int i = 0; i < 2; ++i)
	{
		const CvUnit& kUnit = *apUnits[i];
		kFight.abOutmaneuvered[i] = isOutmaneuvered(kUnit, *apUnits[1 - i]);
		kFight.abCrowded[i] = kUnit.plot() != NULL && getExcess(*kUnit.plot(), GET_PLAYER(kUnit.getOwnerINLINE())) > 0;
		kFight.abHelped[i] = getPairModifier(kUnit) > 0;
		kFight.aiPhases[i] = kUnit.getTacticPhase();
		kFight.aeMorale[i] = CvMorale::getState(kUnit);
	}
}

// One line for each battle: what decided it, and how our men have taken it. aiTactics: those which the line names (NO_TACTIC: none)
static void reportFight(const CvUnit& kAttacker, const CvUnit& kDefender, bool bAttackerFled, bool bDefenderFled, int iBroken)
{
	if (!kAttacker.isHuman() && !kDefender.isHuman())
	{
		return;
	}
	const bool bAttackerTactic = kFight.aiPhases[0] > 0 && isTactic(kAttacker.getTactic());
	const bool bDefenderTactic = kFight.aiPhases[1] > 0 && isTactic(kDefender.getTactic());
	const CvWString szAttackerTactic = bAttackerTactic ? getTacticName(kAttacker.getTactic()) : CvWString();
	const CvWString szDefenderTactic = bDefenderTactic ? getTacticName(kDefender.getTactic()) : CvWString();
	const wchar* szAttacker = kAttacker.getNameOrProfessionKey();
	const wchar* szDefender = kDefender.getNameOrProfessionKey();
	CvWString szLine;
	int iNamed = -1; // whose tactic the line gives away
	if (bDefenderFled)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_DEFENDER_FLED", szAttacker, szDefender);
	}
	else if (bAttackerFled)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_ATTACKER_FLED", szAttacker, szDefender);
	}
	else if (iBroken > 0)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_BROKEN", szAttacker, szDefender, szDefenderTactic.GetCString(), kFight.aiPhases[1], iBroken);
		iNamed = 1;
	}
	else if (kFight.bFlank)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_FLANK", szAttacker, szDefender);
	}
	else if (kFight.abOutmaneuvered[1])
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_OUTMANEUVERED", szAttacker, szAttackerTactic.GetCString(), szDefender, szDefenderTactic.GetCString());
		iNamed = 0;
	}
	else if (kFight.abOutmaneuvered[0])
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_OUTMANEUVERED", szDefender, szDefenderTactic.GetCString(), szAttacker, szAttackerTactic.GetCString());
		iNamed = 1;
	}
	else if (kFight.iVolley >= 10)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_VOLLEY", szDefender, szDefenderTactic.GetCString(), szAttacker, kFight.iVolley);
		iNamed = 1;
	}
	else if (kFight.iShot >= 10)
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_SHOT", szAttacker, szAttackerTactic.GetCString(), szDefender, kFight.iShot);
		iNamed = 0;
	}
	else if (kFight.iDefense >= 25 && !kDefender.isDead())
	{
		szLine = gDLL->getText("TXT_KEY_MENFOLK_FIGHT_HELD", szDefender, szDefenderTactic.GetCString(), szAttacker);
		iNamed = 1;
	}

	const CvUnit* apUnits[2] = { &kAttacker, &kDefender };
	const CvPlot* pPlot = kDefender.plot();
	for (int i = 0; i < 2; ++i)
	{
		const CvUnit& kUnit = *apUnits[i];
		if (!kUnit.isHuman())
		{
			continue;
		}
		const CvUnit& kEnemy = *apUnits[1 - i];
		// (an ambush is a surprise)
		const bool bSecret = CvTactics::isSecret(kEnemy) && (iNamed == 1 - i || kFight.abOutmaneuvered[0] || kFight.abOutmaneuvered[1]) && iNamed >= 0;
		CvWString szBuffer = bSecret ? CvWString() : szLine;
		const CvMorale::StateTypes eState = CvMorale::getState(kUnit);
		if (!kUnit.isDead() && CvMorale::hasMorale(kUnit) && eState != kFight.aeMorale[i])
		{
			szBuffer += (szBuffer.empty() ? L"" : L" ") + gDLL->getText(eState > kFight.aeMorale[i] ? "TXT_KEY_MENFOLK_FIGHT_MORALE_UP" : "TXT_KEY_MENFOLK_FIGHT_MORALE_DOWN",
				kUnit.getNameOrProfessionKey(), CvMorale::getStateName(eState).GetCString());
		}
		if (!szBuffer.empty())
		{
			gDLL->UI().addPlayerMessage(kUnit.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_INFO, kEnemy.getButton(), COLOR_WHITE, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
		}
	}
}

void CvTactics::afterCombat(CvUnit& kAttacker, CvUnit& kDefender)
{
	if (!isActive())
	{
		return;
	}

	const bool bLand = kAttacker.getDomainType() == DOMAIN_LAND && kDefender.getDomainType() == DOMAIN_LAND;
	const bool bSiege = getBranch(kAttacker) == BRANCH_SIEGE;
	int iBroken = 0; // the phase to which artillery has thrown it back
	if (bLand)
	{
		addExperience(kAttacker, kDefender);
		addExperience(kDefender, kAttacker);
	}
	if (kDefender.getTacticPhase() > 0)
	{
		const PhaseInfo* pPhase = getPhaseInfo(kDefender);
		int iPhase = kDefender.getTacticPhase();
		if (!bSiege && pPhase != NULL && pPhase->bReload)
		{
			iPhase = 1;
		}
		if (bSiege && isTactic(kDefender.getTactic())) // (artillery breaks up formations)
		{
			iPhase = getBrokenPhase(kDefender.getTactic(), iPhase);
			iBroken = iPhase < kDefender.getTacticPhase() && !kDefender.isDead() ? iPhase : 0;
		}
		kDefender.setTactic(kDefender.getTactic(), std::max(1, iPhase));
	}
	if (kAttacker.getTacticPhase() > 0)
	{
		kAttacker.setTactic(kAttacker.getTactic(), 1);
	}
	if (!bLand)
	{
		return;
	}

	CvUnit* apUnits[2] = { &kAttacker, &kDefender };
	for (int i = 0; i < 2; ++i)
	{
		CvUnit& kUnit = *apUnits[i];
		CvMorale::Ordeal kOrdeal;
		kOrdeal.iLoss = std::max(0, kUnit.getBattleHealth() - 100 * kUnit.currHitPoints() / std::max(1, kUnit.maxHitPoints()));
		kOrdeal.bWon = apUnits[1 - i]->isDead();
		kOrdeal.bShelled = i == 1 && bSiege;
		kOrdeal.bFlanked = i == 1 && kFight.bFlank;
		kOrdeal.bOutmaneuvered = kFight.abOutmaneuvered[i];
		kOrdeal.bCrowded = kFight.abCrowded[i];
		kOrdeal.bHelped = kFight.abHelped[i];
		kOrdeal.bSheltered = kFight.aiPhases[i] > 0 && isTactic(kUnit.getTactic()) && aTactics[kUnit.getTactic()].bFirm;
		CvMorale::afterCombat(kUnit, *apUnits[1 - i], kOrdeal);
	}
	// (only one of them runs; and nobody from a beaten enemy)
	const bool bDefenderFled = !kAttacker.isDead() && CvMorale::fallBack(kDefender, kAttacker);
	const bool bAttackerFled = !bDefenderFled && !kDefender.isDead() && CvMorale::fallBack(kAttacker, kDefender);
	if (bDefenderFled && kDefender.getTacticPhase() > 0)
	{
		kDefender.setTactic(kDefender.getTactic(), 1);
	}
	reportFight(kAttacker, kDefender, bAttackerFled, bDefenderFled, iBroken);
}

// ---- the AI ----

// What the tactic is worth to this unit, over all of its phases. By the numbers alone: it plays with new tactics as well
int CvTactics::AI_getValue(const CvUnit& kUnit, int iTactic, const int* aiEnemies, const std::vector<int>& aiEnemyTactics)
{
	const TacticInfo& kTactic = aTactics[iTactic];
	const bool bAttacker = getBranch(kUnit) == BRANCH_MOUNTED || kUnit.AI_getUnitAIType() == UNITAI_OFFENSIVE || (getBranch(kUnit) == BRANCH_SIEGE && !kUnit.plot()->isCity());
	const int iFoot = aiEnemies[BRANCH_GUN] + aiEnemies[BRANCH_MELEE];
	const int iAll = std::max(1, iFoot + aiEnemies[BRANCH_MOUNTED] + aiEnemies[BRANCH_SIEGE]);
	int iDefense = 0;
	int iAttack = 0;
	const int iPhases = kTactic.bOverview && !CvBattlefield::hasOverview(kUnit) ? CvBattlefield::getRules().iOverviewPhase : PHASES;
	for (int i = 0; i < iPhases; ++i)
	{
		const PhaseInfo& kPhase = kTactic.aPhases[i];
		const int iTimes = kTactic.iLoopPhase == PHASES && i == PHASES - 1 ? 3 : 1; // (most of the time is spent in the last phase)
		int iVolley = kPhase.iVolley * (aiEnemies[BRANCH_MOUNTED] / (kPhase.bVolleyCavalry ? 1 : 2) + (kPhase.bVolleyCavalry ? 0 : iFoot)) / iAll;
		int iHere = (kPhase.iCavalry * aiEnemies[BRANCH_MOUNTED] + kPhase.iFoot * iFoot + kPhase.iArtillery * aiEnemies[BRANCH_SIEGE]) / iAll;
		iHere += 2 * iVolley + kPhase.iTrap + (kPhase.bStop ? 10 : 0) + (kPhase.bShare ? 5 : 0) + (kPhase.bHeal ? 5 : 0);
		iDefense += iTimes * iHere;
		iHere += 3 * kPhase.iRoom;
		iAttack = std::max(iAttack, kPhase.iAttack + kPhase.iFlank / 2 + kPhase.iWarCry + 2 * kPhase.iShot + kPhase.iEscape / 3); // (it waits for the good moment)
	}
	iDefense = iDefense * (kTactic.iLoopPhase == PHASES ? 5 : 7) / (7 * PHASES);
	int iValue = bAttacker ? iDefense / 2 + iAttack : iDefense * 2 + iAttack / 3;

	for (uint i = 0; i < aiEnemyTactics.size(); ++i)
	{
		iValue += (kTactic.abOutmaneuvers[aiEnemyTactics[i]] ? 60 : aTactics[aiEnemyTactics[i]].abOutmaneuvers[iTactic] ? -60 : 0) / static_cast<int>(aiEnemyTactics.size());
	}
	iValue += kTactic.iYear > 0 ? std::max(0, kTactic.iYear - 1500) / 20 : 0; // it goes with the times
	iValue += 12 * getDrill(kUnit, iTactic); // what they have learned
	return iValue + (kUnit.getID() * 7 + iTactic * 13) % 21; // (not all of them the same)
}

int CvTactics::AI_getBest(const CvUnit& kUnit, bool bFollowUps)
{
	if (bFollowUps)
	{
		bool bAny = false;
		for (int iTactic = 0; iTactic < getNumTactics() && !bAny; ++iTactic)
		{
			bAny = !aTactics[iTactic].aFrom.empty() && canChoose(kUnit, iTactic);
		}
		if (!bAny)
		{
			return kUnit.getTactic();
		}
	}
	const CvPlot* pPlot = kUnit.plot();
	const CvPlayer& kPlayer = GET_PLAYER(kUnit.getOwnerINLINE());
	int aiEnemies[BRANCH_SIEGE + 1] = { 0, 0, 0, 0, 0 };
	std::vector<int> aiEnemyTactics;
	const int iRange = 2;
	for (int iDX = -iRange; iDX <= iRange; ++iDX)
	{
		for (int iDY = -iRange; iDY <= iRange; ++iDY)
		{
			const CvPlot* pLoopPlot = plotXY(pPlot->getX_INLINE(), pPlot->getY_INLINE(), iDX, iDY);
			if (pLoopPlot == NULL || pLoopPlot->getNumUnits() == 0 || !pLoopPlot->isVisible(kUnit.getTeam(), false))
			{
				continue;
			}
			CLLNode<IDInfo>* pNode = pLoopPlot->headUnitNode();
			while (pNode != NULL)
			{
				const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
				pNode = pLoopPlot->nextUnitNode(pNode);
				if (pLoopUnit != NULL && pLoopUnit->canAttack() && !pLoopUnit->getUnitInfo().isAnimal()
					&& pLoopUnit->getDomainType() == DOMAIN_LAND && kUnit.isEnemy(pLoopUnit->getTeam()))
				{
					aiEnemies[getBranch(*pLoopUnit)] += 3;
					if (getPhaseInfo(*pLoopUnit) != NULL && !aTactics[pLoopUnit->getTactic()].bCover) // (an ambush is a surprise)
					{
						aiEnemyTactics.push_back(pLoopUnit->getTactic());
					}
				}
			}
		}
	}
	// what may come
	aiEnemies[BRANCH_GUN] += 2;
	aiEnemies[BRANCH_MOUNTED] += 1;
	aiEnemies[BRANCH_SIEGE] += kPlayer.isNative() ? 0 : 1;

	std::vector<int> aiOurTactics; // of those beside it
	collectTactics(*pPlot, kUnit, false, aiOurTactics);

	int iBest = NO_TACTIC;
	int iBestValue = 0;
	const bool bCover = isCover(pPlot);
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		if (!canHave(kUnit, iTactic) || !isKnown(kPlayer, iTactic) || isSuperseded(kUnit, iTactic) || (aTactics[iTactic].bCover && !bCover && !kPlayer.isNative()))
		{
			continue;
		}
		const bool bPresent = kUnit.getTactic() == iTactic;
		if (!bPresent && (aTactics[iTactic].aFrom.empty() ? bFollowUps : getEntryPhase(kUnit, iTactic) == 0))
		{
			continue;
		}
		int iValue = AI_getValue(kUnit, iTactic, aiEnemies, aiEnemyTactics);
		if (!bFollowUps)
		{
			// what may grow out of it counts by half
			int iLater = 0;
			for (int iNext = 0; iNext < getNumTactics(); ++iNext)
			{
				const std::vector<FromInfo>& aFrom = aTactics[iNext].aFrom;
				for (uint i = 0; i < aFrom.size(); ++i)
				{
					if (aFrom[i].iTactic == iTactic && canHave(kUnit, iNext) && isKnown(kPlayer, iNext) && !isSuperseded(kUnit, iNext))
					{
						iLater = std::max(iLater, AI_getValue(kUnit, iNext, aiEnemies, aiEnemyTactics) - iValue);
					}
				}
			}
			iValue += iLater / 2;
		}
		iValue += 2 * getPairs(iTactic, aiOurTactics);
		iValue = std::max(1, iValue / (aTactics[iTactic].bCover && !bCover ? 2 : 1)); // (natives may come to the woods yet)
		if (iValue > iBestValue)
		{
			iBestValue = iValue;
			iBest = iTactic;
		}
	}
	return iBest;
}

static bool isHindering(const CvUnit& kUnit, const CvUnit& kOther)
{
	return isTactic(kUnit.getTactic()) && isTactic(kOther.getTactic()) && aTactics[kUnit.getTactic()].aiPairs[kOther.getTactic()] < 0;
}

bool CvTactics::AI_canJoin(const CvUnit& kUnit, const CvSelectionGroup& kGroup, bool bWholeGroup)
{
	const int iLimit = getCrowdLimit(GET_PLAYER(kUnit.getOwnerINLINE()));
	if (iLimit == 0 || kUnit.getDomainType() != DOMAIN_LAND)
	{
		return true;
	}
	const CvSelectionGroup& kOurGroup = *kUnit.getGroup();
	const int iWeight = bWholeGroup ? getCrowd(kOurGroup) : getWeight(kUnit);
	if (iWeight > 0 && iWeight + getCrowd(kGroup) > iLimit)
	{
		return false;
	}
	CLLNode<IDInfo>* pNode = kOurGroup.headUnitNode();
	while (pNode != NULL)
	{
		const CvUnit* pOurUnit = ::getUnit(pNode->m_data);
		pNode = kOurGroup.nextUnitNode(pNode);
		if (pOurUnit == NULL || (!bWholeGroup && pOurUnit != &kUnit))
		{
			continue;
		}
		CLLNode<IDInfo>* pOtherNode = kGroup.headUnitNode();
		while (pOtherNode != NULL)
		{
			const CvUnit* pOtherUnit = ::getUnit(pOtherNode->m_data);
			pOtherNode = kGroup.nextUnitNode(pOtherNode);
			if (pOtherUnit != NULL && isHindering(*pOurUnit, *pOtherUnit))
			{
				return false;
			}
		}
	}
	return true;
}

void CvTactics::AI_splitGroup(CvSelectionGroup& kGroup)
{
	const CvUnit* pHead = kGroup.getHeadUnit();
	const int iLimit = pHead == NULL ? 0 : getCrowdLimit(GET_PLAYER(pHead->getOwnerINLINE()));
	if (iLimit == 0 || kGroup.getNumUnits() < 2 || pHead->getDomainType() != DOMAIN_LAND)
	{
		return;
	}
	std::vector<CvUnit*> apStay;
	std::vector<CvUnit*> apLeave;
	int iCrowd = 0;
	CLLNode<IDInfo>* pNode = kGroup.headUnitNode();
	while (pNode != NULL)
	{
		CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
		pNode = kGroup.nextUnitNode(pNode);
		if (pLoopUnit == NULL)
		{
			continue;
		}
		const int iWeight = getWeight(*pLoopUnit);
		bool bStay = apStay.empty() || iWeight == 0 || iCrowd + iWeight <= iLimit;
		for (uint i = 0; bStay && i < apStay.size(); ++i)
		{
			bStay = !isHindering(*pLoopUnit, *apStay[i]);
		}
		if (bStay)
		{
			iCrowd += iWeight;
		}
		(bStay ? apStay : apLeave).push_back(pLoopUnit);
	}
	for (uint i = 0; i < apLeave.size(); ++i)
	{
		apLeave[i]->joinGroup(NULL);
	}
}

int CvTactics::AI_getPlotValue(const CvSelectionGroup& kGroup, const CvPlot& kPlot)
{
	const CvUnit* pHead = kGroup.getHeadUnit();
	if (pHead == NULL)
	{
		return 0;
	}
	int iValue = kPlot.defenseModifier(pHead->getTeam(), false) - getCrowdPenalty(getExcess(kPlot, GET_PLAYER(pHead->getOwnerINLINE()), getCrowd(kGroup), &kGroup));
	if (isTactic(pHead->getTactic()))
	{
		std::vector<int> aiOthers;
		collectTactics(kPlot, *pHead, false, aiOthers);
		iValue += getPairs(pHead->getTactic(), aiOthers);
	}
	return iValue;
}

// ---- texts ----

static void appendForecast(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender);

static void appendEffect(CvWString& szEffects, const char* szKey, int iValue)
{
	if (iValue != 0)
	{
		if (!szEffects.empty())
		{
			szEffects += L", ";
		}
		szEffects += gDLL->getText(szKey, iValue);
	}
}

static CvWString getEffects(int iTactic, int iPhase, int iStrength)
{
	const PhaseInfo& kPhase = aTactics[iTactic].aPhases[iPhase - 1];
	CvWString szEffects;
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ATTACK", getReduced(kPhase.iAttack, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_FLANK", kPhase.iFlank + (kPhase.iFlank > 0 && aTactics[iTactic].abBranches[BRANCH_MOUNTED] && iPhase >= kRules.iFlankPhase ? kRules.iFlank : 0));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_WAR_CRY", kPhase.iWarCry);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ROOM", kPhase.iRoom);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_SHOT", getReduced(kPhase.iShot, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ESCAPE", getReduced(kPhase.iEscape, iStrength));
	appendEffect(szEffects, kPhase.bVolleyCavalry ? "TXT_KEY_MENFOLK_TACTIC_FX_VOLLEY_CAVALRY" : "TXT_KEY_MENFOLK_TACTIC_FX_VOLLEY", getReduced(kPhase.iVolley, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_RELOAD", kPhase.bReload);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_TRAP", getReduced(kPhase.iTrap, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_STOP", kPhase.bStop);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_CAVALRY", getReduced(kPhase.iCavalry, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_FOOT", getReduced(kPhase.iFoot, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ARTILLERY", getReduced(kPhase.iArtillery, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_SHARE", kPhase.bShare);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_HEAL", kPhase.bHeal ? kRules.iHealPercent : 0);
	return szEffects.empty() ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_FX_NONE") : szEffects;
}

static void appendGrowth(CvWStringBuffer& szBuffer, int iTactic)
{
	const TacticInfo& kTactic = aTactics[iTactic];
	const int PHASES = CvTactics::PHASES;
	szBuffer.append(NEWLINE);
	if (kTactic.bRiding)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MOVING", PHASES));
	}
	else if (kTactic.iMarchPhases >= PHASES)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_EITHER"));
	}
	else if (kTactic.iMarchPhases > 1)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MARCH", PHASES, kTactic.iMarchPhases));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_STANDING", PHASES));
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(kTactic.bFirm ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_FIRM") : gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_BROKEN", BROKEN_PHASES + 0));
	if (kTactic.bOverview)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_OVERVIEW", CvBattlefield::getRules().iOverviewPhase));
	}
}

// what the next turn brings, and why
void CvTactics::appendNextTurn(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const int iTactic = kUnit.getTactic();
	const int iPhase = kUnit.getTacticPhase();
	const TacticInfo& kTactic = aTactics[iTactic];
	const bool bMarched = kUnit.hasMarchedOrFought();
	bool bHeldBack = false;
	const int iNext = getTurnPhase(kUnit, iTactic, iPhase, bMarched, &bHeldBack);
	szBuffer.append(NEWLINE);
	if (bHeldBack)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TURN_OVERVIEW", iNext));
	}
	else if (kUnit.isMadeAttack())
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TURN_FOUGHT", iNext));
	}
	else if (bMarched)
	{
		szBuffer.append(gDLL->getText(iNext == iPhase && getNextPhase(iTactic, iPhase) != iPhase ? "TXT_KEY_MENFOLK_TACTIC_TURN_MARCHED" : "TXT_KEY_MENFOLK_TACTIC_TURN", iNext));
	}
	else if (kTactic.bRiding)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TURN_RIDING", getTurnPhase(kUnit, iTactic, iPhase, true), iNext));
	}
	else if (iNext == iPhase)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TURN_FORMED", iNext));
	}
	else
	{
		szBuffer.append(gDLL->getText(kTactic.iMarchPhases == PHASES || iPhase < getMarchPhases(kUnit, iTactic) ? "TXT_KEY_MENFOLK_TACTIC_TURN" : "TXT_KEY_MENFOLK_TACTIC_TURN_STANDING", iNext));
	}
}

static CvWString getOutmaneuvered(int iTactic)
{
	CvWString szList;
	for (int i = 0; i < getNumTactics(); ++i)
	{
		if (aTactics[iTactic].abOutmaneuvers[i] && GC.getGameINLINE().getGameTurnYear() >= aTactics[i].iYear) // (nobody sees into the future)
		{
			szList += (szList.empty() ? L"" : L", ") + getTacticName(i);
		}
	}
	return szList;
}

static CvWString getOutmaneuvering(int iTactic)
{
	CvWString szList;
	for (int i = 0; i < getNumTactics(); ++i)
	{
		if (aTactics[i].abOutmaneuvers[iTactic] && GC.getGameINLINE().getGameTurnYear() >= aTactics[i].iYear)
		{
			szList += (szList.empty() ? L"" : L", ") + getTacticName(i);
		}
	}
	return szList;
}

static CvWString getPartners(int iTactic, bool bGood)
{
	CvWString szList;
	for (int i = 0; i < getNumTactics(); ++i)
	{
		const int iPair = aTactics[iTactic].aiPairs[i];
		if ((bGood ? iPair > 0 : iPair < 0) && GC.getGameINLINE().getGameTurnYear() >= aTactics[i].iYear)
		{
			szList += (szList.empty() ? L"" : L", ") + getTacticName(i) + CvWString::format(L" (%+d%%)", iPair);
		}
	}
	return szList;
}

static void appendRelations(CvWStringBuffer& szBuffer, int iTactic)
{
	const CvWString szGood = getPartners(iTactic, true);
	if (!szGood.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_GOOD_WITH", szGood.GetCString()));
	}
	const CvWString szBad = getPartners(iTactic, false);
	if (!szBad.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_BAD_WITH", szBad.GetCString()));
	}
	const CvWString szWeaker = getOutmaneuvered(iTactic);
	if (!szWeaker.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_BEATS", szWeaker.GetCString()));
	}
	const CvWString szStronger = getOutmaneuvering(iTactic);
	if (!szStronger.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_BEATEN_BY", szStronger.GetCString()));
	}
}

static void appendGrowth(CvWStringBuffer& szBuffer, int iTactic); // how it gathers strength

void CvTactics::appendPaneHelp(CvWStringBuffer& szBuffer)
{
	std::set<std::pair<int, int> > aDone;
	bool bAny = false;
	CLLNode<IDInfo>* pNode = gDLL->getInterfaceIFace()->headSelectionListNode();
	while (pNode != NULL)
	{
		const CvUnit* const pUnit = ::getUnit(pNode->m_data);
		pNode = gDLL->getInterfaceIFace()->nextSelectionListNode(pNode);
		if (pUnit == NULL || !isTactic(pUnit->getTactic()) || !aDone.insert(std::make_pair(pUnit->getTactic(), pUnit->getTacticPhase())).second)
		{
			continue;
		}
		if (bAny)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(NEWLINE);
		}
		bAny = true;
		szBuffer.append(pUnit->getName());
		appendUnitHelp(szBuffer, *pUnit);
		appendGrowth(szBuffer, pUnit->getTactic());
	}
	if (!bAny)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NONE_HELP"));
	}
}

// what the men have learned for it
void CvTactics::appendDrill(CvWStringBuffer& szBuffer, const CvUnit& kUnit, int iTactic)
{
	CvWString szNames;
	const int iDrill = getDrill(kUnit, iTactic, &szNames);
	if (iDrill > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_DRILL_NOW", szNames.GetCString(), iDrill * kRules.iDrillPercent));
	}
}

// the first promotions of each line that belongs to it
static CvWString getTraining(int iTactic)
{
	const std::vector<int>& aiPromotions = aTactics[iTactic].aiPromotions;
	CvWString szList;
	for (uint i = 0; i < aiPromotions.size(); ++i)
	{
		const CvPromotionInfo& kPromotion = GC.getPromotionInfo(static_cast<PromotionTypes>(aiPromotions[i]));
		bool bFirst = true;
		for (uint j = 0; j < aiPromotions.size(); ++j)
		{
			bFirst = bFirst && aiPromotions[j] != kPromotion.getPrereqPromotion() && aiPromotions[j] != kPromotion.getPrereqOrPromotion1();
		}
		if (bFirst)
		{
			szList += (szList.empty() ? L"" : L", ") + CvWString(kPromotion.getDescription());
		}
	}
	return szList;
}

void CvTactics::appendPromotionHelp(CvWStringBuffer& szBuffer, PromotionTypes ePromotion)
{
	if (!isActive())
	{
		return;
	}
	const PlayerTypes eActive = GC.getGameINLINE().getActivePlayer();
	CvWString szList;
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		const std::vector<int>& aiPromotions = aTactics[iTactic].aiPromotions;
		if ((eActive == NO_PLAYER || isForPlayer(GET_PLAYER(eActive), iTactic)) && GC.getGameINLINE().getGameTurnYear() >= aTactics[iTactic].iYear
			&& std::find(aiPromotions.begin(), aiPromotions.end(), static_cast<int>(ePromotion)) != aiPromotions.end())
		{
			szList += (szList.empty() ? L"" : L", ") + getTacticName(iTactic);
		}
	}
	if (!szList.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TRAINS", szList.GetCString(), kRules.iDrillPercent));
	}
	CvBattlefield::appendPromotionHelp(szBuffer, ePromotion);
	const std::vector<int>* apiLists[3] = { &kRules.aiLeaders, &kRules.aiLeadership, &kRules.aiMarch };
	const char* aszKeys[3] = { "TXT_KEY_MENFOLK_TACTIC_TRAINS_LEADER", "TXT_KEY_MENFOLK_TACTIC_TRAINS_LEADERSHIP", "TXT_KEY_MENFOLK_TACTIC_TRAINS_MARCH" };
	for (int i = 0; i < 3; ++i)
	{
		if (std::find(apiLists[i]->begin(), apiLists[i]->end(), static_cast<int>(ePromotion)) != apiLists[i]->end())
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText(aszKeys[i], kRules.iDrillPercent));
		}
	}
}

int CvTactics::AI_getPromotionValue(const CvUnit& kUnit, PromotionTypes ePromotion)
{
	if (!isActive() || !isTactic(kUnit.getTactic()) || kUnit.getTacticPhase() == 0)
	{
		return 0;
	}
	const std::vector<int>& aiPromotions = aTactics[kUnit.getTactic()].aiPromotions;
	return std::find(aiPromotions.begin(), aiPromotions.end(), static_cast<int>(ePromotion)) != aiPromotions.end() ? 12 : 0;
}

static void appendCrowd(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (kUnit.plot() == NULL || getWeight(kUnit) <= 0)
	{
		return;
	}
	const CvPlayer& kPlayer = GET_PLAYER(kUnit.getOwnerINLINE());
	const int iExcess = CvTactics::getExcess(*kUnit.plot(), kPlayer);
	if (iExcess > 0)
	{
		const int iLimit = CvTactics::getCrowdLimit(kPlayer) + CvTactics::getRoom(*kUnit.plot(), kUnit.getTeam());
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_CROWDED", iLimit + iExcess, iLimit, -CvTactics::getCrowdPenalty(iExcess)));
	}
}

void CvTactics::appendPlotHelp(CvWStringBuffer& szBuffer, const std::vector<CvUnit*>& apUnits)
{
	for (uint i = 0; isActive() && apUnits.size() > 1 && i < apUnits.size(); ++i)
	{
		if (apUnits[i]->getTeam() == GC.getGameINLINE().getActiveTeam() && getWeight(*apUnits[i]) > 0)
		{
			appendCrowd(szBuffer, *apUnits[i]);
			return;
		}
	}
}

void CvTactics::appendRowHelp(CvWStringBuffer& szBuffer, const std::vector<const CvUnit*>& apUnits)
{
	if (apUnits.empty() || !apUnits[0]->canFight())
	{
		return;
	}
	const uint MOST_NAMED = 4;
	bool bHurt = false;
	bool bSame = true; // all in the same tactic
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		bHurt = bHurt || apUnits[i]->isHurt();
		bSame = bSame && apUnits[i]->getTactic() == apUnits[0]->getTactic() && apUnits[i]->getTacticPhase() == apUnits[0]->getTacticPhase();
	}
	if (bHurt)
	{
		CvWString szHealth;
		for (uint i = 0; i < apUnits.size() && i < MOST_NAMED; ++i)
		{
			szHealth += CvWString::format(L" %d%%", apUnits[i]->currHitPoints() * 100 / std::max(1, apUnits[i]->maxHitPoints()));
		}
		if (apUnits.size() > MOST_NAMED)
		{
			szHealth += L" ...";
		}
		szBuffer.append(L",");
		szBuffer.append(szHealth);
	}
	const CvUnit& kUnit = *apUnits[0];
	if (isActive() && bSame && isTactic(kUnit.getTactic()) && kUnit.getTacticPhase() > 0 && (kUnit.getTeam() == GC.getGameINLINE().getActiveTeam() || !isSecret(kUnit)))
	{
		szBuffer.append(L", ");
		szBuffer.append(getTacticName(kUnit.getTactic()));
		szBuffer.append(CvWString::format(L" %d", kUnit.getTacticPhase()));
	}
}

// (bBrief: one of several on a plot, the list would not fit on the screen)
void CvTactics::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit, bool bBrief)
{
	if (!isActive())
	{
		return;
	}
	const bool bOurs = kUnit.getTeam() == GC.getGameINLINE().getActiveTeam();
	if (bOurs && !bBrief)
	{
		appendCrowd(szBuffer, kUnit);
	}
	CvMorale::appendUnitHelp(szBuffer, kUnit, bBrief);
	if (!bBrief)
	{
		CvBattlefield::appendUnitHelp(szBuffer, kUnit);
	}
	if (!isTactic(kUnit.getTactic()))
	{
		return;
	}
	if (!bOurs && (kUnit.getTacticPhase() == 0 || isSecret(kUnit))) // (an ambush is a surprise)
	{
		return;
	}

	const CvWString szName = getTacticName(kUnit.getTactic());
	if (bBrief)
	{
		if (kUnit.getTacticPhase() > 0)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_BRIEF", szName.GetCString(), kUnit.getTacticPhase(), getEffects(kUnit.getTactic(), kUnit.getTacticPhase(), getDrillPercent(kUnit, kUnit.getTactic())).GetCString()));
		}
		return;
	}
	szBuffer.append(NEWLINE);
	if (kUnit.getTacticPhase() > 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", szName.GetCString(), kUnit.getTacticPhase(), PHASES + 0));
		const int iPhase = kUnit.getTacticPhase();
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NOW", getPhaseName(kUnit.getTactic(), iPhase).GetCString(), getEffects(kUnit.getTactic(), iPhase, getDrillPercent(kUnit, kUnit.getTactic())).GetCString()));
		const int iNext = getNextPhase(kUnit.getTactic(), iPhase);
		if (bOurs && iNext != iPhase)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NEXT", getPhaseName(kUnit.getTactic(), iNext).GetCString(), getEffects(kUnit.getTactic(), iNext, getDrillPercent(kUnit, kUnit.getTactic())).GetCString()));
		}
		if (bOurs)
		{
			appendNextTurn(szBuffer, kUnit);
			appendDrill(szBuffer, kUnit, kUnit.getTactic());
		}
		if (aTactics[kUnit.getTactic()].bCover && !isCover(kUnit.plot()))
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_COVER"));
		}
		for (int iTactic = 0; bOurs && iTactic < getNumTactics(); ++iTactic) // what may grow out of it
		{
			const std::vector<FromInfo>& aFrom = aTactics[iTactic].aFrom;
			for (uint i = 0; i < aFrom.size(); ++i)
			{
				if (aFrom[i].iTactic == kUnit.getTactic() && canHave(kUnit, iTactic) && isKnown(GET_PLAYER(kUnit.getOwnerINLINE()), iTactic) && !isSuperseded(kUnit, iTactic))
				{
					szBuffer.append(NEWLINE);
					szBuffer.append(getEntryPhase(kUnit, iTactic) > 0 ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_GROW_NOW", getTacticName(iTactic).GetCString())
						: gDLL->getText("TXT_KEY_MENFOLK_TACTIC_GROW_LATER", getTacticName(iTactic).GetCString(), getPhases(aFrom[i]).GetCString()));
				}
			}
		}
		appendRelations(szBuffer, kUnit.getTactic());
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PEACE", szName.GetCString()));
	}
}

// Of units of one kind which share a line in the list of a plot: strength or health of the wounded, tactics and morale
void CvTactics::appendListHelp(CvWStringBuffer& szBuffer, const std::vector<const CvUnit*>& apUnits)
{
	if (apUnits.empty() || !apUnits[0]->canFight())
	{
		return;
	}
	const uint MOST_NAMED = 8;
	bool bHurt = false;
	for (uint i = 0; i < apUnits.size(); ++i)
	{
		bHurt = bHurt || apUnits[i]->isHurt();
	}
	if (apUnits.size() == 1 && !apUnits[0]->isFighting())
	{
		const CvUnit& kUnit = *apUnits[0];
		const int iMost = std::max(1, kUnit.maxHitPoints());
		szBuffer.append(bHurt ? CvWString::format(L", %.1f/%d%c", kUnit.baseCombatStr() * kUnit.currHitPoints() / static_cast<float>(iMost), kUnit.baseCombatStr(), GC.getSymbolID(STRENGTH_CHAR))
			: CvWString::format(L", %d%c", kUnit.baseCombatStr(), GC.getSymbolID(STRENGTH_CHAR)));
	}
	if (bHurt && apUnits.size() > 1) // (one alone has it in its strength)
	{
		CvWString szHealth;
		for (uint i = 0; i < apUnits.size() && i < MOST_NAMED; ++i)
		{
			szHealth += CvWString::format(i == 0 ? L"%d%%" : L", %d%%", apUnits[i]->currHitPoints() * 100 / std::max(1, apUnits[i]->maxHitPoints()));
		}
		if (apUnits.size() > MOST_NAMED)
		{
			szHealth += L", ...";
		}
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_LIST_HEALTH", szHealth.GetCString()));
	}

	std::vector<std::pair<int, int> > aShown; // tactic and phase
	for (uint i = 0; isActive() && i < apUnits.size(); ++i)
	{
		const CvUnit& kUnit = *apUnits[i];
		const std::pair<int, int> kTactic(kUnit.getTactic(), kUnit.getTacticPhase());
		if (!isTactic(kUnit.getTactic()) || kUnit.getTacticPhase() == 0 || std::find(aShown.begin(), aShown.end(), kTactic) != aShown.end()
			|| (kUnit.getTeam() != GC.getGameINLINE().getActiveTeam() && isSecret(kUnit))) // (an ambush is a surprise)
		{
			continue;
		}
		aShown.push_back(kTactic);
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", getTacticName(kUnit.getTactic()).GetCString(), kUnit.getTacticPhase(), PHASES + 0));
		if (apUnits.size() == 1)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NOW", getPhaseName(kUnit.getTactic(), kUnit.getTacticPhase()).GetCString(), getEffects(kUnit.getTactic(), kUnit.getTacticPhase(), getDrillPercent(kUnit, kUnit.getTactic())).GetCString()));
		}
	}
	if (apUnits.size() == 1)
	{
		CvMorale::appendUnitHelp(szBuffer, *apUnits[0]);
	}
}

void CvTactics::appendCombatHelp(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender)
{
	if (!isActive())
	{
		return;
	}
	if (isTactic(kDefender.getTactic()) && kDefender.getTacticPhase() > 0 && !isSecret(kDefender))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", getTacticName(kDefender.getTactic()).GetCString(), kDefender.getTacticPhase(), PHASES + 0));
	}
	CvMorale::appendUnitHelp(szBuffer, kDefender);
	const bool bAttacker = isOutmaneuvering(kAttacker, kDefender);
	if (!isSecret(kDefender) && (bAttacker || isOutmaneuvering(kDefender, kAttacker)))
	{
		const CvWString szStronger = getTacticName(bAttacker ? kAttacker.getTactic() : kDefender.getTactic());
		const CvWString szWeaker = getTacticName(bAttacker ? kDefender.getTactic() : kAttacker.getTactic());
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText(bAttacker ? "TXT_KEY_MENFOLK_TACTIC_COMBAT_BEATS" : "TXT_KEY_MENFOLK_TACTIC_COMBAT_BEATEN", szStronger.GetCString(), szWeaker.GetCString()));
	}
	appendForecast(szBuffer, kAttacker, kDefender);
	const int iModifier = getDefenseModifier(kDefender, kAttacker);
	if (iModifier != 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT", iModifier));
	}
	const int iFlank = getFlankModifier(kAttacker, kDefender);
	if (iFlank > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_FLANK", iFlank));
	}
	const int iScreen = getScreenModifier(kAttacker, kDefender);
	if (iScreen > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_SCREEN", iScreen));
	}
	const int iVolley = getVolleyDamage(kDefender, kAttacker);
	if (iVolley > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_VOLLEY", iVolley * 100 / kAttacker.maxHitPoints()));
	}
	// (an ambush is a surprise)
	if (getBranch(kAttacker) == BRANCH_SIEGE && kDefender.getTacticPhase() > 0 && isTactic(kDefender.getTactic()) && !isSecret(kDefender))
	{
		const int iPhase = kDefender.getTacticPhase();
		const int iBroken = getBrokenPhase(kDefender.getTactic(), iPhase);
		const CvWString szTactic = getTacticName(kDefender.getTactic());
		if (iBroken < iPhase)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_BROKEN", szTactic.GetCString(), iPhase, iBroken));
		}
		else if (aTactics[kDefender.getTactic()].bFirm)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_FIRM", szTactic.GetCString()));
		}
	}
	const int iShot = getShotDamage(kAttacker, kDefender);
	if (iShot > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_SHOT", iShot * 100 / kDefender.maxHitPoints()));
	}
	const int iEscape = getEscapeChance(kAttacker, kDefender);
	if (iEscape > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_FX_ESCAPE", iEscape));
	}
}

// What the fight is likely to cost: seven rounds in which both sides take their toll, as in CvUnit::resolveCombat
static void appendForecast(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender)
{
	if (!CvMorale::hasMorale(kAttacker) || !CvMorale::hasMorale(kDefender) || kDefender.plot() == NULL)
	{
		return;
	}
	int iOurHealth = kAttacker.currHitPoints() - CvTactics::getVolleyDamage(kDefender, kAttacker);
	int iTheirHealth = kDefender.currHitPoints() - CvTactics::getShotDamage(kAttacker, kDefender);
	const int iOurFirepower = std::max(1, kAttacker.currFirepower(NULL, NULL) * (kAttacker.maxHitPoints() + iOurHealth) / std::max(1, kAttacker.maxHitPoints() + kAttacker.currHitPoints()));
	int iOdds = 0;
	int iTheirStrength = 0;
	int iOurDamage = 0;
	int iTheirDamage = 0;
	kAttacker.getDefenderCombatValues(const_cast<CvUnit&>(kDefender), kDefender.plot(), std::max(1, kAttacker.currCombatStr(NULL, NULL)), iOurFirepower, iOdds, iTheirStrength, iOurDamage, iTheirDamage);
	for (int iRound = 0; iRound < 7 && iOurHealth > 0 && iTheirHealth > 0; ++iRound)
	{
		iOurHealth -= iOurDamage;
		iTheirHealth -= iOurHealth > 0 ? iTheirDamage : 0;
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FIGHT_FORECAST", 100 * std::max(0, iOurHealth) / kAttacker.maxHitPoints(), 100 * std::max(0, iTheirHealth) / kDefender.maxHitPoints()));
}

void CvTactics::appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand)
{
	const int iTactic = getCommandTactic(eCommand);
	if (iTactic == NO_TACTIC)
	{
		return;
	}
	const TacticInfo& kTactic = aTactics[iTactic];
	const CvUnit* const pSelected = gDLL->getInterfaceIFace()->getHeadSelectedUnit();
	const int iPercent = pSelected != NULL ? getDrillPercent(*pSelected, iTactic) : 100;
	if (!kTactic.aFrom.empty())
	{
		const CvUnit* const pUnit = gDLL->getInterfaceIFace()->getHeadSelectedUnit();
		if (pUnit != NULL && pUnit->getTactic() != iTactic)
		{
			const int iEntry = getEntryPhase(*pUnit, iTactic);
			szBuffer.append(NEWLINE);
			szBuffer.append(iEntry > 0 ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_READY", iEntry) : gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NOT_READY"));
		}
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_FROM", getSources(iTactic).GetCString()));
	}
	for (int iPhase = 1; iPhase <= PHASES; ++iPhase)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_LIST", iPhase, getPhaseName(iTactic, iPhase).GetCString(), getEffects(iTactic, iPhase, iPercent).GetCString()));
	}
	if (pSelected != NULL)
	{
		appendDrill(szBuffer, *pSelected, iTactic);
	}
	const CvWString szTraining = getTraining(iTactic);
	if (!szTraining.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_TRAINING", szTraining.GetCString()));
	}
	appendGrowth(szBuffer, iTactic);
	if (kTactic.iLoopPhase < PHASES)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_LOOP", PHASES + 0, kTactic.iLoopPhase));
	}
	if (kTactic.bCover)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_COVER"));
	}
	appendRelations(szBuffer, iTactic);
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText(CvString::format("TXT_KEY_MENFOLK_TACTIC_HISTORY_%s", kTactic.szName.c_str()).c_str()));
}

void CvTactics::appendFatherHelp(CvWStringBuffer& szBuffer, FatherTypes eFather)
{
	if (!isActive())
	{
		return;
	}
	CvWString szList;
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		for (uint i = 0; i < aTactics[iTactic].aFathers.size(); ++i)
		{
			if (aTactics[iTactic].aFathers[i].first == static_cast<int>(eFather))
			{
				szList += (szList.empty() ? L"" : L", ") + getTacticName(iTactic);
			}
		}
	}
	if (!szList.empty())
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_FATHER", szList.GetCString()));
	}
}

CvWString CvTactics::getPanelText(const CvUnit& kUnit)
{
	if (!isActive() || !isTactic(kUnit.getTactic()))
	{
		return CvWString();
	}
	const CvWString szButton = CvWString::format(L"<img=%S size=16></img> ", getButton(kUnit.getTactic()));
	return szButton + (kUnit.getTacticPhase() > 0 ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PANEL", getPhaseName(kUnit.getTactic(), kUnit.getTacticPhase()).GetCString(), kUnit.getTacticPhase(), PHASES + 0)
		: getTacticName(kUnit.getTactic()));
}

CvWString CvTactics::getOverview(const CvPlayer& kPlayer)
{
	CvWString szText;
	if (!isActive() || !kPlayer.isColonialNation())
	{
		return szText;
	}
	CvWString szKnown;
	CvWString szClose;
	for (int iTactic = 0; iTactic < getNumTactics(); ++iTactic)
	{
		if (!isForPlayer(kPlayer, iTactic))
		{
			continue;
		}
		if (isKnown(kPlayer, iTactic))
		{
			bool bOld = false;
			const std::vector<int>& aiNew = aTactics[iTactic].aiReplacedBy;
			for (uint i = 0; i < aiNew.size(); ++i)
			{
				bOld = bOld || (aTactics[aiNew[i]].aFrom.empty() && isKnown(kPlayer, aiNew[i]));
			}
			if (!bOld)
			{
				szKnown += (szKnown.empty() ? L"" : L", ") + getTacticName(iTactic);
			}
		}
		else if (getChance(kPlayer, iTactic) > 0)
		{
			szClose += (szClose.empty() ? L"" : L", ") + getTacticName(iTactic);
		}
	}
	szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_OVERVIEW", szKnown.GetCString());
	if (!szClose.empty())
	{
		szText += NEWLINE + gDLL->getText("TXT_KEY_MENFOLK_TACTIC_OVERVIEW_CLOSE", szClose.GetCString());
	}
	return szText;
}
