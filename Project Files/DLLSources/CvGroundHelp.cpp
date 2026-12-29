#include "CvGameCoreDLL.h"
#include "CvGroundHelp.h"
#include "CvGameTextMgr.h"
#include "CvInfos.h"
#include "CvUnit.h"
#include "CvPlot.h"

struct KindOfGround
{
	const char* szText;
	const char* szMembers; // each one between two bars
};

static const KindOfGround s_akKinds[] =
{
	{"TXT_KEY_MENFOLK_GROUND_WOODS", "|FEATURE_FOREST|FEATURE_FOREST_EVERGREEN|FEATURE_DENSE_FOREST|FEATURE_FOREST_TUNDRA|FEATURE_ANCIENT_FOREST|FEATURE_LIGHT_FOREST|FEATURE_THICKET|"},
	{"TXT_KEY_MENFOLK_GROUND_JUNGLE", "|FEATURE_JUNGLE|FEATURE_TROPICAL_GROVES|"},
	{"TXT_KEY_MENFOLK_GROUND_WETLANDS", "|FEATURE_MANGROVE|FEATURE_SWAMP|FEATURE_BOG|TERRAIN_MARSH|TERRAIN_WETLAND|TERRAIN_MOON_FENS|"},
	{"TXT_KEY_MENFOLK_GROUND_RIVERS", "|FEATURE_RIVER_FORD|TERRAIN_LARGE_RIVERS|"},
	{"TXT_KEY_MENFOLK_GROUND_OPEN", "|TERRAIN_GRASS|TERRAIN_PLAINS|TERRAIN_PLAINS_FERTILE|TERRAIN_SAVANNAH|TERRAIN_SHRUBLAND|TERRAIN_CLOUD_FOOTHILLS|TERRAIN_GOLDEN_HEIGHTS|"},
	{"TXT_KEY_MENFOLK_GROUND_WINDS", "|FEATURE_STORM|FEATURE_VENT_DEF|FEATURE_VENT_FAV|"},
};

void CvGroundHelp::add(const CvInfoBase& kInfo, int iAttack, int iDefense)
{
	if (iAttack == 0 && iDefense == 0)
	{
		return;
	}
	Ground kGround;
	kGround.szName = kInfo.getDescription();
	kGround.iAttack = iAttack;
	kGround.iDefense = iDefense;
	const CvString szType = CvString::format("|%s|", kInfo.getType());
	for (int iKind = 0; iKind < NUM_KINDS; ++iKind)
	{
		if (strstr(s_akKinds[iKind].szMembers, szType.c_str()) != NULL)
		{
			m_aakKinds[iKind].push_back(kGround);
			return;
		}
	}
	m_akOthers.push_back(kGround);
}

// one or two are named, more of them are "Woods"
CvWString CvGroundHelp::getKindName(int iKind, const std::vector<Ground>& akGround)
{
	if (akGround.size() > 2)
	{
		return gDLL->getText(s_akKinds[iKind].szText);
	}
	CvWString szName = akGround[0].szName;
	if (akGround.size() == 2 && akGround[1].szName != szName)
	{
		szName += L", " + akGround[1].szName;
	}
	return szName;
}

static CvWString getRange(int iLeast, int iMost)
{
	return iLeast == iMost ? CvWString::format(L"%+d%%", iMost) : gDLL->getText("TXT_KEY_MENFOLK_GROUND_RANGE", CvWString::format(L"%+d", iLeast).GetCString(), CvWString::format(L"%+d%%", iMost).GetCString());
}

