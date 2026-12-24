#include "CvGameCoreDLL.h"
#include "CvTactics.h"
#include "CvUnitAI.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvDLLInterfaceIFaceBase.h"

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

enum PhaseFlags
{
	PHASE_RELOAD = 1, // after its volley the unit starts again at phase 1
	PHASE_SHARE = 2, // its defense protects everybody on the plot
	PHASE_STOP = 4, // who walks into the ambush cannot move on
	PHASE_HEAL = 8,
	PHASE_VOLLEY_CAVALRY = 16, // the volley is only for cavalry
};

struct PhaseInfo
{
	const char* szName; // TXT_KEY_MENFOLK_PHASE_...
	int iCavalry; // defense against cavalry, foot soldiers, artillery (percent)
	int iFoot;
	int iArtillery;
	int iAttack; // strength when it attacks (percent)
	int iVolley; // health an attacker loses before the fight (percent)
	int iShot; // health the enemy loses before this unit attacks (percent)
	int iEscape; // chance to get away when its attack fails (percent)
	int iTrap; // health an enemy loses who comes to a plot next to it (percent)
	int iFlags;
};

struct TacticInfo
{
	const char* szName; // TXT_KEY_MENFOLK_TACTIC_..., and the year is MENFOLK_TACTIC_YEAR_... in GlobalDefinesAlt.xml
	int iReplacedBy; // loses its strength when that one is invented
	int iMarchPhases; // up to here it also builds up on the move
	int iLoopPhase; // the phase after the last one (PHASES: stays there)
	PhaseInfo aPhases[CvTactics::PHASES];
};

static const int HEAL_PERCENT = 5;
static const int OLD_STRENGTH = 40; // percent that is left of a tactic whose time is over
static const int FADE_PER_YEAR = 3;

