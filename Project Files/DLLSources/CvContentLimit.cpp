#include "CvGameCoreDLL.h"
#include "CvContentLimit.h"
#include "CvCrashLog.h"
#include "CvInitCore.h"
#include "CvContentLimitData.h"
#include "CvContentSwapData.h"

bool CvContentLimit::ms_bActive = false;
int CvContentLimit::ms_iSwaps = 0;
bool CvContentLimit::ms_abYield[NUM_YIELD_TYPES];

namespace
{
	// the infos as they are in the XML
	bool s_bSaved = false;
	std::vector<bool> s_abUnit;
	std::vector<bool> s_abBonus;
	std::vector<bool> s_abImprovement;
	std::vector<bool> s_abEventTrigger;
	std::vector<bool> s_abCargo;
	std::vector<std::vector<int> > s_aaiBuildingCost;
	std::vector<std::vector<int> > s_aaiUnitCost;
	std::vector<std::vector<int> > s_aaiConsumed;
	std::vector<std::vector<int> > s_aaiProduced;
	std::vector<std::vector<int> > s_aaiEquipment; // yield, amount, yield, amount...
	std::vector<std::vector<int> > s_aBuildingDemand;
	std::vector<std::vector<int> > s_aUnitDemand;
	std::vector<std::vector<int> > s_aProfessionDemand;
	std::vector<std::vector<int> > s_aaiCivBuilding;
	std::vector<std::vector<int> > s_aaiCivUnit;
	std::vector<std::vector<bool> > s_aabCivProfession;
	std::vector<int> s_aiUpgrade;
	std::vector<CvYieldInfo::YieldPriceTable> s_aBladesPrices;
	std::vector<CvWString> s_aszBladesNames;
	std::vector<CvYieldInfo::YieldPriceTable> s_aPotteryPrices;
	int s_iPotteryNativePrice = 0;

	template <int N>
	bool isListed(const char* const (&aszList)[N], const char* szType)
	{
		if (szType != NULL)
		{
			for (int i = 0; i < N; ++i)
			{
				if (strcmp(aszList[i], szType) == 0)
				{
					return true;
				}
			}
		}
		return false;
	}

	bool isInSwap(const char* const* pszNames, const char* szType)
	{
		for (; *pszNames != NULL; ++pszNames)
		{
			if (strcmp(*pszNames, szType) == 0)
			{
				return true;
			}
		}
		return false;
	}

	// a quest about bringing one of the goods of an exchange
	bool isQuestInSwap(const char* const* pszNames, const char* szTrigger)
	{
		const char* szQuest = strstr(szTrigger, "_TRADE_QUEST_");
		if (szQuest == NULL)
		{
			return false;
		}
		for (; *pszNames != NULL; ++pszNames)
		{
			if (strncmp(*pszNames, "YIELD_", 6) == 0)
			{
				const CvString szName = CvString("_TRADE_QUEST_") + (*pszNames + 6);
				if (strcmp(szQuest, (szName + "_START").c_str()) == 0 || strcmp(szQuest, (szName + "_DONE").c_str()) == 0)
				{
					return true;
				}
			}
		}
		return false;
	}

	// bListed: whether it exists without exchanges
	bool isExisting(const char* szType, bool bListed, int iSwaps)
	{
		if (szType == NULL)
		{
			return bListed;
		}
		bool bExisting = bListed;
		for (int i = 0; i < NUM_CONTENT_SWAPS; ++i)
		{
			if (iSwaps & (1 << i))
			{
				if (isInSwap(CONTENT_SWAPS[i].aszIn, szType) || isQuestInSwap(CONTENT_SWAPS[i].aszIn, szType))
				{
					return true; // (the oil trader comes with two of them)
				}
				if (isInSwap(CONTENT_SWAPS[i].aszOut, szType) || isQuestInSwap(CONTENT_SWAPS[i].aszOut, szType))
				{
					bExisting = false;
				}
			}
		}
		return bExisting;
	}

	// a building one of the victories asks for: without it nobody could win that way
	bool isVictoryBuilding(const CvBuildingInfo& kBuilding)
	{
		const BuildingClassTypes eBuildingClass = (BuildingClassTypes)kBuilding.getBuildingClassType();
		if (eBuildingClass == NO_BUILDINGCLASS)
		{
			return false;
		}
		for (int i = 0; i < GC.getNumVictoryInfos(); ++i)
		{
			if (GC.getBuildingClassInfo(eBuildingClass).getVictoryThreshold(i) > 0)
			{
				return true;
			}
		}
		return false;
	}