void CvGroundHelp::write(CvWStringBuffer& szBuffer, const wchar* pcNewline) const
{
	for (int iLine = 0; iLine < NUM_KINDS + (int) m_akOthers.size(); ++iLine)
	{
		std::vector<Ground> akGround;
		if (iLine < NUM_KINDS)
		{
			akGround = m_aakKinds[iLine];
		}
		else
		{
			akGround.push_back(m_akOthers[iLine - NUM_KINDS]);
		}
		if (akGround.empty())
		{
			continue;
		}
		int iLeastAttack = MAX_INT;
		int iMostAttack = MIN_INT;
		int iLeastDefense = MAX_INT;
		int iMostDefense = MIN_INT;
		bool bSame = true;
		for (size_t i = 0; i < akGround.size(); ++i)
		{
			iLeastAttack = std::min(iLeastAttack, akGround[i].iAttack);
			iMostAttack = std::max(iMostAttack, akGround[i].iAttack);
			iLeastDefense = std::min(iLeastDefense, akGround[i].iDefense);
			iMostDefense = std::max(iMostDefense, akGround[i].iDefense);
			bSame = bSame && akGround[i].iAttack == akGround[i].iDefense;
		}
		const CvWString szName = iLine < NUM_KINDS ? getKindName(iLine, akGround) : akGround[0].szName;
		const CvWString szAttack = getRange(iLeastAttack, iMostAttack);
		const CvWString szDefense = getRange(iLeastDefense, iMostDefense);
		szBuffer.append(pcNewline);
		if (bSame)
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_GROUND_STRENGTH", szName.GetCString(), szAttack.GetCString()));
		}
		else if (iLeastDefense == 0 && iMostDefense == 0)
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_GROUND_ATTACK", szName.GetCString(), szAttack.GetCString()));
		}
		else if (iLeastAttack == 0 && iMostAttack == 0)
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_GROUND_DEFENSE", szName.GetCString(), szDefense.GetCString()));
		}
		else
		{
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_GROUND_BOTH", szName.GetCString(), szAttack.GetCString(), szDefense.GetCString()));
		}
	}
}

void CvGroundHelp::writeDoubleMoves(CvWStringBuffer& szBuffer, const wchar* pcNewline) const
{
	CvWString szList;
	for (int iKind = 0; iKind < NUM_KINDS; ++iKind)
	{
		if (!m_aakKinds[iKind].empty())
		{
			szList += (szList.empty() ? L"" : L", ") + getKindName(iKind, m_aakKinds[iKind]);
		}
	}
	for (size_t i = 0; i < m_akOthers.size(); ++i)
	{
		szList += (szList.empty() ? L"" : L", ") + m_akOthers[i].szName;
	}
	if (!szList.empty())
	{
		szBuffer.append(pcNewline);
		szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_GROUND_DOUBLE_MOVE", szList.GetCString()));
	}
}

void CvGroundHelp::append(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	CvGroundHelp kHelp;
	for (int i = 0; i < GC.getNumFeatureInfos(); ++i)
	{
		kHelp.add(GC.getFeatureInfo((FeatureTypes) i), kUnit.featureAttackModifier((FeatureTypes) i), kUnit.featureDefenseModifier((FeatureTypes) i));
	}
	for (int i = 0; i < GC.getNumTerrainInfos(); ++i)
	{
		kHelp.add(GC.getTerrainInfo((TerrainTypes) i), kUnit.terrainAttackModifier((TerrainTypes) i), kUnit.terrainDefenseModifier((TerrainTypes) i));
	}
	kHelp.write(szBuffer, NEWLINE);
}

void CvGroundHelp::append(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline)
{
	CvGroundHelp kHelp;
	for (int i = 0; i < GC.getNumFeatureInfos(); ++i)
	{
		kHelp.add(GC.getFeatureInfo((FeatureTypes) i), kPromotion.getFeatureAttackPercent(i), kPromotion.getFeatureDefensePercent(i));
	}
	for (int i = 0; i < GC.getNumTerrainInfos(); ++i)
	{
		kHelp.add(GC.getTerrainInfo((TerrainTypes) i), kPromotion.getTerrainAttackPercent(i), kPromotion.getTerrainDefensePercent(i));
	}
	kHelp.write(szBuffer, pcNewline);
}

void CvGroundHelp::appendDoubleMoves(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	CvGroundHelp kHelp;
	for (int i = 0; i < GC.getNumFeatureInfos(); ++i)
	{
		kHelp.add(GC.getFeatureInfo((FeatureTypes) i), kUnit.isFeatureDoubleMove((FeatureTypes) i) ? 1 : 0, 0);
	}
	for (int i = 0; i < GC.getNumTerrainInfos(); ++i)
	{
		kHelp.add(GC.getTerrainInfo((TerrainTypes) i), kUnit.isTerrainDoubleMove((TerrainTypes) i) ? 1 : 0, 0);
	}
	kHelp.writeDoubleMoves(szBuffer, NEWLINE);
}

void CvGroundHelp::appendDoubleMoves(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline)
{
	CvGroundHelp kHelp;
	for (int i = 0; i < GC.getNumFeatureInfos(); ++i)
	{
		kHelp.add(GC.getFeatureInfo((FeatureTypes) i), kPromotion.getFeatureDoubleMove(i) ? 1 : 0, 0);
	}
	for (int i = 0; i < GC.getNumTerrainInfos(); ++i)
	{
		kHelp.add(GC.getTerrainInfo((TerrainTypes) i), kPromotion.getTerrainDoubleMove(i) ? 1 : 0, 0);
	}
	kHelp.writeDoubleMoves(szBuffer, pcNewline);
}