// Every phase does something of its own. The numbers in the texts come from here
static const TacticInfo aTactics[CvTactics::NUM_TACTICS] =
{
	{ "DIG_IN", CvTactics::NO_TACTIC, 1, 5, { //  cav  foot  art  att  vol shot  esc trap
		{ "TAKE_COVER",       0,   0,  15,   0,   0,   0,   0,   0, 0 },
		{ "RIFLE_PITS",       0,  15,  20,   0,   0,   0,   0,   0, 0 },
		{ "TRENCH",           0,  15,  40,   0,   0,   0,   0,   0, PHASE_SHARE },
		{ "STAKES",          40,  15,  40,   0,   0,   0,   0,   0, PHASE_SHARE },
		{ "REDOUBT",         40,  15,  60,   0,   0,   0,   0,   0, PHASE_SHARE | PHASE_HEAL } } },
	{ "SQUARE", CvTactics::NO_TACTIC, 1, 5, {
		{ "FORM_UP",         15,   0,   0,   0,   0,   0,   0,   0, 0 },
		{ "CLOSE_SQUARE",    70, -10, -30,   0,   0,   0,   0,   0, 0 },
		{ "FRONT_KNEELS",    70, -10, -30,   0,  20,   0,   0,   0, PHASE_VOLLEY_CAVALRY },
		{ "SKIRMISHERS_OUT", 40,  10, -10,   0,   0,   0,   0,   0, 0 },
		{ "MARCHING_SQUARE", 50,   0, -20,   0,  15,   0,   0,   0, PHASE_VOLLEY_CAVALRY } } },
	{ "VOLLEY", CvTactics::TACTIC_SOCKET_BAYONET, 2, 2, {
		{ "LOAD",             0,  -5,   0,   0,   0,   0,   0,   0, 0 },
		{ "FIRST_VOLLEY",     0,   0,   0,   0,  25,   0,   0,   0, PHASE_RELOAD },
		{ "ROLLING_FIRE",     0,   0,   0,   0,  12,   0,   0,   0, 0 },
		{ "SMOKE",           15,  25,  10,   0,   0,   0,   0,   0, 0 },
		{ "ADVANCE_FIRING",   0,   0,   0,  15,   0,  15,   0,   0, 0 } } },
	{ "AMBUSH", CvTactics::TACTIC_RANGER, 3, 5, {
		{ "HIDE",             0,  15,   0,   0,   0,   0,   0,   0, 0 },
		{ "SNIPERS",          0,  10,   0,   0,   0,   0,   0,  10, 0 },
		{ "LIE_IN_WAIT",      0,   0,   0,   0,   0,   0,   0,  25, 0 },
		{ "ENCIRCLE",         0,   0,   0,   0,   0,   0,   0,  20, PHASE_STOP },
		{ "STRIKE",           0,   0,   0,  45,   0,   0,   0,  20, 0 } } },
	{ "CARACOLE", CvTactics::TACTIC_CUIRASSIER, 5, 2, {
		{ "TROT",             0,   0,   0,   0,   0,   0,  20,   0, 0 },
		{ "FIRST_PISTOL",     0, -10,   0,   0,   0,  12,  20,   0, 0 },
		{ "WHEEL_AWAY",       0, -15,   0,   0,   0,   0,  75,   0, 0 },
		{ "SECOND_PISTOL",    0, -10,   0,   0,   0,  20,   0,   0, 0 },
		{ "SWORDS",           0, -15,   0,  25,   0,   0,   0,   0, 0 } } },
	{ "PIKE_BLOCK", CvTactics::TACTIC_PLUG_BAYONET, 1, 5, {
		{ "FORM_UP",         10,   0,   0,   0,   0,   0,   0,   0, 0 },
		{ "LOWER_PIKES",     50,   0, -10,   0,   0,   0,   0,   0, 0 },
		{ "HEDGEHOG",        80, -15, -30,   0,   0,   0,   0,   0, 0 },
		{ "SHOT_STEPS_OUT",  30,  10, -10,   0,  10,   0,   0,   0, 0 },
		{ "PUSH_OF_PIKE",    30,   0, -20,  30,   0,   0,   0,   0, 0 } } },
	{ "SHOT_VOLLEY", CvTactics::TACTIC_VOLLEY, 1, 1, {
		{ "LOAD",             0, -10,   0,   0,   0,   0,   0,   0, 0 },
		{ "LIGHT_MATCHES",    0,  -5,   0,   0,  10,   0,   0,   0, PHASE_RELOAD },
		{ "FULL_VOLLEY",      0,   0,   0,   0,  25,   0,   0,   0, PHASE_RELOAD },
		{ "SMOKE",           15,  20,  10,   0,   0,   0,   0,   0, 0 },
		{ "CLUBBED_MUSKETS",  0, -10,   0,  20,   0,   0,   0,   0, 0 } } },
	{ "PLUG_BAYONET", CvTactics::TACTIC_SOCKET_BAYONET, 2, 2, {
		{ "LOAD",             0,  -5,   0,   0,   0,   0,   0,   0, 0 },
		{ "FIRST_VOLLEY",     0,   0,   0,   0,  25,   0,   0,   0, PHASE_RELOAD },
		{ "PLUG_BAYONETS",   50,   0,   0,   0,   0,   0,   0,   0, 0 },
		{ "BAYONET_CHARGE",   0,   0,   0,  45,   0,   0,   0,   0, 0 },
		{ "PULL_BAYONETS",    0, -20,   0,   0,   0,   0,   0,   0, 0 } } },
	{ "SOCKET_BAYONET", CvTactics::NO_TACTIC, 3, 2, {
		{ "LOAD",             0,   0,   0,   0,   0,   0,   0,   0, 0 },
		{ "FIRST_VOLLEY",     0,   0,   0,   0,  25,   0,   0,   0, PHASE_RELOAD },
		{ "FIX_BAYONETS",    40,   0,   0,   0,  10,   0,   0,   0, 0 },
		{ "STEADY_LINE",     20,  30,   0,   0,   0,   0,   0,   0, 0 },
		{ "BAYONET_CHARGE",   0,   0,   0,  45,   0,  10,   0,   0, 0 } } },
	{ "RANGER", CvTactics::NO_TACTIC, 5, 5, {
		{ "SCOUT_AHEAD",      0,  20,   0,   0,   0,   0,   0,   0, 0 },
		{ "SNIPERS",          0,  10,   0,   0,   0,   0,   0,  15, 0 },
		{ "HIT_AND_FADE",     0,   0,   0,  20,   0,   0,  60,   0, 0 },
		{ "ENCIRCLE",         0,   0,   0,   0,   0,   0,   0,  25, PHASE_STOP },
		{ "STRIKE",           0,   0,   0,  45,   0,   0,  25,  20, 0 } } },
	{ "CUIRASSIER", CvTactics::TACTIC_DEEP_COLUMN, 5, 2, {
		{ "WALK",             0,  10,   0,   0,   0,   0,   0,   0, 0 },
		{ "TROT",             0,   0,   0,  10,   0,   0,   0,   0, 0 },
		{ "GALLOP",           0, -10,   0,  25,   0,   0,   0,   0, 0 },
		{ "CHARGE_HOME",      0, -20,   0,  55,   0,   0,   0,   0, 0 },
		{ "BLOWN_HORSES",     0, -20,   0, -15,   0,   0,   0,   0, 0 } } },
	{ "HUSSAR", CvTactics::NO_TACTIC, 5, 2, {
		{ "SCOUT_AHEAD",      0,   0,   0,   0,   0,   0,  35,   0, 0 },
		{ "RAID",             0,   0,   0,   0,   0,  15,  35,   0, 0 },
		{ "FEIGNED_RETREAT",  0,   0,   0,   0,  20,   0,   0,   0, 0 },
		{ "SHADOW",           0,   0,   0,   0,   0,   0,   0,  10, PHASE_STOP },
		{ "PURSUIT",          0, -10,   0,  30,   0,   0,  50,   0, 0 } } },
	{ "DEEP_COLUMN", CvTactics::NO_TACTIC, 5, 2, {
		{ "FORM_COLUMN",      0,  10,   0,   0,   0,   0,   0,   0, 0 },
		{ "ADVANCE",          0,   0, -15,  20,   0,   0,   0,   0, 0 },
		{ "BREAK_IN",         0, -10, -25,  40,   0,   0,   0,   0, 0 },
		{ "BREAKTHROUGH",     0, -25, -35,  65,   0,   0,   0,   0, 0 },
		{ "RALLY",           10,  20,   0,   0,   0,   0,   0,   0, PHASE_HEAL } } },
};