	// goods which do not exist are not needed for it, there is more to build instead
	void setExistingCosts(int* aiCost)
	{
		for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
		{
			if (eYield != YIELD_HAMMERS && aiCost[eYield] > 0 && !CvContentLimit::isYieldAllowed(eYield))
			{
				aiCost[YIELD_HAMMERS] += 2 * aiCost[eYield];
				aiCost[eYield] = 0;
			}
		}
	}

	const char* getCostType(const char* szBuilding)
	{
		for (int i = 0; i < sizeof(CONTENT_SWAP_COSTS) / sizeof(CONTENT_SWAP_COSTS[0]); ++i)
		{
			if (strcmp(CONTENT_SWAP_COSTS[i][0], szBuilding) == 0)
			{
				return CONTENT_SWAP_COSTS[i][1];
			}
		}
		return szBuilding;
	}

	std::vector<int> getDemand(const InfoArray<YieldTypes, int>& kDemand)
	{
		EnumMap<YieldTypes, int> em;
		kDemand.addTo(em);
		std::vector<int> aiDemand;
		for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
		{
			aiDemand.push_back(em.get(eYield));
		}
		return aiDemand;
	}

	// yields which do not exist are not asked for
	void setDemand(InfoArray<YieldTypes, int>& kDemand, const std::vector<int>& aiDemand)
	{
		EnumMap<YieldTypes, int> em;
		for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
		{
			if (CvContentLimit::isYieldAllowed(eYield))
			{
				em.set(eYield, aiDemand[eYield]);
			}
		}
		// pottery in place of beer: who asked for the one asks for the other
		if (CvContentLimit::isYieldAllowed(YIELD_POTTERY) && !CvContentLimit::isYieldAllowed(YIELD_BEER))
		{
			em.set(YIELD_POTTERY, std::max(aiDemand[YIELD_POTTERY], aiDemand[YIELD_BEER]));
		}
		kDemand.assignFrom(em);
	}
}

bool CvContentLimit::isUnitAllowed(UnitTypes eUnit)
{
	return !ms_bActive || eUnit < 0 || eUnit >= (int)s_abUnit.size() || s_abUnit[eUnit];
}

bool CvContentLimit::isBonusAllowed(BonusTypes eBonus)
{
	return !ms_bActive || eBonus < 0 || eBonus >= (int)s_abBonus.size() || s_abBonus[eBonus];
}

bool CvContentLimit::isImprovementAllowed(ImprovementTypes eImprovement)
{
	return !ms_bActive || eImprovement < 0 || eImprovement >= (int)s_abImprovement.size() || s_abImprovement[eImprovement];
}

bool CvContentLimit::isEventTriggerAllowed(EventTriggerTypes eTrigger)
{
	return !ms_bActive || eTrigger < 0 || eTrigger >= (int)s_abEventTrigger.size() || s_abEventTrigger[eTrigger];
}

int CvContentLimit::chooseSwaps(unsigned int uiSeed)
{
	if (!GC.getInitCore().getOption(GAMEOPTION_PTSD24_CONTENT) || !GC.getInitCore().getOption(GAMEOPTION_RANDOM_GOODS))
	{
		return 0;
	}
	CvRandom kRandom;
	kRandom.init(uiSeed);

	std::vector<int> aiGroups;
	for (int i = 0; i < NUM_CONTENT_SWAP_GROUPS; ++i)
	{
		aiGroups.push_back(i);
	}
	int iSwaps = 0;
	for (int iLeft = 2 + kRandom.get(4); iLeft > 0; --iLeft) // 2 to 5
	{
		const int iPlace = kRandom.get((unsigned short)aiGroups.size());
		std::vector<int> aiSwaps;
		for (int i = 0; i < NUM_CONTENT_SWAPS; ++i)
		{
			if (CONTENT_SWAPS[i].iGroup == aiGroups[iPlace])
			{
				aiSwaps.push_back(i);
			}
		}
		iSwaps |= 1 << aiSwaps[kRandom.get((unsigned short)aiSwaps.size())];
		aiGroups.erase(aiGroups.begin() + iPlace);
	}
	return iSwaps;
}

