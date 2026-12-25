#include "CvGameCoreDLL.h"
#include "CvTribalLand.h"
#include "CvPlayerAI.h"
#include "CvTeamAI.h"
#include "CvGameAI.h"
#include "CvDLLInterfaceIFaceBase.h"

static bool g_bCapturing = false;

CvTribalLand::CaptureScope::CaptureScope(bool bCapture) : m_bOld(g_bCapturing)
{
	g_bCapturing = bCapture;
}

CvTribalLand::CaptureScope::~CaptureScope()
{
	g_bCapturing = m_bOld;
}

bool CvTribalLand::isCapturing()
{
	return g_bCapturing;
}

static void message(const CvCity& kCity, const CvWString& szText, bool bGood)
{
	gDLL->UI().addPlayerMessage(kCity.getOwnerINLINE(), !bGood, GC.getEVENT_MESSAGE_TIME(), szText, bGood ? "AS2D_POSITIVE_DINK" : "AS2D_DEAL_CANCELLED", MESSAGE_TYPE_MAJOR_EVENT,
		"", bGood ? COLOR_GREEN : COLOR_RED, kCity.getX_INLINE(), kCity.getY_INLINE(), true, true);
}

bool CvTribalLand::isTakenFromColonists(const CvCity& kCity)
{
	const PlayerTypes eFormer = kCity.getPreviousOwner();
	const PlayerTypes eOriginal = kCity.getOriginalOwner();
	return eFormer != NO_PLAYER && !GET_PLAYER(eFormer).isNative()
		&& (eOriginal == NO_PLAYER || !GET_PLAYER(eOriginal).isNative()) // (it was a village once)
		&& eOriginal != kCity.getOwnerINLINE() // (we took the land ourselves and only got it back)
		&& kCity.getGameTurnAcquired() == GC.getGameINLINE().getGameTurn();
}

// theirs, and the colonists before us had less of a right to it
bool CvTribalLand::isClaimed(const CvCity& kCity, const CvPlot& kPlot, PlayerTypes eTribe)
{
	const int iCulture = kPlot.getCulture(eTribe);
	return kPlot.getOwnerINLINE() != eTribe && iCulture > kPlot.getCulture(kCity.getPreviousOwner()) && iCulture > kPlot.getCulture(kCity.getOwnerINLINE());
}

PlayerTypes CvTribalLand::getClaimant(const CvCity& kCity)
{
	const CvPlayer& kOwner = GET_PLAYER(kCity.getOwnerINLINE());
	if (!isTakenFromColonists(kCity) || kOwner.isNative() || kOwner.isEurope())
	{
		return NO_PLAYER;
	}
	PlayerTypes eBest = NO_PLAYER;
	int iBest = 0;
	for (int iPlayer = 0; iPlayer < MAX_PLAYERS; ++iPlayer)
	{
		const PlayerTypes eTribe = (PlayerTypes)iPlayer;
		const CvPlayer& kTribe = GET_PLAYER(eTribe);
		if (!kTribe.isAlive() || !kTribe.isNative() || !GET_TEAM(kTribe.getTeam()).isHasMet(kOwner.getTeam()) || GET_TEAM(kTribe.getTeam()).isAtWar(kOwner.getTeam()))
		{
			continue;
		}
		int iCount = 0;
		for (int i = 0; i < NUM_CITY_PLOTS; ++i)
		{
			const CvPlot* pPlot = plotCity(kCity.getX_INLINE(), kCity.getY_INLINE(), i);
			if (pPlot != NULL && isClaimed(kCity, *pPlot, eTribe))
			{
				++iCount;
			}
		}
		if (iCount > iBest)
		{
			iBest = iCount;
			eBest = eTribe;
		}
	}
	return eBest;
}

// they have a pact with us or fight the same enemy
bool CvTribalLand::isAlly(const CvCity& kCity, PlayerTypes eTribe)
{
	const CvTeam& kTribeTeam = GET_TEAM(GET_PLAYER(eTribe).getTeam());
	return kTribeTeam.isDefensivePact(kCity.getTeam()) || kTribeTeam.isAtWar(GET_PLAYER(kCity.getPreviousOwner()).getTeam());
}

// as CvPlot::getBuyPrice while the tribe still owned it
int CvTribalLand::getPlotPrice(const CvCity& kCity, const CvPlot& kPlot, PlayerTypes eTribe)
{
	static const int iMinCulture = GC.getDefineINT("BUY_PLOT_MIN_CULTURE");
	static const int iCost = GC.getDefineINT("BUY_PLOT_BASE_CULTURE_COST");
	static const int iOwnedModifier = GC.getDefineINT("BUY_PLOT_OWNED_COST_MODIFIER");

	const int iCulture = std::max(iMinCulture * GC.getGameSpeedInfo(GC.getGameINLINE().getGameSpeedType()).getGrowthPercent() / 100, kPlot.getCulture(eTribe));
	int iModifier = 100 + iOwnedModifier;
	const PlayerTypes aePlayers[] = { eTribe, kCity.getOwnerINLINE() };
	for (int i = 0; i < 2; ++i)
	{
		for (int iTrait = 0; iTrait < GC.getNumTraitInfos(); ++iTrait)
		{
			if (GET_PLAYER(aePlayers[i]).hasTrait((TraitTypes)iTrait))
			{
				iModifier = iModifier * (100 + GC.getTraitInfo((TraitTypes)iTrait).getLandPriceDiscount()) / 100;
			}
		}
	}
	return iCulture * iCost * std::max(0, iModifier) / 100;
}