static CvWString getTacticName(int iTactic)
{
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_TACTIC_%s", aTactics[iTactic].szName).c_str());
}

static CvWString getPhaseName(int iTactic, int iPhase)
{
	return gDLL->getText(CvString::format("TXT_KEY_MENFOLK_PHASE_%s", aTactics[iTactic].aPhases[iPhase - 1].szName).c_str());
}

// (NULL: nothing is in effect)
static const PhaseInfo* getPhaseInfo(const CvUnit& kUnit)
{
	const int iTactic = kUnit.getTactic();
	const int iPhase = kUnit.getTacticPhase();
	return iTactic >= 0 && iTactic < CvTactics::NUM_TACTICS && iPhase > 0 && iPhase <= CvTactics::PHASES ? &aTactics[iTactic].aPhases[iPhase - 1] : NULL;
}

// the drawbacks of an old tactic stay
static int getAged(int iValue, int iStrength)
{
	return iValue > 0 ? iValue * iStrength / 100 : iValue;
}

static bool isCoverTactic(int iTactic)
{
	return iTactic == CvTactics::TACTIC_AMBUSH || iTactic == CvTactics::TACTIC_RANGER;
}

static bool isRiding(int iTactic) // (a unit that stands still loses a phase)
{
	return iTactic == CvTactics::TACTIC_CARACOLE || iTactic == CvTactics::TACTIC_CUIRASSIER || iTactic == CvTactics::TACTIC_HUSSAR || iTactic == CvTactics::TACTIC_DEEP_COLUMN;
}