void CvContentLimit::update(int iSwaps)
{
	CvCrashLog::install();

	const bool bLimit = GC.getInitCore().getOption(GAMEOPTION_PTSD24_CONTENT);
	if (bLimit == ms_bActive && (!bLimit || iSwaps == ms_iSwaps))
	{
		return;
	}
	if (ms_bActive)
	{
		ms_bActive = false;
		restore();
	}
	if (bLimit)
	{
		save();
		ms_iSwaps = iSwaps;
		updateLists();
		ms_bActive = true;
		apply();
	}
	updateDomesticDemand();
}

void CvContentLimit::save()
{
	if (s_bSaved)
	{
		return;
	}
	s_bSaved = true;
	saveBlades();

	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		s_abCargo.push_back(GC.getYieldInfo(eYield).m_bCargo);
	}
	for (int i = 0; i < GC.getNumImprovementInfos(); ++i)
	{
		s_aiUpgrade.push_back(GC.getImprovementInfo((ImprovementTypes)i).m_iImprovementUpgrade);
	}
	for (int i = 0; i < GC.getNumBuildingInfos(); ++i)
	{
		const CvBuildingInfo& kBuilding = GC.getBuildingInfo((BuildingTypes)i);
		s_aBuildingDemand.push_back(getDemand(kBuilding.m_info_YieldDemands));
		std::vector<int> aiCost;
		if (kBuilding.m_aiYieldCost != NULL)
		{
			aiCost.assign(kBuilding.m_aiYieldCost, kBuilding.m_aiYieldCost + NUM_YIELD_TYPES);
		}
		s_aaiBuildingCost.push_back(aiCost);
	}
	for (int i = 0; i < GC.getNumUnitInfos(); ++i)
	{
		const CvUnitInfo& kUnit = GC.getUnitInfo((UnitTypes)i);
		s_aUnitDemand.push_back(getDemand(kUnit.m_info_YieldDemands));
		std::vector<int> aiCost;
		if (kUnit.m_aiYieldCost != NULL)
		{
			aiCost.assign(kUnit.m_aiYieldCost, kUnit.m_aiYieldCost + NUM_YIELD_TYPES);
		}
		s_aaiUnitCost.push_back(aiCost);
	}
	for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
	{
		const CvProfessionInfo& kProfession = GC.getProfessionInfo((ProfessionTypes)i);
		s_aProfessionDemand.push_back(getDemand(kProfession.m_info_YieldDemands));
		s_aaiConsumed.push_back(kProfession.m_aiYieldsConsumed);
		s_aaiProduced.push_back(kProfession.m_aiYieldsProduced);
		std::vector<int> aiEquipment;
		for (uint j = 0; j < kProfession.m_aYieldEquipments.size(); ++j)
		{
			aiEquipment.push_back(kProfession.m_aYieldEquipments[j].iYieldType);
			aiEquipment.push_back(kProfession.m_aYieldEquipments[j].iYieldAmount);
		}
		s_aaiEquipment.push_back(aiEquipment);
	}
	for (int i = 0; i < GC.getNumCivilizationInfos(); ++i)
	{
		const CvCivilizationInfo& kCiv = GC.getCivilizationInfo((CivilizationTypes)i);
		std::vector<int> aiBuilding;
		std::vector<int> aiUnit;
		std::vector<bool> abProfession;
		if (kCiv.m_aiCivilizationBuildings != NULL)
		{
			aiBuilding.assign(kCiv.m_aiCivilizationBuildings, kCiv.m_aiCivilizationBuildings + GC.getNumBuildingClassInfos());
		}
		if (kCiv.m_aiCivilizationUnits != NULL)
		{
			aiUnit.assign(kCiv.m_aiCivilizationUnits, kCiv.m_aiCivilizationUnits + GC.getNumUnitClassInfos());
		}
		if (kCiv.m_abValidProfessions != NULL)
		{
			abProfession.assign(kCiv.m_abValidProfessions, kCiv.m_abValidProfessions + GC.getNumProfessionInfos());
		}
		s_aaiCivBuilding.push_back(aiBuilding);
		s_aaiCivUnit.push_back(aiUnit);
		s_aabCivProfession.push_back(abProfession);
	}
}

