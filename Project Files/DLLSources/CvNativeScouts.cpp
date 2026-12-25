#include "CvGameCoreDLL.h"
#include "CvNativeScouts.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"

static const int RANGE = 4; // fixed, because the sight has to be taken back from the same plots

CvCity* CvNativeScouts::findVillage(const CvUnit& kUnit)
{
	const PlayerTypes eOwner = kUnit.getOwnerINLINE();
	if (!kUnit.isOnMap() || kUnit.isCargo() || kUnit.plot() == NULL || kUnit.isGoods() || GET_PLAYER(eOwner).isNative() || GET_PLAYER(eOwner).getParent() == NO_PLAYER)
	{
		return NULL;
	}
	CvCity* pBest = NULL;
	for (int iDX = -1; iDX <= 1; ++iDX)
	{
		for (int iDY = -1; iDY <= 1; ++iDY)
		{
			const CvPlot* const pPlot = plotXY(kUnit.getX_INLINE(), kUnit.getY_INLINE(), iDX, iDY);
			CvCity* const pCity = pPlot != NULL ? pPlot->getPlotCity() : NULL;
			if (pCity == NULL || !pCity->isNative() || !pPlot->isRevealed(kUnit.getTeam(), false))
			{
				continue;
			}
			const CvTeam& kTribe = GET_TEAM(pCity->getTeam());
			if (!kTribe.isHasMet(kUnit.getTeam()) || kTribe.isAtWar(kUnit.getTeam()))
			{
				continue;
			}
			if (iDX == 0 && iDY == 0)
			{
				return pCity;
			}
			// the one that has not been asked yet
			if (pBest == NULL || (pBest->getScoutTeam() != NO_TEAM && pCity->getScoutTeam() == NO_TEAM))
			{
				pBest = pCity;
			}
		}
	}
	return pBest;
}

bool CvNativeScouts::isOwnPeopleThere(const CvCity& kVillage, PlayerTypes ePlayer)
{
	return kVillage.getMissionaryPlayer() == ePlayer || kVillage.getTradePostPlayer() == ePlayer;
}

bool CvNativeScouts::isDisliked(const CvCity& kVillage, PlayerTypes ePlayer)
{
	const AttitudeTypes eAttitude = GET_PLAYER(kVillage.getOwnerINLINE()).AI_getAttitude(ePlayer);
	return eAttitude == ATTITUDE_FURIOUS || (eAttitude == ATTITUDE_ANNOYED && !isOwnPeopleThere(kVillage, ePlayer));
}

// somebody we are at war with and whom they like, and more than us
PlayerTypes CvNativeScouts::getProtectedEnemy(const CvCity& kVillage, PlayerTypes ePlayer)
{
	CvPlayerAI& kTribe = GET_PLAYER(kVillage.getOwnerINLINE());
	const AttitudeTypes eOurs = kTribe.AI_getAttitude(ePlayer);
	const CvTeam& kTeam = GET_TEAM(GET_PLAYER(ePlayer).getTeam());
	for (int i = 0; i < MAX_PLAYERS; ++i)
	{
		const PlayerTypes eEnemy = static_cast<PlayerTypes>(i);
		const CvPlayer& kEnemy = GET_PLAYER(eEnemy);
		if (eEnemy == ePlayer || eEnemy == kVillage.getOwnerINLINE() || !kEnemy.isAlive() || kEnemy.isEurope() || GC.getGameINLINE().isBarbarianPlayer(eEnemy)
			|| !kTeam.isAtWar(kEnemy.getTeam()) || !GET_TEAM(kVillage.getTeam()).isHasMet(kEnemy.getTeam()))
		{
			continue;
		}
		const AttitudeTypes eTheirs = kTribe.AI_getAttitude(eEnemy);
		if (eTheirs >= ATTITUDE_PLEASED && eTheirs > eOurs)
		{
			return eEnemy;
		}
	}
	return NO_PLAYER;
}

int CvNativeScouts::getPrice(const CvCity& kVillage, PlayerTypes ePlayer)
{
	if (isOwnPeopleThere(kVillage, ePlayer))
	{
		return 0;
	}
	const int iPrice = GC.getDefineINT("MENFOLK_SCOUTS_GOLD");
	switch (GET_PLAYER(kVillage.getOwnerINLINE()).AI_getAttitude(ePlayer))
	{
	case ATTITUDE_FRIENDLY: return iPrice / 2;
	case ATTITUDE_PLEASED: return iPrice;
	default: return iPrice * 2;
	}
}

bool CvNativeScouts::canAsk(const CvUnit& kUnit, bool bTestVisible)
{
	const CvCity* const pVillage = findVillage(kUnit);
	if (pVillage == NULL || GC.getDefineINT("MENFOLK_SCOUTS_GOLD") <= 0)
	{
		return false;
	}
	const PlayerTypes ePlayer = kUnit.getOwnerINLINE();
	return bTestVisible || (pVillage->getScoutTeam() == NO_TEAM && !isDisliked(*pVillage, ePlayer) && getProtectedEnemy(*pVillage, ePlayer) == NO_PLAYER
		&& GET_PLAYER(ePlayer).getGold() >= getPrice(*pVillage, ePlayer));
}