static int getNextPhase(int iTactic, int iPhase)
{
	return iPhase >= CvTactics::PHASES ? aTactics[iTactic].iLoopPhase : iPhase + 1;
}

int CvTactics::getYear(int iTactic)
{
	static int aiYears[NUM_TACTICS];
	static bool bRead = false;
	if (!bRead)
	{
		for (int i = 0; i < NUM_TACTICS; ++i)
		{
			aiYears[i] = GC.getDefineINT(CvString::format("MENFOLK_TACTIC_YEAR_%s", aTactics[i].szName).c_str());
		}
		bRead = true;
	}
	return aiYears[iTactic];
}

// 0: never
int CvTactics::getFadeYear(int iTactic)
{
	if (iTactic == TACTIC_SQUARE)
	{
		static const int iYear = GC.getDefineINT("MENFOLK_TACTIC_SQUARE_FADES");
		return iYear;
	}
	return aTactics[iTactic].iReplacedBy == NO_TACTIC ? 0 : getYear(aTactics[iTactic].iReplacedBy);
}

int CvTactics::getStrength(int iTactic, bool bNative)
{
	const int iFadeYear = getFadeYear(iTactic);
	if (iFadeYear <= 0 || bNative) // (nobody teaches the natives anything about the forest)
	{
		return 100;
	}
	const int iYears = GC.getGameINLINE().getGameTurnYear() - iFadeYear;
	return iYears <= 0 ? 100 : std::max(OLD_STRENGTH + 0, 100 - iYears * FADE_PER_YEAR);
}

bool CvTactics::isKnown(int iTactic, bool bNative)
{
	return GC.getGameINLINE().getGameTurnYear() >= getYear(iTactic) && getStrength(iTactic, bNative) > OLD_STRENGTH;
}

// The player is told when a tactic is invented
void CvTactics::announce(PlayerTypes ePlayer)
{
	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	if (!isActive() || !kPlayer.isHuman() || GC.getGameINLINE().getGameTurn() <= 0)
	{
		return;
	}
	const int iYear = GC.getGameINLINE().getGameTurnYear();
	const int iYearBefore = GC.getGameINLINE().getTurnYear(GC.getGameINLINE().getGameTurn() - 1);
	for (int iTactic = 0; iTactic < NUM_TACTICS; ++iTactic)
	{
		if (iYearBefore >= getYear(iTactic) || iYear < getYear(iTactic))
		{
			continue;
		}
		CvWString szOld;
		for (int iOld = 0; iOld < NUM_TACTICS; ++iOld)
		{
			if (aTactics[iOld].iReplacedBy == iTactic)
			{
				szOld += (szOld.empty() ? L"" : L", ") + getTacticName(iOld);
			}
		}
		const CvWString szName = getTacticName(iTactic);
		const CvWString szBuffer = szOld.empty() ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_INVENTED", szName.GetCString())
			: gDLL->getText("TXT_KEY_MENFOLK_TACTIC_INVENTED_OLD", szName.GetCString(), szOld.GetCString());
		gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(), szBuffer, NULL, MESSAGE_TYPE_MAJOR_EVENT);
	}
}

bool CvTactics::isActive()
{
	static const bool bActive = GC.getDefineINT("MENFOLK_TACTICS") != 0;
	return bActive;
}

bool CvTactics::isTacticCommand(CommandTypes eCommand)
{
	return eCommand == COMMAND_TACTIC_END || getCommandTactic(eCommand) != NO_TACTIC;
}