// what exists in this game
void CvContentLimit::updateLists()
{
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		const char* szType = GC.getYieldInfo(eYield).getType();
		ms_abYield[eYield] = isExisting(szType, isListed(PTSD24_YIELDS, szType), ms_iSwaps);
	}
	s_abUnit.clear();
	for (int i = 0; i < GC.getNumUnitInfos(); ++i)
	{
		const char* szType = GC.getUnitInfo((UnitTypes)i).getType();
		s_abUnit.push_back(isExisting(szType, isListed(PTSD24_UNITS, szType), ms_iSwaps));
	}
	// the goods themselves on board of a ship
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		const int iUnitClass = GC.getYieldInfo(eYield).getUnitClass();
		if (ms_abYield[eYield] && iUnitClass >= 0)
		{
			const int iUnit = GC.getUnitClassInfo((UnitClassTypes)iUnitClass).getDefaultUnitIndex();
			if (iUnit >= 0)
			{
				s_abUnit[iUnit] = true;
			}
		}
	}
	s_abBonus.clear();
	for (int i = 0; i < GC.getNumBonusInfos(); ++i)
	{
		const char* szType = GC.getBonusInfo((BonusTypes)i).getType();
		s_abBonus.push_back(isExisting(szType, isListed(PTSD24_BONUSES, szType), ms_iSwaps));
	}
	s_abImprovement.clear();
	for (int i = 0; i < GC.getNumImprovementInfos(); ++i)
	{
		const char* szType = GC.getImprovementInfo((ImprovementTypes)i).getType();
		s_abImprovement.push_back(isExisting(szType, isListed(PTSD24_IMPROVEMENTS, szType), ms_iSwaps));
	}
	s_abEventTrigger.clear();
	for (int i = 0; i < GC.getNumEventTriggerInfos(); ++i)
	{
		const char* szType = GC.getEventTriggerInfo((EventTriggerTypes)i).getType();
		s_abEventTrigger.push_back(isExisting(szType, !isListed(OFF_EVENT_TRIGGERS, szType), ms_iSwaps));
	}
}

