#include "CvGameCoreDLL.h"
#include "CvSeaPlaces.h"
#include "CvPlayerAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"
#include "CvDLLPythonIFaceBase.h"
#include "CyArgsList.h"

static const int MAX_SEA_PLACES = 30;

bool CvSeaPlaces::canName(const CvUnit& kUnit, bool bTestVisible)
{
	const CvPlot* pPlot = kUnit.plot();
	const CvPlayer& kPlayer = GET_PLAYER(kUnit.getOwnerINLINE());
	if (kUnit.getDomainType() != DOMAIN_SEA || !kPlayer.isHuman() || pPlot == NULL || !kUnit.isOnMap_() || kUnit.isCargo() || !pPlot->isWater() || pPlot->isCity())
	{
		return false;
	}
	return bTestVisible || kPlayer.getNumSeaPlaces() < MAX_SEA_PLACES || kPlayer.findSeaPlace(*pPlot) >= 0;
}

void CvSeaPlaces::askName(const CvUnit& kUnit)
{
	if (kUnit.getOwnerINLINE() != GC.getGameINLINE().getActivePlayer() || gDLL->getInterfaceIFace()->getHeadSelectedUnit() != &kUnit || !canName(kUnit, false))
	{
		return;
	}
	CyArgsList argsList;
	argsList.add(kUnit.getX_INLINE());
	argsList.add(kUnit.getY_INLINE());
	long lResult = 0;
	gDLL->getPythonIFace()->callFunction(PYGameModule, "nameSeaPlace", argsList.makeFunctionArgs(), &lResult);
}

// ---- the list of a player ----

int CvPlayer::getNumSeaPlaces() const
{
	return static_cast<int>(std::min(m_aiSeaPlacePlots.size(), m_aszSeaPlaceNames.size()));
}

CvPlot* CvPlayer::getSeaPlacePlot(int iIndex) const
{
	return iIndex >= 0 && iIndex < getNumSeaPlaces() ? GC.getMap().plotByIndexINLINE(m_aiSeaPlacePlots[iIndex]) : NULL;
}

CvWString CvPlayer::getSeaPlaceName(int iIndex) const
{
	if (iIndex < 0 || iIndex >= getNumSeaPlaces())
	{
		return CvWString();
	}
	return m_aszSeaPlaceNames[iIndex];
}

int CvPlayer::findSeaPlace(const CvPlot& kPlot) const
{
	const int iPlot = GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE());
	for (int i = 0; i < getNumSeaPlaces(); ++i)
	{
		if (m_aiSeaPlacePlots[i] == iPlot)
		{
			return i;
		}
	}
	return -1;
}

// an empty name removes the place
void CvPlayer::setSeaPlace(const CvPlot& kPlot, const CvWString& szName)
{
	const int iIndex = findSeaPlace(kPlot);
	if (szName.empty())
	{
		if (iIndex >= 0)
		{
			m_aiSeaPlacePlots.erase(m_aiSeaPlacePlots.begin() + iIndex);
			m_aszSeaPlaceNames.erase(m_aszSeaPlaceNames.begin() + iIndex);
		}
	}
	else if (iIndex >= 0)
	{
		m_aszSeaPlaceNames[iIndex] = szName;
	}
	else if (kPlot.isWater() && getNumSeaPlaces() < MAX_SEA_PLACES)
	{
		m_aiSeaPlacePlots.push_back(GC.getMap().plotNumINLINE(kPlot.getX_INLINE(), kPlot.getY_INLINE()));
		m_aszSeaPlaceNames.push_back(szName);
	}
}