int CvTactics::getCommandTactic(CommandTypes eCommand)
{
	// (the first five stand before the command that ends a tactic)
	if (eCommand >= COMMAND_TACTIC_PIKE_BLOCK && eCommand <= COMMAND_TACTIC_DEEP_COLUMN)
	{
		return TACTIC_PIKE_BLOCK + static_cast<int>(eCommand) - static_cast<int>(COMMAND_TACTIC_PIKE_BLOCK);
	}
	const int iTactic = static_cast<int>(eCommand) - static_cast<int>(COMMAND_TACTIC_DIG_IN);
	return iTactic >= 0 && iTactic <= TACTIC_CARACOLE ? iTactic : NO_TACTIC;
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
	if (!isActive() || kUnit.getDomainType() != DOMAIN_LAND || kUnit.getUnitInfo().isAnimal() || !kUnit.canFight() || kUnit.isUnarmed()) // (no ambush by pioneers)
	{
		return false;
	}

	const BranchTypes eCombat = getBranch(kUnit);
	const bool bInfantry = eCombat == BRANCH_GUN || eCombat == BRANCH_MELEE;
	if (GET_PLAYER(kUnit.getOwnerINLINE()).isNative())
	{
		return iTactic == TACTIC_AMBUSH && (bInfantry || eCombat == BRANCH_MOUNTED);
	}
	switch (iTactic)
	{
	case TACTIC_DIG_IN:
		return bInfantry || eCombat == BRANCH_SIEGE;
	case TACTIC_SQUARE:
	case TACTIC_PIKE_BLOCK:
	case TACTIC_RANGER:
		return bInfantry;
	case TACTIC_VOLLEY:
	case TACTIC_SHOT_VOLLEY:
	case TACTIC_PLUG_BAYONET:
	case TACTIC_SOCKET_BAYONET:
		return eCombat == BRANCH_GUN;
	case TACTIC_AMBUSH:
		return bInfantry || eCombat == BRANCH_MOUNTED;
	default:
		return isRiding(iTactic) && eCombat == BRANCH_MOUNTED;
	}
}

bool CvTactics::canChoose(const CvUnit& kUnit, int iTactic)
{
	if (iTactic == NO_TACTIC)
	{
		return isActive() && kUnit.getTactic() != NO_TACTIC;
	}
	return kUnit.getTactic() != iTactic && canHave(kUnit, iTactic) && isKnown(iTactic, GET_PLAYER(kUnit.getOwnerINLINE()).isNative()) && !kUnit.isCargo() && kUnit.isOnMap()
		&& GET_TEAM(kUnit.getTeam()).getAtWarCount() > 0;
}