void CvContentLimit::apply()
{
	setBlades(true);
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		if (!ms_abYield[eYield])
		{
			GC.getYieldInfo(eYield).m_bCargo = false; // no storage, trade, or icon
		}
	}
	for (int i = 0; i < GC.getNumImprovementInfos(); ++i)
	{
		CvImprovementInfo& kImprovement = GC.getImprovementInfo((ImprovementTypes)i);
		if (kImprovement.m_iImprovementUpgrade >= 0 && !s_abImprovement[kImprovement.m_iImprovementUpgrade])
		{
			kImprovement.m_iImprovementUpgrade = NO_IMPROVEMENT;
		}
	}

	std::vector<bool> abBuilding;
	for (int i = 0; i < GC.getNumBuildingInfos(); ++i)
	{
		CvBuildingInfo& kBuilding = GC.getBuildingInfo((BuildingTypes)i);
		abBuilding.push_back(isExisting(kBuilding.getType(), isListed(PTSD24_BUILDINGS, kBuilding.getType()), ms_iSwaps));
		if (!abBuilding[i] && isVictoryBuilding(kBuilding))
		{
			abBuilding[i] = true;
			if (kBuilding.m_aiYieldCost != NULL)
			{
				setExistingCosts(kBuilding.m_aiYieldCost);
			}
		}
		setDemand(kBuilding.m_info_YieldDemands, s_aBuildingDemand[i]);
		if (abBuilding[i] && kBuilding.m_aiYieldCost != NULL)
		{
			for (int j = 0; j < sizeof(PTSD24_BUILDING_COSTS) / sizeof(PTSD24_BUILDING_COSTS[0]); ++j)
			{
				if (strcmp(PTSD24_BUILDING_COSTS[j].szType, getCostType(kBuilding.getType())) == 0)
				{
					kBuilding.m_aiYieldCost[PTSD24_BUILDING_COSTS[j].eYield] = PTSD24_BUILDING_COSTS[j].iCost;
				}
			}
		}
	}

	const std::vector<bool>& abUnit = s_abUnit;
	for (int i = 0; i < GC.getNumUnitInfos(); ++i)
	{
		CvUnitInfo& kUnit = GC.getUnitInfo((UnitTypes)i);
		setDemand(kUnit.m_info_YieldDemands, s_aUnitDemand[i]);
		if (abUnit[i] && kUnit.m_aiYieldCost != NULL)
		{
			for (int j = 0; j < sizeof(PTSD24_UNIT_COSTS) / sizeof(PTSD24_UNIT_COSTS[0]); ++j)
			{
				if (strcmp(PTSD24_UNIT_COSTS[j].szType, kUnit.getType()) == 0)
				{
					kUnit.m_aiYieldCost[PTSD24_UNIT_COSTS[j].eYield] = PTSD24_UNIT_COSTS[j].iCost;
				}
			}
		}
	}

	std::vector<bool> abProfession;
	for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
	{
		CvProfessionInfo& kProfession = GC.getProfessionInfo((ProfessionTypes)i);
		abProfession.push_back(isExisting(kProfession.getType(), isListed(PTSD24_PROFESSIONS, kProfession.getType()), ms_iSwaps));
		setDemand(kProfession.m_info_YieldDemands, s_aProfessionDemand[i]);
		for (int j = 0; j < sizeof(PTSD24_RECIPES) / sizeof(PTSD24_RECIPES[0]); ++j)
		{
			const ContentRecipe& kRecipe = PTSD24_RECIPES[j];
			if (strcmp(kRecipe.szProfession, kProfession.getType()) == 0)
			{
				if (strcmp(kProfession.getType(), "PROFESSION_PEMMICAN_MAKER") == 0 && ms_abYield[YIELD_BAKERY_GOODS])
				{
					continue; // provisions exist: his own recipe
				}
				kProfession.m_aiYieldsConsumed.clear();
				kProfession.m_aiYieldsProduced.clear();
				for (int k = 0; k < 4; ++k)
				{
					if (kRecipe.aeConsumed[k] != NO_YIELD)
					{
						kProfession.m_aiYieldsConsumed.push_back(kRecipe.aeConsumed[k]);
					}
					if (kRecipe.aeProduced[k] != NO_YIELD)
					{
						kProfession.m_aiYieldsProduced.push_back(kRecipe.aeProduced[k]);
					}
				}
				// "none" is an entry of its own in the XML lists too, they are never empty
				if (kProfession.m_aiYieldsConsumed.empty())
				{
					kProfession.m_aiYieldsConsumed.push_back(NO_YIELD);
				}
				if (kProfession.m_aiYieldsProduced.empty())
				{
					kProfession.m_aiYieldsProduced.push_back(NO_YIELD);
				}
			}
		}
		for (int j = 0; j < sizeof(PTSD24_EQUIPMENT) / sizeof(PTSD24_EQUIPMENT[0]); ++j)
		{
			const ContentEquipment& kEquipment = PTSD24_EQUIPMENT[j];
			if (strcmp(kEquipment.szProfession, kProfession.getType()) == 0)
			{
				kProfession.m_aYieldEquipments.clear();
				for (int k = 0; k < 4 && kEquipment.aeYield[k] != NO_YIELD; ++k)
				{
					CvProfessionInfo::YieldEquipment kNew;
					kNew.iYieldType = kEquipment.aeYield[k];
					kNew.iYieldAmount = kEquipment.aiAmount[k];
					kProfession.m_aYieldEquipments.push_back(kNew);
				}
			}
		}
	}

	for (int i = 0; i < GC.getNumCivilizationInfos(); ++i)
	{
		CvCivilizationInfo& kCiv = GC.getCivilizationInfo((CivilizationTypes)i);
		// a special building or unit of a nation gives way to the common one of its class, if that is allowed
		for (int j = 0; j < (int)s_aaiCivBuilding[i].size(); ++j)
		{
			const int iBuilding = s_aaiCivBuilding[i][j];
			if (iBuilding >= 0 && !abBuilding[iBuilding])
			{
				const int iDefault = GC.getBuildingClassInfo((BuildingClassTypes)j).getDefaultBuildingIndex();
				kCiv.m_aiCivilizationBuildings[j] = (iDefault >= 0 && abBuilding[iDefault]) ? iDefault : NO_BUILDING;
			}
		}
		for (int j = 0; j < (int)s_aaiCivUnit[i].size(); ++j)
		{
			const int iUnit = s_aaiCivUnit[i][j];
			if (iUnit >= 0 && !abUnit[iUnit])
			{
				const int iDefault = GC.getUnitClassInfo((UnitClassTypes)j).getDefaultUnitIndex();
				kCiv.m_aiCivilizationUnits[j] = (iDefault >= 0 && abUnit[iDefault]) ? iDefault : NO_UNIT;
			}
		}
		for (int j = 0; j < (int)s_aabCivProfession[i].size(); ++j)
		{
			if (!abProfession[j])
			{
				kCiv.m_abValidProfessions[j] = false;
			}
		}
	}
}

