#include "CvGameCoreDLL.h"
#include "CvTactics.h"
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
	bool bFirm; // artillery does not break it up
	int iMarchPhases; // up to here it also builds up on the move
	int iMovedPhase; // where a unit in the last phase falls back to when it moves
	int iLoopPhase; // the phase after the last one (PHASES: stays there)
	int iCommand; // CommandTypes
	std::vector<int> aiReplacedBy;
	std::vector<FromInfo> aFrom; // not empty: a follow-up
	std::vector<bool> abOutmaneuvers; // of each tactic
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
		kTactic.bFirm = getInt(szTactic, "bFirm") != 0;
		kTactic.iMarchPhases = range(getInt(szTactic, "iMarchPhases", 1), 1, CvTactics::PHASES + 0);
		kTactic.iMovedPhase = range(getInt(szTactic, "iMovedPhase", kTactic.iMarchPhases), 1, CvTactics::PHASES + 0);
		kTactic.iLoopPhase = range(getInt(szTactic, "iLoopPhase", CvTactics::PHASES), 1, CvTactics::PHASES + 0);
		kTactic.iCommand = GC.getInfoTypeForString(("COMMAND_" + szType).c_str(), true);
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

static int getSpeedPercent()
{
	return std::max(1, GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent());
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
		if (!bOurs && (aTactics[pUnit->getTactic()].bCover || !pUnit->isEnemy(eTeam)))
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
	if (aFrom.empty())
	{
		return 1;
	}
	const int iPhase = kUnit.getTacticPhase();
	for (uint i = 0; i < aFrom.size(); ++i)
	{
		if (kUnit.getTactic() == aFrom[i].iTactic && iPhase >= aFrom[i].iFirst && iPhase <= aFrom[i].iLast && isInEffect(kUnit)) // (nobody grows out of an ambush in the open)
		{
			return std::max(1, iPhase - 1);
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

	if (iPhase == 0)
	{
		iPhase = 1;
	}
	else if (kUnit.hasMarchedOrFought())
	{
		if (!kUnit.isMadeAttack() && (iPhase < aTactics[iTactic].iMarchPhases || aTactics[iTactic].iMarchPhases == PHASES))
		{
			iPhase = getNextPhase(iTactic, iPhase);
		}
	}
	else if (aTactics[iTactic].bRiding)
	{
		iPhase = std::max(1, iPhase - 1);
	}
	else
	{
		iPhase = getNextPhase(iTactic, iPhase);
	}
	if (!kUnit.hasMarchedOrFought() && kUnit.isHurt() && aTactics[iTactic].aPhases[iPhase - 1].bHeal)
	{
		kUnit.changeDamage(-kRules.iHealPercent * kUnit.maxHitPoints() / 100, NULL);
	}
	kUnit.setTactic(iTactic, iPhase);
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
		kUnit.setTactic(kUnit.getTactic(), std::min(kUnit.getTacticPhase(), kUnit.getTacticPhase() == PHASES ? kTactic.iMovedPhase : kTactic.iMarchPhases));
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
	return isOutmaneuvered(kUnit, kEnemy) ? kRules.iOutmaneuveredPercent : 100;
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
	if (pPlot != NULL)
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
	return isActive() && isInEffect(kAttacker) ? getReduced(getPhaseInfo(kAttacker)->iEscape, getStrength(kAttacker, kDefender)) : 0;
}

void CvTactics::afterCombat(CvUnit& kAttacker, CvUnit& kDefender)
{
	if (!isActive())
	{
		return;
	}

	if (kAttacker.getDomainType() == DOMAIN_LAND && kDefender.getDomainType() == DOMAIN_LAND)
	{
		addExperience(kAttacker, kDefender);
		addExperience(kDefender, kAttacker);
	}
	if (kDefender.getTacticPhase() > 0)
	{
		const bool bSiege = getBranch(kAttacker) == BRANCH_SIEGE;
		const PhaseInfo* pPhase = getPhaseInfo(kDefender);
		int iPhase = kDefender.getTacticPhase();
		if (!bSiege && pPhase != NULL && pPhase->bReload)
		{
			iPhase = 1;
		}
		if (bSiege && isTactic(kDefender.getTactic()) && !aTactics[kDefender.getTactic()].bFirm) // (artillery breaks up formations)
		{
			iPhase -= 2;
		}
		kDefender.setTactic(kDefender.getTactic(), std::max(1, iPhase));
	}
	if (kAttacker.getTacticPhase() > 0)
	{
		kAttacker.setTactic(kAttacker.getTactic(), 1);
	}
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
	for (int i = 0; i < PHASES; ++i)
	{
		const PhaseInfo& kPhase = kTactic.aPhases[i];
		const int iTimes = kTactic.iLoopPhase == PHASES && i == PHASES - 1 ? 3 : 1; // (most of the time is spent in the last phase)
		int iVolley = kPhase.iVolley * (aiEnemies[BRANCH_MOUNTED] / (kPhase.bVolleyCavalry ? 1 : 2) + (kPhase.bVolleyCavalry ? 0 : iFoot)) / iAll;
		int iHere = (kPhase.iCavalry * aiEnemies[BRANCH_MOUNTED] + kPhase.iFoot * iFoot + kPhase.iArtillery * aiEnemies[BRANCH_SIEGE]) / iAll;
		iHere += 2 * iVolley + kPhase.iTrap + (kPhase.bStop ? 10 : 0) + (kPhase.bShare ? 5 : 0) + (kPhase.bHeal ? 5 : 0);
		iDefense += iTimes * iHere;
		iAttack = std::max(iAttack, kPhase.iAttack + 2 * kPhase.iShot + kPhase.iEscape / 3); // (it waits for the good moment)
	}
	iDefense = iDefense * (kTactic.iLoopPhase == PHASES ? 5 : 7) / (7 * PHASES);
	int iValue = bAttacker ? iDefense / 2 + iAttack : iDefense * 2 + iAttack / 3;

	for (uint i = 0; i < aiEnemyTactics.size(); ++i)
	{
		iValue += (kTactic.abOutmaneuvers[aiEnemyTactics[i]] ? 60 : aTactics[aiEnemyTactics[i]].abOutmaneuvers[iTactic] ? -60 : 0) / static_cast<int>(aiEnemyTactics.size());
	}
	iValue += kTactic.iYear > 0 ? std::max(0, kTactic.iYear - 1500) / 20 : 0; // it goes with the times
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
		iValue = std::max(1, iValue / (aTactics[iTactic].bCover && !bCover ? 2 : 1)); // (natives may come to the woods yet)
		if (iValue > iBestValue)
		{
			iBestValue = iValue;
			iBest = iTactic;
		}
	}
	return iBest;
}

// ---- texts ----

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

static void appendRelations(CvWStringBuffer& szBuffer, int iTactic)
{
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

void CvTactics::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (!isActive() || !isTactic(kUnit.getTactic()))
	{
		return;
	}
	const bool bOurs = kUnit.getTeam() == GC.getGameINLINE().getActiveTeam();
	if (!bOurs && (kUnit.getTacticPhase() == 0 || aTactics[kUnit.getTactic()].bCover)) // (an ambush is a surprise)
	{
		return;
	}

	const CvWString szName = getTacticName(kUnit.getTactic());
	szBuffer.append(NEWLINE);
	if (kUnit.getTacticPhase() > 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", szName.GetCString(), kUnit.getTacticPhase(), PHASES + 0));
		const int iPhase = kUnit.getTacticPhase();
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NOW", getPhaseName(kUnit.getTactic(), iPhase).GetCString(), getEffects(kUnit.getTactic(), iPhase, 100).GetCString()));
		const int iNext = getNextPhase(kUnit.getTactic(), iPhase);
		if (bOurs && iNext != iPhase)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NEXT", getPhaseName(kUnit.getTactic(), iNext).GetCString(), getEffects(kUnit.getTactic(), iNext, 100).GetCString()));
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

void CvTactics::appendCombatHelp(CvWStringBuffer& szBuffer, const CvUnit& kAttacker, const CvUnit& kDefender)
{
	if (!isActive())
	{
		return;
	}
	const bool bAttacker = isOutmaneuvering(kAttacker, kDefender);
	if (bAttacker || isOutmaneuvering(kDefender, kAttacker))
	{
		const CvWString szStronger = getTacticName(bAttacker ? kAttacker.getTactic() : kDefender.getTactic());
		const CvWString szWeaker = getTacticName(bAttacker ? kDefender.getTactic() : kAttacker.getTactic());
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText(bAttacker ? "TXT_KEY_MENFOLK_TACTIC_COMBAT_BEATS" : "TXT_KEY_MENFOLK_TACTIC_COMBAT_BEATEN", szStronger.GetCString(), szWeaker.GetCString()));
	}
	const int iModifier = getDefenseModifier(kDefender, kAttacker);
	if (iModifier != 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT", iModifier));
	}
	const int iVolley = getVolleyDamage(kDefender, kAttacker);
	if (iVolley > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_VOLLEY", iVolley * 100 / kAttacker.maxHitPoints()));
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

void CvTactics::appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand)
{
	const int iTactic = getCommandTactic(eCommand);
	if (iTactic == NO_TACTIC)
	{
		return;
	}
	const TacticInfo& kTactic = aTactics[iTactic];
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
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_LIST", iPhase, getPhaseName(iTactic, iPhase).GetCString(), getEffects(iTactic, iPhase, 100).GetCString()));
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