void CvTactics::choose(CvUnit& kUnit, int iTactic)
{
	if (!canChoose(kUnit, iTactic))
	{
		return;
	}

	kUnit.setTactic(iTactic, iTactic == NO_TACTIC ? 0 : 1);

	// it is a way to fortify: no further order is needed
	if (iTactic != NO_TACTIC && !isRiding(iTactic) && kUnit.isHuman() && kUnit.canFortify(kUnit.plot()))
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
	if (!kUnit.isHuman() && (iPhase <= 1 || iTactic == NO_TACTIC || !isKnown(iTactic, GET_PLAYER(kUnit.getOwnerINLINE()).isNative())))
	{
		const int iBest = AI_getBest(kUnit);
		if (iBest != iTactic)
		{
			iTactic = iBest;
			iPhase = 0;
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
	else if (kUnit.hasMoved())
	{
		if (!kUnit.isMadeAttack() && (iPhase < aTactics[iTactic].iMarchPhases || aTactics[iTactic].iMarchPhases == PHASES))
		{
			iPhase = getNextPhase(iTactic, iPhase);
		}
	}
	else if (isRiding(iTactic))
	{
		iPhase = std::max(1, iPhase - 1);
	}
	else
	{
		iPhase = getNextPhase(iTactic, iPhase);
	}
	if (!kUnit.hasMoved() && kUnit.isHurt() && (aTactics[iTactic].aPhases[iPhase - 1].iFlags & PHASE_HEAL) != 0)
	{
		kUnit.changeDamage(-HEAL_PERCENT * kUnit.maxHitPoints() / 100, NULL);
	}
	kUnit.setTactic(iTactic, iPhase);
}

// The unit has just come to its plot
void CvTactics::onMoved(CvUnit& kUnit)
{
	if (!isActive() || !kUnit.isOnMap())
	{
		return;
	}

	if (kUnit.getTacticPhase() > 0)
	{
		// (a marching square stays closed)
		const int iMarchPhases = kUnit.getTactic() == TACTIC_SQUARE && kUnit.getTacticPhase() == PHASES ? 3 : aTactics[kUnit.getTactic()].iMarchPhases;
		kUnit.setTactic(kUnit.getTactic(), std::min(kUnit.getTacticPhase(), iMarchPhases));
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

int CvTactics::getAge(const CvUnit& kUnit)
{
	return getStrength(kUnit.getTactic(), GET_PLAYER(kUnit.getOwnerINLINE()).isNative());
}

int CvTactics::getTrap(const CvUnit& kUnit)
{
	const PhaseInfo* pPhase = getPhaseInfo(kUnit);
	return pPhase == NULL || (isCoverTactic(kUnit.getTactic()) && !isCover(kUnit.plot())) ? 0 : getAged(pPhase->iTrap, getAge(kUnit));
}

void CvTactics::ambush(CvUnit& kAmbusher, CvUnit& kTarget)
{
	const int iDamage = std::min(getTrap(kAmbusher) * kTarget.maxHitPoints() / 100, kTarget.currHitPoints() - 1);
	const bool bStop = (getPhaseInfo(kAmbusher)->iFlags & PHASE_STOP) != 0;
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
	const PhaseInfo* pPhase = getPhaseInfo(kDefender);
	if (pPhase != NULL && (!isCoverTactic(kDefender.getTactic()) || isCover(pPlot)))
	{
		iModifier = getAged(getDefenseAgainst(*pPhase, eAttacker), getAge(kDefender));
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
				if (pLoopPhase != NULL && (pLoopPhase->iFlags & PHASE_SHARE) != 0)
				{
					iModifier = std::max(iModifier, getDefenseAgainst(*pLoopPhase, eAttacker));
				}
			}
		}
	}

	return iModifier - getAttackModifier(kAttacker);
}

int CvTactics::getAttackModifier(const CvUnit& kAttacker)
{
	const PhaseInfo* pPhase = getPhaseInfo(kAttacker);
	return pPhase == NULL || (isCoverTactic(kAttacker.getTactic()) && !isCover(kAttacker.plot())) ? 0 : getAged(pPhase->iAttack, getAge(kAttacker));
}

int CvTactics::getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker)
{
	const PhaseInfo* pPhase = getPhaseInfo(kDefender);
	const BranchTypes eAttacker = getBranch(kAttacker);
	// (artillery fires from farther away)
	if (!isActive() || pPhase == NULL || pPhase->iVolley <= 0 || kAttacker.getDomainType() != DOMAIN_LAND || !kDefender.canDefend() || eAttacker == BRANCH_SIEGE
		|| ((pPhase->iFlags & PHASE_VOLLEY_CAVALRY) != 0 && eAttacker != BRANCH_MOUNTED))
	{
		return 0;
	}

	int iPercent = getAged(pPhase->iVolley, getAge(kDefender));
	if (eAttacker == BRANCH_MOUNTED && (pPhase->iFlags & PHASE_VOLLEY_CAVALRY) == 0) // (they are there before all have fired)
	{
		iPercent /= 2;
	}
	return std::max(0, std::min(iPercent * kAttacker.maxHitPoints() / 100, kAttacker.currHitPoints() - 1));
}

int CvTactics::getShotDamage(const CvUnit& kAttacker, const CvUnit& kDefender)
{
	const PhaseInfo* pPhase = getPhaseInfo(kAttacker);
	if (!isActive() || pPhase == NULL || pPhase->iShot <= 0 || kDefender.getDomainType() != DOMAIN_LAND)
	{
		return 0;
	}
	return std::max(0, std::min(getAged(pPhase->iShot, getAge(kAttacker)) * kDefender.maxHitPoints() / 100, kDefender.currHitPoints() - 1));
}

int CvTactics::getEscapeChance(const CvUnit& kAttacker)
{
	const PhaseInfo* pPhase = getPhaseInfo(kAttacker);
	return isActive() && pPhase != NULL ? getAged(pPhase->iEscape, getAge(kAttacker)) : 0;
}

void CvTactics::afterCombat(CvUnit& kAttacker, CvUnit& kDefender)
{
	if (!isActive())
	{
		return;
	}

	if (kDefender.getTacticPhase() > 0)
	{
		const bool bSiege = getBranch(kAttacker) == BRANCH_SIEGE;
		int iPhase = kDefender.getTacticPhase();
		if (!bSiege && (getPhaseInfo(kDefender)->iFlags & PHASE_RELOAD) != 0)
		{
			iPhase = 1;
		}
		if (bSiege && kDefender.getTactic() != TACTIC_DIG_IN) // (artillery breaks up formations)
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

int CvTactics::AI_getNewest(const CvUnit& kUnit, const int* aiTactics, int iCount)
{
	for (int i = 0; i < iCount; ++i)
	{
		if (canHave(kUnit, aiTactics[i]) && isKnown(aiTactics[i], false))
		{
			return aiTactics[i];
		}
	}
	return NO_TACTIC;
}

int CvTactics::AI_getBest(const CvUnit& kUnit)
{
	if (GET_PLAYER(kUnit.getOwnerINLINE()).isNative())
	{
		return canHave(kUnit, TACTIC_AMBUSH) ? TACTIC_AMBUSH : NO_TACTIC;
	}
	if (getBranch(kUnit) == BRANCH_MOUNTED)
	{
		// (some of each when there is a choice)
		static const int aiHeavy[] = { TACTIC_DEEP_COLUMN, TACTIC_CUIRASSIER, TACTIC_CARACOLE };
		static const int aiLight[] = { TACTIC_HUSSAR, TACTIC_CUIRASSIER, TACTIC_CARACOLE };
		return AI_getNewest(kUnit, kUnit.getID() % 2 == 0 ? aiHeavy : aiLight, 3);
	}
	if (!canHave(kUnit, TACTIC_DIG_IN))
	{
		return NO_TACTIC;
	}
	if (getBranch(kUnit) == BRANCH_SIEGE)
	{
		return TACTIC_DIG_IN;
	}

	const CvPlot* pPlot = kUnit.plot();
	if (isCover(pPlot))
	{
		static const int aiForest[] = { TACTIC_RANGER, TACTIC_AMBUSH };
		const int iForest = AI_getNewest(kUnit, aiForest, 2);
		if (iForest != NO_TACTIC)
		{
			return iForest;
		}
	}

	int iCavalry = 0;
	int iArtillery = 0;
	int iOthers = 0;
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
					const BranchTypes eEnemy = getBranch(*pLoopUnit);
					if (eEnemy == BRANCH_MOUNTED)
					{
						++iCavalry;
					}
					else if (eEnemy == BRANCH_SIEGE)
					{
						++iArtillery;
					}
					else
					{
						++iOthers;
					}
				}
			}
		}
	}

	static const int aiPikes[] = { TACTIC_SQUARE, TACTIC_PIKE_BLOCK };
	static const int aiFire[] = { TACTIC_SOCKET_BAYONET, TACTIC_PLUG_BAYONET, TACTIC_VOLLEY, TACTIC_SHOT_VOLLEY };
	const int iPikes = AI_getNewest(kUnit, aiPikes, 2);
	const int iFire = AI_getNewest(kUnit, aiFire, 4);
	if (iPikes != NO_TACTIC && iCavalry > iArtillery * 2 + iOthers)
	{
		return iPikes;
	}
	if (iArtillery * 2 > iOthers || iFire == NO_TACTIC)
	{
		return TACTIC_DIG_IN;
	}
	return iFire;
}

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
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ATTACK", getAged(kPhase.iAttack, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_SHOT", getAged(kPhase.iShot, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ESCAPE", getAged(kPhase.iEscape, iStrength));
	appendEffect(szEffects, (kPhase.iFlags & PHASE_VOLLEY_CAVALRY) != 0 ? "TXT_KEY_MENFOLK_TACTIC_FX_VOLLEY_CAVALRY" : "TXT_KEY_MENFOLK_TACTIC_FX_VOLLEY", getAged(kPhase.iVolley, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_RELOAD", kPhase.iFlags & PHASE_RELOAD);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_TRAP", getAged(kPhase.iTrap, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_STOP", kPhase.iFlags & PHASE_STOP);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_CAVALRY", getAged(kPhase.iCavalry, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_FOOT", getAged(kPhase.iFoot, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_ARTILLERY", getAged(kPhase.iArtillery, iStrength));
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_SHARE", kPhase.iFlags & PHASE_SHARE);
	appendEffect(szEffects, "TXT_KEY_MENFOLK_TACTIC_FX_HEAL", (kPhase.iFlags & PHASE_HEAL) != 0 ? HEAL_PERCENT : 0);
	return szEffects.empty() ? gDLL->getText("TXT_KEY_MENFOLK_TACTIC_FX_NONE") : szEffects;
}

void CvTactics::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (!isActive() || kUnit.getTactic() == NO_TACTIC)
	{
		return;
	}
	const bool bOurs = kUnit.getTeam() == GC.getGameINLINE().getActiveTeam();
	if (!bOurs && (kUnit.getTacticPhase() == 0 || isCoverTactic(kUnit.getTactic()))) // (an ambush is a surprise)
	{
		return;
	}

	const CvWString szName = getTacticName(kUnit.getTactic());
	szBuffer.append(NEWLINE);
	if (kUnit.getTacticPhase() > 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", szName.GetCString(), kUnit.getTacticPhase(), PHASES + 0));
		const int iPhase = kUnit.getTacticPhase();
		const int iStrength = getAge(kUnit);
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NOW", getPhaseName(kUnit.getTactic(), iPhase).GetCString(), getEffects(kUnit.getTactic(), iPhase, iStrength).GetCString()));
		const int iNext = getNextPhase(kUnit.getTactic(), iPhase);
		if (bOurs && iNext != iPhase)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_NEXT", getPhaseName(kUnit.getTactic(), iNext).GetCString(), getEffects(kUnit.getTactic(), iNext, iStrength).GetCString()));
		}
		if (isCoverTactic(kUnit.getTactic()) && !isCover(kUnit.plot()))
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_COVER"));
		}
		if (iStrength < 100)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_OUTDATED", iStrength));
		}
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
	const int iEscape = getEscapeChance(kAttacker);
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
	const int iStrength = getStrength(iTactic, false);
	for (int iPhase = 1; iPhase <= PHASES; ++iPhase)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_LIST", iPhase, getPhaseName(iTactic, iPhase).GetCString(), getEffects(iTactic, iPhase, iStrength).GetCString()));
	}
	szBuffer.append(NEWLINE);
	if (isRiding(iTactic))
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MOVING", PHASES + 0));
	}
	else if (kTactic.iMarchPhases > 1)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MARCH", PHASES + 0, kTactic.iMarchPhases));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_STANDING", PHASES + 0));
	}
	if (kTactic.iLoopPhase < PHASES)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_LOOP", PHASES + 0, kTactic.iLoopPhase));
	}
	if (isCoverTactic(iTactic))
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_COVER"));
	}
	if (iStrength < 100)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_OUTDATED", iStrength));
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText(CvString::format("TXT_KEY_MENFOLK_TACTIC_HISTORY_%s", kTactic.szName).c_str()));
}
