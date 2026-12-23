#include "CvGameCoreDLL.h"
#include "CvContentLimit.h"
#include "CvCrashLog.h"
#include "CvInitCore.h"
#include "CvContentLimitData.h"

bool CvContentLimit::ms_bActive = false;
bool CvContentLimit::ms_abYield[NUM_YIELD_TYPES];

namespace
{
	// the infos as they are in the XML
	bool s_bSaved = false;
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
		kDemand.assignFrom(em);
	}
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

void CvContentLimit::update()
{
	CvCrashLog::install();

	const bool bLimit = GC.getInitCore().getOption(GAMEOPTION_PTSD24_CONTENT);
	if (bLimit == ms_bActive)
	{
		return;
	}
	if (bLimit)
	{
		save();
		ms_bActive = true;
		apply();
	}
	else
	{
		ms_bActive = false;
		restore();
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

	for (YieldTypes eYield = FIRST_YIELD; eYield < NUM_YIELD_TYPES; ++eYield)
	{
		s_abCargo.push_back(GC.getYieldInfo(eYield).m_bCargo);
		ms_abYield[eYield] = isListed(PTSD24_YIELDS, GC.getYieldInfo(eYield).getType());
	}
	for (int i = 0; i < GC.getNumBonusInfos(); ++i)
	{
		s_abBonus.push_back(isListed(PTSD24_BONUSES, GC.getBonusInfo((BonusTypes)i).getType()));
	}
	for (int i = 0; i < GC.getNumImprovementInfos(); ++i)
	{
		const CvImprovementInfo& kImprovement = GC.getImprovementInfo((ImprovementTypes)i);
		s_abImprovement.push_back(isListed(PTSD24_IMPROVEMENTS, kImprovement.getType()));
		s_aiUpgrade.push_back(kImprovement.m_iImprovementUpgrade);
	}
	for (int i = 0; i < GC.getNumEventTriggerInfos(); ++i)
	{
		s_abEventTrigger.push_back(!isListed(OFF_EVENT_TRIGGERS, GC.getEventTriggerInfo((EventTriggerTypes)i).getType()));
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

void CvContentLimit::apply()
{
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
		abBuilding.push_back(isListed(PTSD24_BUILDINGS, kBuilding.getType()));
		setDemand(kBuilding.m_info_YieldDemands, s_aBuildingDemand[i]);
		if (abBuilding[i] && kBuilding.m_aiYieldCost != NULL)
		{
			for (int j = 0; j < sizeof(PTSD24_BUILDING_COSTS) / sizeof(PTSD24_BUILDING_COSTS[0]); ++j)
			{
				if (strcmp(PTSD24_BUILDING_COSTS[j].szType, kBuilding.getType()) == 0)
				{
					kBuilding.m_aiYieldCost[PTSD24_BUILDING_COSTS[j].eYield] = PTSD24_BUILDING_COSTS[j].iCost;
				}
			}
		}
	}

	std::vector<bool> abUnit;
	for (int i = 0; i < GC.getNumUnitInfos(); ++i)
	{
		CvUnitInfo& kUnit = GC.getUnitInfo((UnitTypes)i);
		abUnit.push_back(isListed(PTSD24_UNITS, kUnit.getType()));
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
		abProfession.push_back(isListed(PTSD24_PROFESSIONS, kProfession.getType()));
		setDemand(kProfession.m_info_YieldDemands, s_aProfessionDemand[i]);
		for (int j = 0; j < sizeof(PTSD24_RECIPES) / sizeof(PTSD24_RECIPES[0]); ++j)
		{
			const ContentRecipe& kRecipe = PTSD24_RECIPES[j];
			if (strcmp(kRecipe.szProfession, kProfession.getType()) == 0)
			{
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