void CvContentLimit::restore()
{
	setBlades(false);
	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		GC.getYieldInfo(eYield).m_bCargo = s_abCargo[eYield];
	}
	for (int i = 0; i < GC.getNumImprovementInfos(); ++i)
	{
		GC.getImprovementInfo((ImprovementTypes)i).m_iImprovementUpgrade = s_aiUpgrade[i];
	}
	for (int i = 0; i < GC.getNumBuildingInfos(); ++i)
	{
		CvBuildingInfo& kBuilding = GC.getBuildingInfo((BuildingTypes)i);
		setDemand(kBuilding.m_info_YieldDemands, s_aBuildingDemand[i]);
		std::copy(s_aaiBuildingCost[i].begin(), s_aaiBuildingCost[i].end(), kBuilding.m_aiYieldCost);
	}
	for (int i = 0; i < GC.getNumUnitInfos(); ++i)
	{
		CvUnitInfo& kUnit = GC.getUnitInfo((UnitTypes)i);
		setDemand(kUnit.m_info_YieldDemands, s_aUnitDemand[i]);
		std::copy(s_aaiUnitCost[i].begin(), s_aaiUnitCost[i].end(), kUnit.m_aiYieldCost);
	}
	for (int i = 0; i < GC.getNumProfessionInfos(); ++i)
	{
		CvProfessionInfo& kProfession = GC.getProfessionInfo((ProfessionTypes)i);
		setDemand(kProfession.m_info_YieldDemands, s_aProfessionDemand[i]);
		kProfession.m_aiYieldsConsumed = s_aaiConsumed[i];
		kProfession.m_aiYieldsProduced = s_aaiProduced[i];
		kProfession.m_aYieldEquipments.clear();
		for (uint j = 0; j + 1 < s_aaiEquipment[i].size(); j += 2)
		{
			CvProfessionInfo::YieldEquipment kOld;
			kOld.iYieldType = s_aaiEquipment[i][j];
			kOld.iYieldAmount = s_aaiEquipment[i][j + 1];
			kProfession.m_aYieldEquipments.push_back(kOld);
		}
	}
	for (int i = 0; i < GC.getNumCivilizationInfos(); ++i)
	{
		CvCivilizationInfo& kCiv = GC.getCivilizationInfo((CivilizationTypes)i);
		std::copy(s_aaiCivBuilding[i].begin(), s_aaiCivBuilding[i].end(), kCiv.m_aiCivilizationBuildings);
		std::copy(s_aaiCivUnit[i].begin(), s_aaiCivUnit[i].end(), kCiv.m_aiCivilizationUnits);
		for (int j = 0; j < (int)s_aabCivProfession[i].size(); ++j)
		{
			kCiv.m_abValidProfessions[j] = s_aabCivProfession[i][j];
		}
	}
}

// the blades as cargo on board of a ship
static CvUnitInfo& getBladesUnit()
{
	return GC.getUnitInfo((UnitTypes)GC.getUnitClassInfo((UnitClassTypes)GC.getYieldInfo(YIELD_BLADES).getUnitClass()).getDefaultUnitIndex());
}

void CvContentLimit::setNames(CvInfoBase& kInfo, const CvWString& szDescription, const CvWString& szStrategy)
{
	kInfo.m_szTextKey = szDescription;
	kInfo.m_szStrategyKey = szStrategy;
	kInfo.m_aCachedDescriptions.clear();
	kInfo.m_szCachedText.clear();
	kInfo.m_szCachedStrategy.clear();
}