static bool isLandBeast(UnitClassTypes eClass)
{
	const UnitTypes eUnit = (UnitTypes) GC.getUnitClassInfo(eClass).getDefaultUnitIndex();
	return eUnit != NO_UNIT && GC.getUnitInfo(eUnit).isAnimal() && GC.getUnitInfo(eUnit).getDomainType() == DOMAIN_LAND;
}

void CvGroundHelp::addFoe(std::vector<Foes>& akFoes, UnitClassTypes eClass, int iAttack, int iDefense)
{
	if (iAttack == 0 && iDefense == 0)
	{
		return;
	}
	for (size_t i = 0; i < akFoes.size(); ++i)
	{
		if (akFoes[i].iAttack == iAttack && akFoes[i].iDefense == iDefense)
		{
			akFoes[i].aeClasses.push_back(eClass);
			return;
		}
	}
	Foes kFoes;
	kFoes.aeClasses.push_back(eClass);
	kFoes.iAttack = iAttack;
	kFoes.iDefense = iDefense;
	akFoes.push_back(kFoes);
}

void CvGroundHelp::writeFoes(CvWStringBuffer& szBuffer, const std::vector<Foes>& akFoes, const wchar* pcNewline)
{
	int iAllBeasts = 0;
	for (int i = 0; i < GC.getNumUnitClassInfos(); ++i)
	{
		iAllBeasts += isLandBeast((UnitClassTypes) i) ? 1 : 0;
	}
	for (size_t i = 0; i < akFoes.size(); ++i)
	{
		const std::vector<UnitClassTypes>& aeClasses = akFoes[i].aeClasses;
		int iBeasts = 0;
		for (size_t j = 0; j < aeClasses.size(); ++j)
		{
			iBeasts += isLandBeast(aeClasses[j]) ? 1 : 0;
		}
		const bool bAllBeasts = iBeasts > 1 && iBeasts == iAllBeasts;
		CvWString szFoes;
		for (size_t j = 0; j < aeClasses.size(); ++j)
		{
			if (!bAllBeasts || !isLandBeast(aeClasses[j]))
			{
				szFoes += (szFoes.empty() ? L"" : L", ") + CvWString(GC.getUnitClassInfo(aeClasses[j]).getDescription());
			}
		}
		if (bAllBeasts)
		{
			szFoes += (szFoes.empty() ? L"" : L", ") + gDLL->getText("TXT_KEY_MENFOLK_FOES_BEASTS");
		}
		if (akFoes[i].iAttack == akFoes[i].iDefense)
		{
			szBuffer.append(pcNewline);
			szBuffer.append(gDLL->getText("TXT_KEY_UNIT_MOD_VS_TYPE_NO_LINK", akFoes[i].iAttack, szFoes.GetCString()));
			continue;
		}
		if (akFoes[i].iAttack != 0)
		{
			szBuffer.append(pcNewline);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FOES_ATTACK", akFoes[i].iAttack, szFoes.GetCString()));
		}
		if (akFoes[i].iDefense != 0)
		{
			szBuffer.append(pcNewline);
			szBuffer.append(gDLL->getText("TXT_KEY_MENFOLK_FOES_DEFENSE", akFoes[i].iDefense, szFoes.GetCString()));
		}
	}
}

void CvGroundHelp::appendFoes(CvWStringBuffer& szBuffer, const CvUnit& kUnit)
{
	std::vector<Foes> akFoes;
	for (int i = 0; i < GC.getNumUnitClassInfos(); ++i)
	{
		addFoe(akFoes, (UnitClassTypes) i, kUnit.unitClassAttackModifier((UnitClassTypes) i), kUnit.unitClassDefenseModifier((UnitClassTypes) i));
	}
	writeFoes(szBuffer, akFoes, NEWLINE);
}

void CvGroundHelp::appendFoes(CvWStringBuffer& szBuffer, const CvPromotionInfo& kPromotion, const wchar* pcNewline)
{
	std::vector<Foes> akFoes;
	for (int i = 0; i < GC.getNumUnitClassInfos(); ++i)
	{
		addFoe(akFoes, (UnitClassTypes) i, kPromotion.getUnitClassAttackModifier(i), kPromotion.getUnitClassDefenseModifier(i));
	}
	writeFoes(szBuffer, akFoes, pcNewline);
}