void CvNativeScouts::changeSight(const CvCity& kVillage, TeamTypes eTeam, int iChange)
{
	for (int iDX = -RANGE; iDX <= RANGE; ++iDX)
	{
		for (int iDY = -RANGE; iDY <= RANGE; ++iDY)
		{
			CvPlot* const pPlot = plotXY(kVillage.getX_INLINE(), kVillage.getY_INLINE(), iDX, iDY);
			if (pPlot != NULL && plotDistance(iDX, iDY, 0, 0) <= RANGE)
			{
				pPlot->changeVisibilityCount(eTeam, iChange, NO_INVISIBLE);
			}
		}
	}
}

int CvNativeScouts::countEnemies(const CvCity& kVillage, TeamTypes eTeam)
{
	int iEnemies = 0;
	for (int iDX = -RANGE; iDX <= RANGE; ++iDX)
	{
		for (int iDY = -RANGE; iDY <= RANGE; ++iDY)
		{
			const CvPlot* const pPlot = plotXY(kVillage.getX_INLINE(), kVillage.getY_INLINE(), iDX, iDY);
			if (pPlot == NULL || plotDistance(iDX, iDY, 0, 0) > RANGE)
			{
				continue;
			}
			for (int i = 0; i < pPlot->getNumUnits(); ++i)
			{
				const CvUnit* const pUnit = pPlot->getUnitByIndex(i);
				if (pUnit != NULL && !pUnit->isCargo() && !pUnit->isGoods() && !pUnit->isInvisible(eTeam, false) && GET_TEAM(eTeam).isAtWar(pUnit->getTeam()))
				{
					++iEnemies;
				}
			}
		}
	}
	return iEnemies;
}

void CvNativeScouts::ask(CvUnit& kUnit)
{
	if (!canAsk(kUnit, false))
	{
		return;
	}
	CvCity& kVillage = *findVillage(kUnit);
	const PlayerTypes ePlayer = kUnit.getOwnerINLINE();
	const int iPrice = getPrice(kVillage, ePlayer);
	OOS_LOG("CvNativeScouts::ask", iPrice);
	GET_PLAYER(ePlayer).changeGold(-iPrice);
	GET_PLAYER(kVillage.getOwnerINLINE()).changeGold(iPrice);
	kVillage.setScoutTeam(kUnit.getTeam());
	changeSight(kVillage, kUnit.getTeam(), 1);

	const int iEnemies = countEnemies(kVillage, kUnit.getTeam());
	gDLL->UI().addPlayerMessage(ePlayer, true, GC.getEVENT_MESSAGE_TIME(),
		iEnemies > 0 ? gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_ENEMIES", kVillage.getNameKey(), iEnemies) : gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_QUIET", kVillage.getNameKey()),
		kVillage.coord(), "AS2D_POSITIVE_DINK", MESSAGE_TYPE_MINOR_EVENT, kUnit.getButton(), COLOR_WHITE, true, true);
}

void CvNativeScouts::endReport(CvCity& kVillage)
{
	const TeamTypes eTeam = kVillage.getScoutTeam();
	if (eTeam != NO_TEAM)
	{
		kVillage.setScoutTeam(NO_TEAM);
		changeSight(kVillage, eTeam, -1);
	}
}

void CvNativeScouts::doTurn()
{
	for (int i = 0; i < MAX_PLAYERS; ++i)
	{
		CvPlayer& kPlayer = GET_PLAYER(static_cast<PlayerTypes>(i));
		if (!kPlayer.isAlive() || !kPlayer.isNative())
		{
			continue;
		}
		int iLoop;
		for (CvCity* pCity = kPlayer.firstCity(&iLoop); pCity != NULL; pCity = kPlayer.nextCity(&iLoop))
		{
			endReport(*pCity);
		}
	}
}

void CvNativeScouts::appendCommandHelp(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	const CvCity* const pVillage = findVillage(kUnit);
	if (pVillage == NULL)
	{
		return;
	}
	const PlayerTypes ePlayer = kUnit.getOwnerINLINE();
	const wchar* const szTribe = GET_PLAYER(pVillage->getOwnerINLINE()).getCivilizationAdjectiveKey();
	const int iPrice = getPrice(*pVillage, ePlayer);
	szBuffer.append(NEWLINE);
	szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_HELP", pVillage->getNameKey(), RANGE));
	szBuffer.append(NEWLINE);
	const PlayerTypes eFriend = getProtectedEnemy(*pVillage, ePlayer);
	if (pVillage->getScoutTeam() != NO_TEAM)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_DONE"));
	}
	else if (isDisliked(*pVillage, ePlayer))
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_DISLIKE", szTribe));
	}
	else if (eFriend != NO_PLAYER)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_FRIEND", szTribe, GET_PLAYER(eFriend).getCivilizationShortDescriptionKey()));
	}
	else if (iPrice == 0)
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_FREE"));
	}
	else
	{
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_SCOUTS_PRICE", iPrice));
		if (GET_PLAYER(ePlayer).getGold() < iPrice)
		{
			szBuffer.append(NEWLINE);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_PORTERS_NO_GOLD"));
		}
	}
}
