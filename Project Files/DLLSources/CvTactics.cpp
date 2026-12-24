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

// percent per phase
static const int DIG_IN_ARTILLERY = 12;
static const int SQUARE_CAVALRY = 15;
static const int SQUARE_GUN = -4;
static const int SQUARE_ARTILLERY = -8;
static const int VOLLEY_DAMAGE = 5;
static const int AMBUSH_DAMAGE = 7;
static const int AMBUSH_ATTACK = 8;
static const int CARACOLE_ESCAPE = 15;
static const int CARACOLE_DEFENSE = -4;

static const char* aszTacticKeys[CvTactics::NUM_TACTICS] =
{
	"TXT_KEY_MENFOLK_TACTIC_DIG_IN",
	"TXT_KEY_MENFOLK_TACTIC_SQUARE",
	"TXT_KEY_MENFOLK_TACTIC_VOLLEY",
	"TXT_KEY_MENFOLK_TACTIC_AMBUSH",
	"TXT_KEY_MENFOLK_TACTIC_CARACOLE",
};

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
	const int iTactic = static_cast<int>(eCommand) - static_cast<int>(COMMAND_TACTIC_DIG_IN);
	return iTactic >= 0 && iTactic < NUM_TACTICS ? iTactic : NO_TACTIC;
}

int CvTactics::getMarchPhases(int iTactic)
{
	switch (iTactic)
	{
	case TACTIC_DIG_IN: return 1;
	case TACTIC_SQUARE: return 1;
	case TACTIC_VOLLEY: return 2;
	case TACTIC_AMBUSH: return 3;
	case TACTIC_CARACOLE: return PHASES;
	default: return 0;
	}
}

int CvTactics::getPhase(const CvUnit& kUnit, int iTactic)
{
	return kUnit.getTactic() == iTactic ? kUnit.getTacticPhase() : 0;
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
	switch (iTactic)
	{
	case TACTIC_DIG_IN: return bInfantry || eCombat == BRANCH_SIEGE;
	case TACTIC_SQUARE: return bInfantry;
	case TACTIC_VOLLEY: return eCombat == BRANCH_GUN;
	case TACTIC_AMBUSH: return bInfantry || eCombat == BRANCH_MOUNTED;
	case TACTIC_CARACOLE: return eCombat == BRANCH_MOUNTED;
	default: return false;
	}
}

bool CvTactics::canChoose(const CvUnit& kUnit, int iTactic)
{
	if (iTactic == NO_TACTIC)
	{
		return isActive() && kUnit.getTactic() != NO_TACTIC;
	}
	return kUnit.getTactic() != iTactic && canHave(kUnit, iTactic) && !kUnit.isCargo() && kUnit.isOnMap()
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
	if (iTactic != NO_TACTIC && iTactic != TACTIC_CARACOLE && kUnit.isHuman() && kUnit.canFortify(kUnit.plot()))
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
	if (!kUnit.isHuman() && iPhase <= 1)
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
		if (iPhase < getMarchPhases(iTactic) && !kUnit.isMadeAttack())
		{
			++iPhase;
		}
	}
	else if (iTactic == TACTIC_CARACOLE)
	{
		iPhase = std::max(1, iPhase - 1);
	}
	else
	{
		iPhase = std::min(PHASES + 0, iPhase + 1);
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
		kUnit.setTactic(kUnit.getTactic(), std::min(kUnit.getTacticPhase(), getMarchPhases(kUnit.getTactic())));
	}

	const CvPlot* pPlot = kUnit.plot();
	if (kUnit.getDomainType() != DOMAIN_LAND || kUnit.isCargo() || kUnit.getUnitInfo().isAnimal() || pPlot->isWater() || pPlot->isCity())
	{
		return;
	}

	for (DirectionTypes eDirection = FIRST_DIRECTION; eDirection < NUM_DIRECTION_TYPES; ++eDirection)
	{
		CvPlot* pAdjacent = plotDirection(pPlot->getX_INLINE(), pPlot->getY_INLINE(), eDirection);
		if (pAdjacent == NULL || pAdjacent->getNumUnits() == 0 || !isCover(pAdjacent))
		{
			continue;
		}
		CLLNode<IDInfo>* pNode = pAdjacent->headUnitNode();
		while (pNode != NULL)
		{
			CvUnit* pAmbusher = ::getUnit(pNode->m_data);
			pNode = pAdjacent->nextUnitNode(pNode);
			// (one who is half dead already is left alone)
			if (pAmbusher != NULL && getPhase(*pAmbusher, TACTIC_AMBUSH) > 1 && !pAmbusher->isCargo() && pAmbusher->isEnemy(kUnit.getTeam())
				&& !pAmbusher->isFighting() && kUnit.currHitPoints() * 2 > kUnit.maxHitPoints())
			{
				ambush(*pAmbusher, kUnit);
				return; // (one ambush for each who comes)
			}
		}
	}
}