void CvContentLimit::saveBlades()
{
	for (TradeLocationTypes eLocation = FIRST_TRADELOCATION; eLocation < NUM_TRADELOCATION_TYPES; ++eLocation)
	{
		s_aBladesPrices.push_back(GC.getYieldInfo(YIELD_BLADES).price(eLocation));
		s_aPotteryPrices.push_back(GC.getYieldInfo(YIELD_POTTERY).price(eLocation));
	}
	s_iPotteryNativePrice = GC.getYieldInfo(YIELD_POTTERY).m_iNativeBuyPrice;
	const CvInfoBase* apInfos[] = { &GC.getYieldInfo(YIELD_BLADES), &getBladesUnit(), &GC.getProfessionInfo(PROFESSION_BLADESMITH) };
	for (int i = 0; i < 3; ++i)
	{
		s_aszBladesNames.push_back(apInfos[i]->m_szTextKey);
		s_aszBladesNames.push_back(apInfos[i]->m_szStrategyKey);
	}
}

// Without this option the blades are called iron, of which the tools are made. With it they are arms made of ore, with the name and the prices of
// WTP Resettled
void CvContentLimit::setBlades(bool bBlades)
{
	CvYieldInfo& kYield = GC.getYieldInfo(YIELD_BLADES);
	for (TradeLocationTypes eLocation = FIRST_TRADELOCATION; eLocation < NUM_TRADELOCATION_TYPES; ++eLocation)
	{
		CvYieldInfo::YieldPriceTable kPrice = s_aBladesPrices[eLocation];
		if (bBlades)
		{
			const bool bEurope = eLocation == TRADE_LOCATION_EUROPE;
			kPrice.buyLow = bEurope ? 3 : 7;
			kPrice.buyHigh = bEurope ? 7 : 8;
			kPrice.buyLowInit = bEurope ? 6 : 7;
			kPrice.buyHighInit = bEurope ? 7 : 8;
		}
		kYield.m_prices[eLocation] = kPrice;

		// the pottery too has the prices of WTP Resettled
		kPrice = s_aPotteryPrices[eLocation];
		if (bBlades)
		{
			const bool bEurope = eLocation == TRADE_LOCATION_EUROPE;
			kPrice.buyLow = bEurope ? 6 : 14;
			kPrice.buyHigh = bEurope ? 14 : 15;
			kPrice.buyLowInit = bEurope ? 13 : 14;
			kPrice.buyHighInit = bEurope ? 14 : 15;
			kPrice.sellPriceDifference = 2;
		}
		GC.getYieldInfo(YIELD_POTTERY).m_prices[eLocation] = kPrice;
	}
	GC.getYieldInfo(YIELD_POTTERY).m_iNativeBuyPrice = bBlades ? 10 : s_iPotteryNativePrice;
	CvInfoBase* apInfos[] = { &kYield, &getBladesUnit(), &GC.getProfessionInfo(PROFESSION_BLADESMITH) };
	const wchar* const aszNames[] = { L"TXT_KEY_CONTENT56_BLADES", L"TXT_KEY_CONTENT56_BLADES", L"TXT_KEY_CONTENT56_BLADESMITH" };
	for (int i = 0; i < 3; ++i)
	{
		CvWString szStrategy = s_aszBladesNames[2 * i + 1];
		if (bBlades && i == 2)
		{
			szStrategy = L"TXT_KEY_CONTENT56_BLADESMITH_STRATEGY";
		}
		setNames(*apInfos[i], bBlades ? CvWString(aszNames[i]) : s_aszBladesNames[2 * i], szStrategy);
	}
}

// the list of the goods anybody asks for, as in CvGlobals::postXMLLoad
void CvContentLimit::updateDomesticDemand()
{
	EnumMap<YieldTypes, int> aYields;
	for (BuildingTypes eBuilding = FIRST_BUILDING; eBuilding < NUM_BUILDING_TYPES; ++eBuilding)
	{
		GC.getBuildingInfo(eBuilding).getYieldDemands().addTo(aYields);
	}
	for (UnitTypes eUnit = FIRST_UNIT; eUnit < NUM_UNIT_TYPES; ++eUnit)
	{
		GC.getUnitInfo(eUnit).getYieldDemands().addTo(aYields);
	}
	for (ProfessionTypes eProfession = FIRST_PROFESSION; eProfession < NUM_PROFESSION_TYPES; ++eProfession)
	{
		GC.getProfessionInfo(eProfession).getYieldDemands().addTo(aYields);
	}
	GC.m_iaDomesticDemandYieldTypes.assignFrom(aYields);
}