int CvTribalLand::getPrice(const CvCity& kCity, PlayerTypes eTribe)
{
	int iPrice = 0;
	for (int i = 0; i < NUM_CITY_PLOTS; ++i)
	{
		const CvPlot* pPlot = plotCity(kCity.getX_INLINE(), kCity.getY_INLINE(), i);
		if (pPlot != NULL && isClaimed(kCity, *pPlot, eTribe))
		{
			iPrice += getPlotPrice(kCity, *pPlot, eTribe);
		}
	}
	return iPrice;
}

void CvTribalLand::onRaze(const CvCity& kCity, PlayerTypes eTribe)
{
	CvPlayerAI& kTribe = GET_PLAYER(eTribe);
	kTribe.AI_changeAttitudeExtra(kCity.getOwnerINLINE(), isAlly(kCity, eTribe) ? 3 : 2);
	message(kCity, gDLL->getText("TXT_KEY_MENFOLK_LAND_FREED", kTribe.getCivilizationAdjectiveKey(), kCity.getNameKey()), true);
}

void CvTribalLand::keep(CvCity& kCity, bool bPay)
{
	const PlayerTypes eTribe = getClaimant(kCity);
	if (eTribe == NO_PLAYER)
	{
		return;
	}
	CvPlayerAI& kTribe = GET_PLAYER(eTribe);
	CvPlayerAI& kOwner = GET_PLAYER(kCity.getOwnerINLINE());
	const int iPrice = getPrice(kCity, eTribe);
	if (bPay && kOwner.getGold() >= iPrice)
	{
		for (int i = 0; i < NUM_CITY_PLOTS; ++i)
		{
			CvPlot* pPlot = plotCity(kCity.getX_INLINE(), kCity.getY_INLINE(), i);
			if (pPlot != NULL && isClaimed(kCity, *pPlot, eTribe))
			{
				const int iCulture = pPlot->getCulture(eTribe);
				pPlot->setCulture(eTribe, 0, false);
				pPlot->changeCulture(kOwner.getID(), iCulture, true);
			}
		}
		kOwner.changeGold(-iPrice);
		kTribe.changeGold(iPrice * GC.getDefineINT("BUY_PLOT_SELLER_INCOME_PERCENT") / 100);
		kOwner.AI_changeGoldTradedTo(eTribe, iPrice);
		kTribe.AI_invalidateCloseBordersAttitudeCache();
		message(kCity, gDLL->getText("TXT_KEY_MENFOLK_LAND_PAID", kTribe.getCivilizationAdjectiveKey(), kCity.getNameKey(), iPrice), true);
		return;
	}

	int iPlots = 0;
	for (int i = 0; i < NUM_CITY_PLOTS; ++i)
	{
		const CvPlot* pPlot = plotCity(kCity.getX_INLINE(), kCity.getY_INLINE(), i);
		if (pPlot != NULL && isClaimed(kCity, *pPlot, eTribe))
		{
			++iPlots;
		}
	}
	const bool bAlly = isAlly(kCity, eTribe);
	kTribe.AI_changeAttitudeExtra(kOwner.getID(), -1);
	kTribe.AI_invalidateCloseBordersAttitudeCache();
	message(kCity, gDLL->getText("TXT_KEY_MENFOLK_LAND_KEPT", kTribe.getCivilizationAdjectiveKey(), kCity.getNameKey()), false);
	if (!bAlly)
	{
		// half as bad as when we had taken the land ourselves
		kTribe.AI_diplomaticHissyFit(kOwner.getID(), GC.getLeaderHeadInfo(kTribe.getPersonalityType()).getCloseBordersAttitudeChange() * iPlots / (2 * std::max(1, kTribe.getNumCities())));
	}
}

// it pays or burns the colony to keep the friendship of a tribe
void CvTribalLand::decideAI(CvCity& kCity, bool& bRaze, bool& bPay)
{
	bPay = false;
	const PlayerTypes eTribe = getClaimant(kCity);
	if (bRaze || eTribe == NO_PLAYER)
	{
		return;
	}
	const CvPlayerAI& kOwner = GET_PLAYER(kCity.getOwnerINLINE());
	const bool bAlly = isAlly(kCity, eTribe);
	if (!bAlly && GET_PLAYER(eTribe).AI_getAttitude(kOwner.getID()) < ATTITUDE_PLEASED)
	{
		return;
	}
	if (kOwner.getGold() >= 2 * getPrice(kCity, eTribe))
	{
		bPay = true;
	}
	else if (bAlly && kCity.getPopulation() <= 2 && kOwner.canRaze(&kCity))
	{
		bRaze = true;
	}
}

CvWString CvTribalLand::getPopupText(const CvCity& kCity, PlayerTypes eTribe, bool bCanRaze)
{
	CvPlayerAI& kTribe = GET_PLAYER(eTribe);
	const wchar* szTribe = kTribe.getCivilizationAdjectiveKey();
	CvWString szText = gDLL->getText("TXT_KEY_MENFOLK_LAND_CLAIM", szTribe, GC.getAttitudeInfo(kTribe.AI_getAttitude(kCity.getOwnerINLINE())).getTextKeyWide());
	if (bCanRaze)
	{
		szText += gDLL->getText("TXT_KEY_MENFOLK_LAND_IF_RAZED");
	}
	szText += gDLL->getText(isAlly(kCity, eTribe) ? "TXT_KEY_MENFOLK_LAND_IF_KEPT_ALLY" : "TXT_KEY_MENFOLK_LAND_IF_KEPT");
	const int iPrice = getPrice(kCity, eTribe);
	if (GET_PLAYER(kCity.getOwnerINLINE()).getGold() < iPrice)
	{
		szText += gDLL->getText("TXT_KEY_MENFOLK_LAND_TOO_EXPENSIVE", iPrice);
	}
	return szText;
}