void CvTactics::ambush(CvUnit& kAmbusher, CvUnit& kTarget)
{
	const int iDamage = std::min(kAmbusher.getTacticPhase() * AMBUSH_DAMAGE * kTarget.maxHitPoints() / 100, kTarget.currHitPoints() - 1);
	kAmbusher.setTactic(TACTIC_AMBUSH, 1);
	if (iDamage <= 0)
	{
		return;
	}
	kTarget.changeDamage(iDamage, &kAmbusher);

	const int iPercent = iDamage * 100 / kTarget.maxHitPoints();
	const CvPlot* pPlot = kTarget.plot();
	CvWString szBuffer = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_AMBUSH_OURS", kAmbusher.getNameKey(), kTarget.getNameKey(), iPercent);
	gDLL->UI().addPlayerMessage(kAmbusher.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, "AS2D_COMBAT", MESSAGE_TYPE_INFO, kAmbusher.getButton(), COLOR_GREEN, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
	szBuffer = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_AMBUSH_THEIRS", kTarget.getNameKey(), iPercent);
	gDLL->UI().addPlayerMessage(kTarget.getOwnerINLINE(), false, GC.getEVENT_MESSAGE_TIME(), szBuffer, "AS2D_COMBAT", MESSAGE_TYPE_INFO, kAmbusher.getButton(), COLOR_RED, pPlot->getX_INLINE(), pPlot->getY_INLINE(), true, true);
}

int CvTactics::getDugIn(const CvUnit& kDefender)
{
	int iPhase = 0;
	const CvPlot* pPlot = kDefender.plot();
	if (pPlot != NULL)
	{
		CLLNode<IDInfo>* pNode = pPlot->headUnitNode();
		while (pNode != NULL)
		{
			const CvUnit* pLoopUnit = ::getUnit(pNode->m_data);
			pNode = pPlot->nextUnitNode(pNode);
			if (pLoopUnit != NULL && pLoopUnit->getTeam() == kDefender.getTeam())
			{
				iPhase = std::max(iPhase, getPhase(*pLoopUnit, TACTIC_DIG_IN));
			}
		}
	}
	return iPhase;
}

int CvTactics::getDefenseModifier(const CvUnit& kDefender, const CvUnit& kAttacker)
{
	if (!isActive() || kDefender.getDomainType() != DOMAIN_LAND)
	{
		return 0;
	}

	int iModifier = 0;
	const BranchTypes eAttacker = getBranch(kAttacker);
	const int iSquare = getPhase(kDefender, TACTIC_SQUARE);
	if (eAttacker == BRANCH_SIEGE)
	{
		iModifier += getDugIn(kDefender) * DIG_IN_ARTILLERY + iSquare * SQUARE_ARTILLERY;
	}
	else if (eAttacker == BRANCH_MOUNTED)
	{
		iModifier += iSquare * SQUARE_CAVALRY;
	}
	else if (eAttacker == BRANCH_GUN)
	{
		iModifier += iSquare * SQUARE_GUN;
	}
	iModifier += getPhase(kDefender, TACTIC_CARACOLE) * CARACOLE_DEFENSE;

	const int iAmbush = getPhase(kAttacker, TACTIC_AMBUSH);
	if (iAmbush > 0 && isCover(kAttacker.plot()))
	{
		iModifier -= iAmbush * AMBUSH_ATTACK;
	}
	return iModifier;
}

int CvTactics::getVolleyDamage(const CvUnit& kDefender, const CvUnit& kAttacker)
{
	const int iPhase = getPhase(kDefender, TACTIC_VOLLEY);
	// (artillery fires from farther away)
	if (iPhase <= 0 || !isActive() || kAttacker.getDomainType() != DOMAIN_LAND || !kDefender.canDefend() || getBranch(kAttacker) == BRANCH_SIEGE)
	{
		return 0;
	}

	int iPercent = iPhase * VOLLEY_DAMAGE;
	if (getBranch(kAttacker) == BRANCH_MOUNTED) // (they are there before all have fired)
	{
		iPercent /= 2;
	}
	return std::max(0, std::min(iPercent * kAttacker.maxHitPoints() / 100, kAttacker.currHitPoints() - 1));
}

int CvTactics::getEscapeChance(const CvUnit& kAttacker)
{
	return isActive() ? getPhase(kAttacker, TACTIC_CARACOLE) * CARACOLE_ESCAPE : 0;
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
		if (kDefender.getTactic() == TACTIC_VOLLEY && !bSiege) // (has to reload)
		{
			--iPhase;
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

int CvTactics::AI_getBest(const CvUnit& kUnit)
{
	const BranchTypes eCombat = getBranch(kUnit);
	if (canHave(kUnit, TACTIC_CARACOLE))
	{
		return TACTIC_CARACOLE;
	}
	if (!canHave(kUnit, TACTIC_DIG_IN))
	{
		return NO_TACTIC;
	}
	if (eCombat == BRANCH_SIEGE)
	{
		return TACTIC_DIG_IN;
	}

	const CvPlot* pPlot = kUnit.plot();
	if (isCover(pPlot))
	{
		return TACTIC_AMBUSH;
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

	if (iCavalry > iArtillery * 2 + iOthers)
	{
		return TACTIC_SQUARE;
	}
	if (iArtillery * 2 > iOthers || !canHave(kUnit, TACTIC_VOLLEY))
	{
		return TACTIC_DIG_IN;
	}
	return TACTIC_VOLLEY;
}

void CvTactics::appendUnitHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	if (!isActive() || kUnit.getTactic() == NO_TACTIC)
	{
		return;
	}
	const bool bOurs = kUnit.getTeam() == GC.getGameINLINE().getActiveTeam();
	if (!bOurs && (kUnit.getTacticPhase() == 0 || kUnit.getTactic() == TACTIC_AMBUSH)) // (an ambush is a surprise)
	{
		return;
	}

	const CvWString szName = gDLL->getText(aszTacticKeys[kUnit.getTactic()]);
	szBuffer.append(NEWLINE);
	if (kUnit.getTacticPhase() > 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_PHASE", szName.GetCString(), kUnit.getTacticPhase(), PHASES + 0));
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
	const int iEscape = getEscapeChance(kAttacker);
	if (iEscape > 0)
	{
		szBuffer.append(NEWLINE);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_COMBAT_CARACOLE", iEscape));
	}
}

void CvTactics::appendCommandHelp(CvWStringBuffer& szBuffer, CommandTypes eCommand)
{
	const int iTactic = getCommandTactic(eCommand);
	CvWString szText;
	switch (iTactic)
	{
	case TACTIC_DIG_IN:
		szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_DIG_IN_HELP", DIG_IN_ARTILLERY + 0);
		break;
	case TACTIC_SQUARE:
		szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_SQUARE_HELP", SQUARE_CAVALRY + 0, SQUARE_GUN + 0, SQUARE_ARTILLERY + 0);
		break;
	case TACTIC_VOLLEY:
		szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_VOLLEY_HELP", VOLLEY_DAMAGE + 0);
		break;
	case TACTIC_AMBUSH:
		szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_AMBUSH_HELP", AMBUSH_DAMAGE + 0, AMBUSH_ATTACK + 0);
		break;
	case TACTIC_CARACOLE:
		szText = gDLL->getText("TXT_KEY_MENFOLK_TACTIC_CARACOLE_HELP", CARACOLE_ESCAPE + 0, CARACOLE_DEFENSE + 0);
		break;
	default:
		return;
	}
	szBuffer.append(NEWLINE);
	szBuffer.append(szText);
	szBuffer.append(NEWLINE);
	if (iTactic == TACTIC_CARACOLE)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MOVING", PHASES + 0));
	}
	else if (getMarchPhases(iTactic) > 1)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_MARCH", PHASES + 0, getMarchPhases(iTactic)));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_TACTIC_RULE_STANDING", PHASES + 0));
	}
}
