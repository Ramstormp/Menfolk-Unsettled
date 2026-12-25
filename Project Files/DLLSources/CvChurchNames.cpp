#include "CvGameCoreDLL.h"
#include "CvChurchNames.h"
#include "CvPlayerAI.h"
#include "CvGameAI.h"

CvChurchNames::ChurchTypes CvChurchNames::getChurch(PlayerTypes ePlayer)
{
	if (ePlayer == NO_PLAYER)
	{
		ePlayer = GC.getGameINLINE().getActivePlayer();
	}
	if (ePlayer == NO_PLAYER || GET_PLAYER(ePlayer).getCivilizationType() == NO_CIVILIZATION)
	{
		return CHURCH_MONASTIC;
	}
	const char* const szCiv = GC.getCivilizationInfo(GET_PLAYER(ePlayer).getCivilizationType()).getType();
	if (strstr(szCiv, "ENGLAND") != NULL || strstr(szCiv, "DUTCH") != NULL)
	{
		return CHURCH_SEPARATIST;
	}
	if (strstr(szCiv, "SWEDEN") != NULL || strstr(szCiv, "DENMARK") != NULL)
	{
		return CHURCH_LUTHERAN;
	}
	return CHURCH_MONASTIC;
}

CvWString CvChurchNames::getImprovement(ImprovementTypes eImprovement, PlayerTypes eOwner)
{
	if (eImprovement == NO_IMPROVEMENT)
	{
		return CvWString();
	}
	const CvImprovementInfo& kInfo = GC.getImprovementInfo(eImprovement);
	const ChurchTypes eChurch = kInfo.isMonastery() ? getChurch(eOwner) : CHURCH_MONASTIC;
	if (eChurch == CHURCH_MONASTIC)
	{
		return kInfo.getDescription();
	}
	const bool bLarge = kInfo.getImprovementUpgrade() == NO_IMPROVEMENT;
	if (eChurch == CHURCH_SEPARATIST)
	{
		return gDLL->getText(bLarge ? "TXT_KEY_MENFOLK_LARGE_SEPARATIST_COMMUNITY" : "TXT_KEY_MENFOLK_SEPARATIST_COMMUNITY");
	}
	return gDLL->getText(bLarge ? "TXT_KEY_MENFOLK_LARGE_RELIGIOUS_COMMUNITY" : "TXT_KEY_MENFOLK_RELIGIOUS_COMMUNITY");
}

CvWString CvChurchNames::getBuild(BuildTypes eBuild, PlayerTypes ePlayer)
{
	if (eBuild == NO_BUILD)
	{
		return CvWString();
	}
	const CvBuildInfo& kInfo = GC.getBuildInfo(eBuild);
	const ImprovementTypes eImprovement = static_cast<ImprovementTypes>(kInfo.getImprovement());
	if (eImprovement != NO_IMPROVEMENT && GC.getImprovementInfo(eImprovement).isMonastery() && getChurch(ePlayer) != CHURCH_MONASTIC)
	{
		return gDLL->getText("TXT_KEY_MENFOLK_BUILD_COMMUNITY", getImprovement(eImprovement, ePlayer).GetCString());
	}
	return kInfo.getDescription();
}

CvWString CvChurchNames::getAction(int iAction)
{
	const CvActionInfo& kAction = GC.getActionInfo(iAction);
	std::wstring szText = kAction.getHotKeyDescription();
	if (kAction.getMissionType() == MISSION_BUILD)
	{
		const BuildTypes eBuild = static_cast<BuildTypes>(kAction.getMissionData());
		if (eBuild != NO_BUILD)
		{
			const std::wstring szOld = GC.getBuildInfo(eBuild).getDescription();
			const std::wstring szNew = getBuild(eBuild, NO_PLAYER);
			const size_t iPos = szOld.empty() ? std::wstring::npos : szText.find(szOld);
			if (iPos != std::wstring::npos && szNew != szOld)
			{
				szText.replace(iPos, szOld.length(), szNew);
			}
		}
	}
	return szText.c_str();
}
