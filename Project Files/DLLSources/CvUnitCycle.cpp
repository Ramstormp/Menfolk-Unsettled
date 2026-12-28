#include "CvGameCoreDLL.h"
#include "CvUnitCycle.h"
#include "CvGameAI.h"
#include "CvPlayerAI.h"
#include "CvSelectionGroup.h"
#include "CvUnit.h"
#include "CvDLLInterfaceIFaceBase.h"

static const int IN_VIEW = 8; // plots
static const int STEADY_VIEW = 4; // so close that the view need not move
static const int UNARMED = 6; // in a fight a soldier some plots away comes before a settler beside him

// of the active player's screen only, nothing of this is part of the game
static int s_iFightTurn = -1;
static int s_iFightX = 0;
static int s_iFightY = 0;

void CvUnitCycle::noteFight(const CvUnit& kUnit, const CvPlot& kPlot)
{
	const CvGame& kGame = GC.getGameINLINE();
	if (kUnit.getOwnerINLINE() == kGame.getActivePlayer() && kUnit.isHuman() && !kUnit.isAutomated())
	{
		s_iFightTurn = kGame.getGameTurn();
		s_iFightX = kPlot.getX_INLINE();
		s_iFightY = kPlot.getY_INLINE();
	}
}

void CvUnitCycle::endFight()
{
	s_iFightTurn = -1;
}

bool CvUnitCycle::next()
{
	const PlayerTypes ePlayer = GC.getGameINLINE().getActivePlayer();
	if (ePlayer == NO_PLAYER)
	{
		return false;
	}
	bool bFight = s_iFightTurn == GC.getGameINLINE().getGameTurn();
	int iX = s_iFightX;
	int iY = s_iFightY;
	const CvUnit* pLast = gDLL->getInterfaceIFace()->getHeadSelectedUnit();
	if (pLast != NULL && pLast->getOwnerINLINE() == ePlayer && pLast->isOnMap())
	{
		if (bFight && plotDistance(iX, iY, pLast->getX_INLINE(), pLast->getY_INLINE()) > IN_VIEW)
		{
			endFight(); // the player has gone elsewhere
			bFight = false;
		}
		iX = pLast->getX_INLINE();
		iY = pLast->getY_INLINE();
	}
	else if (!bFight)
	{
		return false;
	}

	const CvPlayer& kPlayer = GET_PLAYER(ePlayer);
	CvSelectionGroup* pBest = NULL;
	int iBest = MAX_INT;
	int iBestDistance = 0;
	bool bBusy = false;
	int iLoop;
	for (CvSelectionGroup* pGroup = kPlayer.firstSelectionGroup(&iLoop); pGroup != NULL; pGroup = kPlayer.nextSelectionGroup(&iLoop))
	{
		if (pGroup->getHeadUnit() == NULL || !pGroup->isOnMap())
		{
			continue;
		}
		const int iDistance = plotDistance(iX, iY, pGroup->getX(), pGroup->getY());
		if (iDistance > IN_VIEW)
		{
			continue;
		}
		if (!pGroup->readyToSelect())
		{
			bBusy = bBusy || pGroup->isBusy();
			continue;
		}
		const int iValue = iDistance + (bFight && !pGroup->getHeadUnit()->canAttack() ? UNARMED : 0);
		if (iValue < iBest)
		{
			iBest = iValue;
			iBestDistance = iDistance;
			pBest = pGroup;
		}
	}
	if (pBest == NULL)
	{
		if (bFight && bBusy)
		{
			gDLL->getInterfaceIFace()->setCycleSelectionCounter(2); // ask again in a moment
			return true; // the blows are still being struck, they may leave somebody ready
		}
		endFight(); // nothing left to do here
		return false;
	}
	gDLL->getInterfaceIFace()->selectUnit(pBest->getHeadUnit(), true);
	if (iBestDistance > STEADY_VIEW)
	{
		gDLL->getInterfaceIFace()->lookAtSelectionPlot();
	}
	return true;
}
