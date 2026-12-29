#include "CvGameCoreDLL.h"
#include "CvMorale.h" // Menfolk
#include "CvFieldMap.h" // Menfolk
#include "CvHeritage.h" // Menfolk

#include "CvSavegame.h"

// set the default values
const UnitTypes defaultUnitType = NO_UNIT;
const DirectionTypes defaultFacingDirection = DIRECTION_SOUTH;
const int defaultID = 0;
const int defaultGroupID = FFreeList::INVALID_INDEX;
const int defaultHotKeyNumber = -1;
const int defaultX = INVALID_PLOT_COORD;
const int defaultY = INVALID_PLOT_COORD;
const int defaultLastMoveTurn = 0;
const int defaultGameTurnCreated = 0;
const int defaultDamage = 0;
const int defaultHealCost = 0; // Ramstormp, PTSD, Healing cost - start
const int defaultMoves = 0;
const int defaultExperience = 0;
const int defaultLevel = 1;
const int defaultCargo = 0;
const int defaultAttackPlotX = INVALID_PLOT_COORD;
const int defaultAttackPlotY = INVALID_PLOT_COORD;
const int defaultCombatTimer = 0;
const int defaultCombatDamage = 0;
const int defaultFortifyTurns = 0;

const int defaultExtraVisibilityRange = 0;

const int defaultImmobileTimer = 0;
const int defaultYieldStored = 0;
const int defaultExtraWorkRate = 0;
const int defaultCabinPassengers = 0; // Ramstormp, PTSD, Goods and slaves go to the hold
const int defaultUnitTravelTimer = 0;
const int defaultBadCityDefenderCount = 0;
const int defaultPostCombatPlotIndex = -1;
const int defaultLbDrounds = 0;
const int defaultLbDroundsBefore = 0;
const int defaultLbDFreeReadyTurn = 0;
const int defaultAmountForNativeTrade = 0;
const int defaultMoneyToBuyLand = 0;

const bool defaultMadeAttack = false;
const bool defaultPromotionReady = false;
const bool defaultDeathDelay = false;
const bool defaultCombatFocus = false;
const bool defaultColonistLocked = false;
const bool defaultGatheringResource = false;
const bool defaultIgnoreDanger = false;
const bool defaultAllowDangerousPath = false;
const bool defaultBarbarian = false;
const bool defaultAllowDirectPath = false;

const ProfessionTypes defaultProfession = NO_PROFESSION;
const ProfessionTypes defaultLastProfession = NO_PROFESSION;
const ProfessionTypes defaultLastProfessionBefore = NO_PROFESSION;
const PlayerTypes defaultPlayerToBuyLand = NO_PLAYER;
const YieldTypes defaultYieldForNativeTrade = NO_YIELD;
const UnitTravelStates defaultUnitTravelState = NO_UNIT_TRAVEL_STATE;
const PlayerTypes defaultOwner = NO_PLAYER;
const PlayerTypes defaultCapturingPlayer = NO_PLAYER;
const UnitTypes defaultLeaderUnitType =  NO_UNIT;
const bool defaultLeaderInitialBonusGranted = false;
const int defaultLeaderReadyTurn = 0;
const CvWString defaultAttachedLeaderName;
const int defaultAttachedLeaderExperience = 0;
const int defaultAttachedLeaderLevel = 1;
const bool defaultAttachedLeaderInitialBonusGranted = false;


// add to the end for backward savegame compatibility
enum SavegameVariableTypes
{
	UnitSave_END,
	UnitSave_Direction,
	UnitSave_UnitType,
	UnitSave_ID,
	UnitSave_GroupID,
	UnitSave_HotKeyNumber,
	UnitSave_Coordinates,
	UnitSave_LastMoveTurn,
	UnitSave_GameTurnCreated,
	UnitSave_Damage,
	UnitSave_Moves,
	UnitSave_Experience,
	UnitSave_Level,
	UnitSave_Cargo,
	UnitSave_AttackPlotX,
	UnitSave_AttackPlotY,
	UnitSave_CombatTimer,
	UnitSave_CombatDamage,
	UnitSave_FortifyTurns,

	UnitSave_ExtraVisibilityRange,

	UnitSave_ImmobileTimer,
	UnitSave_YieldStored,
	UnitSave_CabinPassengers, // Ramstormp, PTSD, Goods and slaves go to the hold 
	UnitSave_UnitTravelTimer,
	UnitSave_PostCombatPlotIndex,
	UnitSave_LbDrounds,
	UnitSave_AmountForNativeTrade,
	UnitSave_MoneyToBuyLand,

	UnitSave_MadeAttack,
	UnitSave_PromotionReady,
	UnitSave_DeathDelay,
	UnitSave_CombatFocus,
	UnitSave_ColonistLocked,
	UnitSave_GatheringResource,
	UnitSave_IgnoreDanger,

	UnitSave_Barbarian,

	UnitSave_Profession,
	UnitSave_LastProfession,
	UnitSave_PlayerToBuyLand,
	UnitSave_YieldForNativeTrade,
	UnitSave_UnitTravelState,
	UnitSave_Owner,
	UnitSave_CapturingPlayer,
	UnitSave_LeaderUnitType,

	UnitSave_combatUnit,
	UnitSave_transportUnit,
	UnitSave_homeCity,

	UnitSave_Name,
	UnitSave_ScriptData,

	UnitSave_HasRealPromotion,
	UnitSave_FreePromotionCount,

	UnitSave_LbDroundsBefore,
	UnitSave_LastProfessionBefore,

	UnitSave_AllowDangerousPath,
	UnitSave_AllowDirectPath,
	UnitSave_HealCost, // Ramstormp, PTSD, Healing cost - start

	// WTP, Slave Emancipation
	UnitSave_LbDFreeReadyTurn,

	// WTP, Attached Land Leader
	UnitSave_AttachedLeaderName,
	UnitSave_AttachedLeaderExperience,
	UnitSave_AttachedLeaderLevel,
	UnitSave_AttachedLeaderPromotions,

	// WTP, Attached Land Leader - Initial Bonus
	UnitSave_LeaderInitialBonusGranted,
	UnitSave_AttachedLeaderInitialBonusGranted,

	// WTP, Attached Land Leader - Ready Turn
	UnitSave_LeaderReadyTurn,
	UnitSave_LoadedTurn, // Menfolk
	UnitSave_LoadedWeight, // Menfolk
	UnitSave_LoadedBulk, // Menfolk
	UnitSave_Disease, // Menfolk
	UnitSave_DiseaseTurns, // Menfolk
	UnitSave_Tactic, // Menfolk
	UnitSave_TacticPhase, // Menfolk
	UnitSave_HullWear, // Menfolk
	UnitSave_BackPay, // Menfolk
	UnitSave_UnpaidTurns, // Menfolk
	UnitSave_Heritage, // Menfolk
	UnitSave_Ethnicity, // Menfolk
	UnitSave_Character, // Menfolk
	UnitSave_Calling, // Menfolk
	UnitSave_RunawayFrom, // Menfolk
	UnitSave_PorterTribe, // Menfolk
	UnitSave_PorterCity, // Menfolk
	UnitSave_FieldMap, // Menfolk
	UnitSave_Moored, // Menfolk
	UnitSave_Marched, // Menfolk
	UnitSave_Morale, // Menfolk
	UnitSave_Courage, // Menfolk
	UnitSave_Orders, // Menfolk
	UnitSave_Led, // Menfolk

	NUM_SAVE_ENUM_VALUES,
};

const char* getSavedEnumNameUnit(SavegameVariableTypes eType)
{
	switch (eType)
	{
	case UnitSave_END: return "UnitSave_END";
	case UnitSave_Direction: return "UnitSave_Direction";
	case UnitSave_UnitType: return "UnitSave_UnitType";
	case UnitSave_ID: return "UnitSave_ID";
	case UnitSave_GroupID: return "UnitSave_GroupID";
	case UnitSave_HotKeyNumber: return "UnitSave_HotKeyNumber";
	case UnitSave_Coordinates: return "UnitSave_Coordinates";
	case UnitSave_LastMoveTurn: return "UnitSave_LastMoveTurn";
	case UnitSave_GameTurnCreated: return "UnitSave_GameTurnCreated";
	case UnitSave_Damage: return "UnitSave_Damage";
	case UnitSave_HealCost: return "UnitSave_HealCost";
	case UnitSave_Moves: return "UnitSave_Moves";
	case UnitSave_Experience: return "UnitSave_Experience";
	case UnitSave_Level: return "UnitSave_Level";
	case UnitSave_Cargo: return "UnitSave_Cargo";
	case UnitSave_AttackPlotX: return "UnitSave_AttackPlotX";
	case UnitSave_AttackPlotY: return "UnitSave_AttackPlotY";
	case UnitSave_CombatTimer: return "UnitSave_CombatTimer";
	case UnitSave_CombatDamage: return "UnitSave_CombatDamage";
	case UnitSave_FortifyTurns: return "UnitSave_FortifyTurns";

	case UnitSave_ExtraVisibilityRange: return "UnitSave_ExtraVisibilityRange";

	case UnitSave_ImmobileTimer: return "UnitSave_ImmobileTimer";
	case UnitSave_YieldStored: return "UnitSave_YieldStored";
	case UnitSave_Disease: return "UnitSave_Disease"; // Menfolk
	case UnitSave_DiseaseTurns: return "UnitSave_DiseaseTurns"; // Menfolk
	case UnitSave_Tactic: return "UnitSave_Tactic"; // Menfolk
	case UnitSave_HullWear: return "UnitSave_HullWear"; // Menfolk
	case UnitSave_Character: return "UnitSave_Character"; // Menfolk
	case UnitSave_Calling: return "UnitSave_Calling"; // Menfolk
	case UnitSave_RunawayFrom: return "UnitSave_RunawayFrom"; // Menfolk
	case UnitSave_PorterTribe: return "UnitSave_PorterTribe"; // Menfolk
	case UnitSave_PorterCity: return "UnitSave_PorterCity"; // Menfolk
	case UnitSave_Heritage: return "UnitSave_Heritage"; // Menfolk
	case UnitSave_Ethnicity: return "UnitSave_Ethnicity"; // Menfolk
	case UnitSave_BackPay: return "UnitSave_BackPay"; // Menfolk
	case UnitSave_FieldMap: return "UnitSave_FieldMap"; // Menfolk
	case UnitSave_UnpaidTurns: return "UnitSave_UnpaidTurns"; // Menfolk
	case UnitSave_TacticPhase: return "UnitSave_TacticPhase"; // Menfolk
	case UnitSave_Moored: return "UnitSave_Moored"; // Menfolk
	case UnitSave_Marched: return "UnitSave_Marched"; // Menfolk
	case UnitSave_Morale: return "UnitSave_Morale"; // Menfolk
	case UnitSave_Courage: return "UnitSave_Courage"; // Menfolk
	case UnitSave_Orders: return "UnitSave_Orders"; // Menfolk
	case UnitSave_Led: return "UnitSave_Led"; // Menfolk
	case UnitSave_LoadedTurn: return "UnitSave_LoadedTurn"; // Menfolk
	case UnitSave_LoadedWeight: return "UnitSave_LoadedWeight"; // Menfolk
	case UnitSave_LoadedBulk: return "UnitSave_LoadedBulk"; // Menfolk
	case UnitSave_CabinPassengers: return "UnitSave_CabinPassengers"; // Ramstormp, PTSD, Slaves & Goods go to the Hold
	case UnitSave_UnitTravelTimer: return "UnitSave_UnitTravelTimer";
	case UnitSave_PostCombatPlotIndex: return "UnitSave_PostCombatPlotIndex";
	case UnitSave_LbDrounds: return "UnitSave_LbDrounds";
	case UnitSave_LbDroundsBefore: return "UnitSave_LbDroundsBefore";
	case UnitSave_AmountForNativeTrade: return "UnitSave_AmountForNativeTrade";
	case UnitSave_MoneyToBuyLand: return "UnitSave_MoneyToBuyLand";

	case UnitSave_MadeAttack: return "UnitSave_MadeAttack";
	case UnitSave_PromotionReady: return "UnitSave_PromotionReady";
	case UnitSave_DeathDelay: return "UnitSave_DeathDelay";
	case UnitSave_CombatFocus: return "UnitSave_CombatFocus";
	case UnitSave_ColonistLocked: return "UnitSave_ColonistLocked";
	case UnitSave_GatheringResource: return "UnitSave_GatheringResource";
	case UnitSave_IgnoreDanger: return "UnitSave_IgnoreDanger";
	case UnitSave_Barbarian: return "UnitSave_Barbarian";

	case UnitSave_Profession: return "UnitSave_Profession";
	case UnitSave_LastProfession: return "UnitSave_LastProfession";
	case UnitSave_LastProfessionBefore: return "UnitSave_LastProfessionBefore";
	case UnitSave_PlayerToBuyLand: return "UnitSave_PlayerToBuyLand";
	case UnitSave_YieldForNativeTrade: return "UnitSave_YieldForNativeTrade";
	case UnitSave_UnitTravelState: return "UnitSave_UnitTravelState";
	case UnitSave_Owner: return "UnitSave_Owner";
	case UnitSave_CapturingPlayer: return "UnitSave_CapturingPlayer";
	case UnitSave_LeaderUnitType: return "UnitSave_LeaderUnitType";

	case UnitSave_combatUnit: return "UnitSave_combatUnit";
	case UnitSave_transportUnit: return "UnitSave_transportUnit";
	case UnitSave_homeCity: return "UnitSave_homeCity";

	case UnitSave_Name: return "UnitSave_Name";
	case UnitSave_ScriptData: return "UnitSave_ScriptData";

	case UnitSave_HasRealPromotion: return "UnitSave_HasRealPromotion";
	case UnitSave_FreePromotionCount: return "UnitSave_FreePromotionCount";
	case UnitSave_AllowDangerousPath: return "UnitSave_AllowDangerousPath";
	case UnitSave_AllowDirectPath: return "UnitSave_AllowDirectPath";
	// WTP, Slave Emancipation
	case UnitSave_LbDFreeReadyTurn: return "UnitSave_LbDFreeReadyTurn";
	// WTP, Attached Land Leader
	case UnitSave_AttachedLeaderName: return "UnitSave_AttachedLeaderName";
	case UnitSave_AttachedLeaderExperience: return "UnitSave_AttachedLeaderExperience";
	case UnitSave_AttachedLeaderLevel: return "UnitSave_AttachedLeaderLevel";
	case UnitSave_AttachedLeaderPromotions: return "UnitSave_AttachedLeaderPromotions";
	case UnitSave_LeaderInitialBonusGranted: return "UnitSave_LeaderInitialBonusGranted";
	case UnitSave_AttachedLeaderInitialBonusGranted: return "UnitSave_AttachedLeaderInitialBonusGranted";
	case UnitSave_LeaderReadyTurn: return "UnitSave_LeaderReadyTurn";
	}
	FAssertMsg(0, "Missing case");
	return "";
}

int getNumSavedEnumValuesUnit()
{
	return NUM_SAVE_ENUM_VALUES;
}

// assign everything to default values
void CvUnit::resetSavedData(int iID, UnitTypes eUnit, PlayerTypes eOwner, bool bConstructorCall, bool bIdentityChange)
{
	m_eFacingDirection = defaultFacingDirection;
	m_eUnitType = eUnit;
	m_pUnitInfo = (NO_UNIT != m_eUnitType) ? &GC.getUnitInfo(m_eUnitType) : NULL;

	m_iID = iID;
	if (!bIdentityChange)
	{
		// Do not alter the existing group when only bIdentityChange is desired (required by hypothetical unit pathfinding)
		m_iGroupID = defaultGroupID;
	}
	m_iHotKeyNumber = defaultHotKeyNumber;
	m_coord.set(defaultX, defaultY);
	m_iLastMoveTurn = defaultLastMoveTurn;
	m_iGameTurnCreated = defaultGameTurnCreated;
	m_iDamage = defaultDamage;
	m_iHealCost = defaultHealCost; // Ramstormp, PTSD, Healing Cost
	m_iMoves = defaultMoves;
	m_iExperience = defaultExperience;
	m_iLevel = defaultLevel;
	m_iCargo = defaultCargo;
	m_iAttackPlotX = defaultAttackPlotX;
	m_iAttackPlotY = defaultAttackPlotY;
	m_iCombatTimer = defaultCombatTimer;
	m_iCombatDamage = defaultCombatDamage;
	m_iFortifyTurns = defaultFortifyTurns;

	m_iImmobileTimer = defaultImmobileTimer;
	m_iYieldStored = defaultYieldStored;
	m_iExtraWorkRate = defaultExtraWorkRate;
	m_iDisease = 0; // Menfolk
	m_iDiseaseTurns = 0; // Menfolk
	m_iTactic = -1; // Menfolk
	m_iTacticPhase = 0; // Menfolk
	m_bMoored = false; // Menfolk
	m_bMarched = false; // Menfolk
	m_iMorale = CvMorale::START_MORALE; // Menfolk
	m_iCourage = CvMorale::COURAGE_UNKNOWN; // Menfolk
	m_iOrders = 0; // Menfolk
	m_bLed = false; // Menfolk
	m_aiLongSightPlots.clear(); // Menfolk
	m_iBattleHealth = 100; // Menfolk
	m_bFallenBack = false; // Menfolk
	m_iHullWear = 0; // Menfolk
	m_iHeritage = -1; // Menfolk
	m_iCharacter = -1; // Menfolk
	m_iCalling = 0; // Menfolk
	m_iRunawayFrom = 0; // Menfolk
	m_iPorterTribe = 0; // Menfolk
	m_iPorterCity = -1; // Menfolk
	m_aiFieldMap.clear(); // Menfolk
	m_iEthnicity = -1; // Menfolk
	m_iBackPay = 0; // Menfolk
	m_iUnpaidTurns = 0; // Menfolk
	m_iLoadedTurn = -1; // Menfolk
	m_iLoadedWeight = 0; // Menfolk
	m_iLoadedBulk = 0; // Menfolk
	m_iCabinPassengers = defaultCabinPassengers; // Ramstormp, PTSD, Goods and slaves go to the hold
	m_iUnitTravelTimer = defaultUnitTravelTimer;
	m_iBadCityDefenderCount = defaultBadCityDefenderCount;
	m_iPostCombatPlotIndex = defaultPostCombatPlotIndex;
	m_iLbDrounds = defaultLbDrounds;
	m_iLbDroundsBefore = defaultLbDroundsBefore;
	m_iLbDFreeReadyTurn = defaultLbDFreeReadyTurn;
	m_iAmountForNativeTrade = defaultAmountForNativeTrade;
	m_iMoneyToBuyLand = defaultMoneyToBuyLand;

	m_bMadeAttack = defaultMadeAttack;
	m_bPromotionReady = defaultPromotionReady;
	m_bDeathDelay = defaultDeathDelay;
	m_bCombatFocus = defaultCombatFocus;
	m_bColonistLocked = defaultColonistLocked;
	m_bGatheringResource = defaultGatheringResource;
	m_bIgnoreDanger = defaultIgnoreDanger;
	m_bAllowDangerousPath = defaultAllowDangerousPath;
	m_bAllowDirectPath = defaultAllowDirectPath;

	m_bBarbarian = defaultBarbarian;

	m_eProfession = defaultProfession;
	m_eLastProfession = defaultLastProfession;
	m_eLastProfessionBefore = defaultLastProfessionBefore;
	m_ePlayerToBuyLand = defaultPlayerToBuyLand;
	m_eYieldForNativeTrade = defaultYieldForNativeTrade;
	m_eUnitTravelState = defaultUnitTravelState;
	m_eOwner = eOwner;
	m_eCapturingPlayer = defaultCapturingPlayer;
	m_eLeaderUnitType = defaultLeaderUnitType;
	// WTP, Attached Land Leader
	m_bLeaderInitialBonusGranted = defaultLeaderInitialBonusGranted;
	m_iLeaderReadyTurn = defaultLeaderReadyTurn;
	m_szAttachedLeaderName.clear();
	m_iAttachedLeaderExperience = defaultAttachedLeaderExperience;
	m_iAttachedLeaderLevel = defaultAttachedLeaderLevel;
	m_bAttachedLeaderInitialBonusGranted = defaultAttachedLeaderInitialBonusGranted;
	m_embAttachedLeaderPromotions.reset();

	m_combatUnit.reset();
	m_transportUnit.reset();
	m_homeCity.reset();

	m_szName.clear();
	m_szScriptData.clear();

	m_embHasRealPromotion.reset();
	m_ja_iFreePromotionCount.reset();

 	resetPromotions();

}

void CvUnit::read(CvSavegameReader reader)
{
	reader.AssignClassType(SAVEGAME_CLASS_UNIT);

	// Init data before load
	// This will ensure that all variables not included in the savegame will have default values
	reset();

	// loop read all the variables
	// As long as each variable has a UnitSavegameVariables "header", order doesn't matter.
	// Variables can be read in any order and any number of variables can be skipped.
	bool bContinue = true;
	while (bContinue)
	{
		SavegameVariableTypes eType;
		reader.Read(eType);

		switch (eType)
		{
		case UnitSave_END: bContinue = false; break;

		case UnitSave_Direction: reader.Read(m_eFacingDirection); break;
		case UnitSave_UnitType: reader.Read(m_eUnitType); break;

		case UnitSave_ID: reader.Read(m_iID); break;
		case UnitSave_GroupID: reader.Read(m_iGroupID); break;
		case UnitSave_HotKeyNumber: reader.Read(m_iHotKeyNumber); break;
		case UnitSave_Coordinates: reader.Read(m_coord); break;
		case UnitSave_LastMoveTurn: reader.Read(m_iLastMoveTurn); break;
		case UnitSave_GameTurnCreated: reader.Read(m_iGameTurnCreated); break;
		case UnitSave_Damage: reader.Read(m_iDamage); break;
		case UnitSave_HealCost: reader.Read(m_iHealCost); break; // Ramstormp, PTSD, Healing Cost
		case UnitSave_Moves: reader.Read(m_iMoves); break;
		case UnitSave_Experience: reader.Read(m_iExperience); break;
		case UnitSave_Level: reader.Read(m_iLevel); break;
		case UnitSave_Cargo: reader.Read(m_iCargo); break;
		case UnitSave_AttackPlotX: reader.Read(m_iAttackPlotX); break;
		case UnitSave_AttackPlotY: reader.Read(m_iAttackPlotY); break;
		case UnitSave_CombatTimer: reader.Read(m_iCombatTimer); break;
		case UnitSave_CombatDamage: reader.Read(m_iCombatDamage); break;
		case UnitSave_FortifyTurns: reader.Read(m_iFortifyTurns); break;

		case UnitSave_ExtraVisibilityRange:
		{
			//reader.Read(m_iExtraVisibilityRange); break;
			int iTemp = 0;
			reader.Read(iTemp);
			break;
		}
		case UnitSave_ImmobileTimer: reader.Read(m_iImmobileTimer); break;
		case UnitSave_YieldStored: reader.Read(m_iYieldStored); break;
		case UnitSave_Disease: reader.Read(m_iDisease); break; // Menfolk
		case UnitSave_DiseaseTurns: reader.Read(m_iDiseaseTurns); break; // Menfolk
		case UnitSave_Tactic: reader.Read(m_iTactic); break; // Menfolk
		case UnitSave_HullWear: reader.Read(m_iHullWear); break; // Menfolk
		case UnitSave_Character: reader.Read(m_iCharacter); break; // Menfolk
		case UnitSave_Calling: reader.Read(m_iCalling); break; // Menfolk
		case UnitSave_RunawayFrom: reader.Read(m_iRunawayFrom); break; // Menfolk
		case UnitSave_PorterTribe: reader.Read(m_iPorterTribe); break; // Menfolk
		case UnitSave_PorterCity: reader.Read(m_iPorterCity); break; // Menfolk
		case UnitSave_FieldMap: reader.Read(m_aiFieldMap); CvFieldMap::setDirty(); break; // Menfolk
		case UnitSave_Heritage: reader.Read(m_iHeritage); m_iHeritage = CvHeritage::fromSave(m_iHeritage); break; // Menfolk
		case UnitSave_Ethnicity: reader.Read(m_iEthnicity); break; // Menfolk
		case UnitSave_BackPay: reader.Read(m_iBackPay); break; // Menfolk
		case UnitSave_UnpaidTurns: reader.Read(m_iUnpaidTurns); break; // Menfolk
		case UnitSave_TacticPhase: reader.Read(m_iTacticPhase); break; // Menfolk
		case UnitSave_Moored: reader.Read(m_bMoored); break; // Menfolk
		case UnitSave_Marched: reader.Read(m_bMarched); break; // Menfolk
		case UnitSave_Morale: reader.Read(m_iMorale); break; // Menfolk
		case UnitSave_Courage: reader.Read(m_iCourage); break; // Menfolk
		case UnitSave_Orders: reader.Read(m_iOrders); break; // Menfolk
		case UnitSave_Led: reader.Read(m_bLed); break; // Menfolk
		case UnitSave_LoadedTurn: reader.Read(m_iLoadedTurn); break; // Menfolk
		case UnitSave_LoadedWeight: reader.Read(m_iLoadedWeight); break; // Menfolk
		case UnitSave_LoadedBulk: reader.Read(m_iLoadedBulk); break; // Menfolk
		case UnitSave_CabinPassengers: reader.Read(m_iCabinPassengers); break;	// Ramstormp, PTSD, Goods and slaves go to the hold
		case UnitSave_UnitTravelTimer: reader.Read(m_iUnitTravelTimer); break;
		case UnitSave_PostCombatPlotIndex: reader.Read(m_iPostCombatPlotIndex); break;
		case UnitSave_LbDrounds: reader.Read(m_iLbDrounds); break;
		case UnitSave_LbDroundsBefore: reader.Read(m_iLbDroundsBefore); break;
		case UnitSave_LbDFreeReadyTurn: reader.Read(m_iLbDFreeReadyTurn); break;
		case UnitSave_AmountForNativeTrade: reader.Read(m_iAmountForNativeTrade); break;
		case UnitSave_MoneyToBuyLand: reader.Read(m_iMoneyToBuyLand); break;

		case UnitSave_MadeAttack: reader.Read(m_bMadeAttack); break;
		case UnitSave_PromotionReady: reader.Read(m_bPromotionReady); break;
		case UnitSave_DeathDelay: reader.Read(m_bDeathDelay); break;
		case UnitSave_CombatFocus: reader.Read(m_bCombatFocus); break;
		case UnitSave_ColonistLocked: reader.Read(m_bColonistLocked); break;
		case UnitSave_GatheringResource: reader.Read(m_bGatheringResource); break;
		case UnitSave_IgnoreDanger: reader.Read(m_bIgnoreDanger); break;

		case UnitSave_Barbarian: reader.Read(m_bBarbarian); break;

		case UnitSave_Profession: reader.Read(m_eProfession); break;
		case UnitSave_LastProfession: reader.Read(m_eLastProfession); break;
		case UnitSave_LastProfessionBefore: reader.Read(m_eLastProfessionBefore); break;
		case UnitSave_PlayerToBuyLand: reader.Read(m_ePlayerToBuyLand); break;
		case UnitSave_YieldForNativeTrade: reader.Read(m_eYieldForNativeTrade); break;
		case UnitSave_UnitTravelState: reader.Read(m_eUnitTravelState); break;
		case UnitSave_Owner: reader.Read(m_eOwner); break;
		case UnitSave_CapturingPlayer: reader.Read(m_eCapturingPlayer); break;
		case UnitSave_LeaderUnitType: reader.Read(m_eLeaderUnitType); break;
		case UnitSave_AttachedLeaderName: reader.Read(m_szAttachedLeaderName); break;
		case UnitSave_AttachedLeaderExperience: reader.Read(m_iAttachedLeaderExperience); break;
		case UnitSave_AttachedLeaderLevel: reader.Read(m_iAttachedLeaderLevel); break;
		case UnitSave_AttachedLeaderPromotions: reader.Read(m_embAttachedLeaderPromotions); break;
		case UnitSave_LeaderInitialBonusGranted: reader.Read(m_bLeaderInitialBonusGranted); break;
		case UnitSave_AttachedLeaderInitialBonusGranted: reader.Read(m_bAttachedLeaderInitialBonusGranted); break;
		case UnitSave_LeaderReadyTurn: reader.Read(m_iLeaderReadyTurn); break;

		case UnitSave_combatUnit: reader.Read(m_combatUnit); break;
		case UnitSave_transportUnit: reader.Read(m_transportUnit); break;
		case UnitSave_homeCity: reader.Read(m_homeCity); break;

		case UnitSave_Name: reader.Read(m_szName); break;
		case UnitSave_ScriptData: reader.Read(m_szScriptData); break;

		case UnitSave_HasRealPromotion: reader.Read(m_embHasRealPromotion); break;
		case UnitSave_FreePromotionCount: reader.Read(m_ja_iFreePromotionCount); break;

		case UnitSave_AllowDangerousPath: reader.Read(m_bAllowDangerousPath); break;
		case UnitSave_AllowDirectPath: reader.Read(m_bAllowDirectPath); break;
		}
	}

	// The unit is loaded. Now set up the cache according to the read data.

	FAssert(NO_UNIT != m_eUnitType);
	m_pUnitInfo = &GC.getUnitInfo(m_eUnitType);
	m_iBaseCombat = m_pUnitInfo->getCombat();

	// unit yield cache - start - Nightinggale
	updateYieldCache();
	// unit yield cache - end - Nightinggale

	// clear garbage from the savegame
	// due to the visibility range chache in CvPlot, this can't be done by simply not saving the data
	resetPromotions();

	// update profession/promotion cache
	if (getProfession() != NO_PROFESSION)
	{
		processProfessionStatsUnsaved(GC.getProfessionInfo(getProfession()), 1);
	}
	setPromotions();


}

void CvUnit::write(CvSavegameWriter writer)
{
	LogIntentHelper helper(writer, "CvUnit");

	writer.AssignClassType(SAVEGAME_CLASS_UNIT);

	// Write the data.
	// Use WriteSwitch since it will automatically include WriteSwitch in the savegame.
	// Also it will not save anything if the variable and the default values are identical.
	// If nothing is saved, the loading code will use the default values.
	// Less data saved/loaded means smaller savegames.

	writer.Write(UnitSave_Direction, m_eFacingDirection, defaultFacingDirection);
	writer.Write(UnitSave_UnitType, m_eUnitType, defaultUnitType);
	writer.Write(UnitSave_ID, m_iID, defaultID);
	writer.Write(UnitSave_GroupID, m_iGroupID, defaultGroupID);
	writer.Write(UnitSave_HotKeyNumber, m_iHotKeyNumber, defaultHotKeyNumber);
	writer.Write(UnitSave_Coordinates, m_coord);
	writer.Write(UnitSave_LastMoveTurn, m_iLastMoveTurn, defaultLastMoveTurn);
	writer.Write(UnitSave_GameTurnCreated, m_iGameTurnCreated, defaultGameTurnCreated);
	writer.Write(UnitSave_Damage, m_iDamage, defaultDamage);
	writer.Write(UnitSave_HealCost, m_iHealCost, defaultHealCost); // Ramstormp, PTSD, Healing Cost
	writer.Write(UnitSave_Moves, m_iMoves, defaultMoves);
	writer.Write(UnitSave_Experience, m_iExperience, defaultExperience);
	writer.Write(UnitSave_Level, m_iLevel, defaultLevel);
	writer.Write(UnitSave_Cargo, m_iCargo, defaultCargo);
	writer.Write(UnitSave_AttackPlotX, m_iAttackPlotX, defaultAttackPlotX);
	writer.Write(UnitSave_AttackPlotY, m_iAttackPlotY, defaultAttackPlotY);
	writer.Write(UnitSave_CombatTimer, m_iCombatTimer, defaultCombatTimer);
	writer.Write(UnitSave_CombatDamage, m_iCombatDamage, defaultCombatDamage);
	writer.Write(UnitSave_FortifyTurns, m_iFortifyTurns, defaultFortifyTurns);

	//writer.Write(UnitSave_ExtraVisibilityRange, m_iExtraVisibilityRange, defaultExtraVisibilityRange);

	writer.Write(UnitSave_ImmobileTimer, m_iImmobileTimer, defaultImmobileTimer);
	writer.Write(UnitSave_YieldStored, m_iYieldStored, defaultYieldStored);
	writer.Write(UnitSave_Disease, m_iDisease, 0); // Menfolk
	writer.Write(UnitSave_DiseaseTurns, m_iDiseaseTurns, 0); // Menfolk
	writer.Write(UnitSave_Tactic, m_iTactic, -1); // Menfolk
	writer.Write(UnitSave_TacticPhase, m_iTacticPhase, 0); // Menfolk
	writer.Write(UnitSave_Moored, m_bMoored, false); // Menfolk
	writer.Write(UnitSave_Marched, m_bMarched, false); // Menfolk
	writer.Write(UnitSave_Morale, m_iMorale, static_cast<int>(CvMorale::START_MORALE)); // Menfolk
	writer.Write(UnitSave_Courage, m_iCourage, static_cast<int>(CvMorale::COURAGE_UNKNOWN)); // Menfolk
	writer.Write(UnitSave_Orders, m_iOrders, 0); // Menfolk
	writer.Write(UnitSave_Led, m_bLed, false); // Menfolk
	writer.Write(UnitSave_HullWear, m_iHullWear, 0); // Menfolk
	writer.Write(UnitSave_Character, m_iCharacter, -1); // Menfolk
	writer.Write(UnitSave_Calling, m_iCalling, 0); // Menfolk
	writer.Write(UnitSave_RunawayFrom, m_iRunawayFrom, 0); // Menfolk
	writer.Write(UnitSave_PorterTribe, m_iPorterTribe, 0); // Menfolk
	writer.Write(UnitSave_PorterCity, m_iPorterCity, -1); // Menfolk
	if (!m_aiFieldMap.empty())
	{
		writer.Write(UnitSave_FieldMap, m_aiFieldMap); // Menfolk
	}
	writer.Write(UnitSave_Heritage, m_iHeritage, -1); // Menfolk
	writer.Write(UnitSave_Ethnicity, m_iEthnicity, -1); // Menfolk
	writer.Write(UnitSave_BackPay, m_iBackPay, 0); // Menfolk
	writer.Write(UnitSave_UnpaidTurns, m_iUnpaidTurns, 0); // Menfolk
	writer.Write(UnitSave_LoadedTurn, m_iLoadedTurn, -1); // Menfolk
	writer.Write(UnitSave_LoadedWeight, m_iLoadedWeight, 0); // Menfolk
	writer.Write(UnitSave_LoadedBulk, m_iLoadedBulk, 0); // Menfolk
	writer.Write(UnitSave_CabinPassengers, m_iCabinPassengers, defaultCabinPassengers); // Ramstormp, PTSD, Goods and slaves go to the hold
	writer.Write(UnitSave_UnitTravelTimer, m_iUnitTravelTimer, defaultUnitTravelTimer);
	writer.Write(UnitSave_PostCombatPlotIndex, m_iPostCombatPlotIndex, defaultPostCombatPlotIndex);

	writer.Write(UnitSave_LbDrounds, m_iLbDrounds, defaultLbDrounds);
	writer.Write(UnitSave_LbDroundsBefore, m_iLbDroundsBefore, defaultLbDroundsBefore);
	writer.Write(UnitSave_LbDFreeReadyTurn, m_iLbDFreeReadyTurn, defaultLbDFreeReadyTurn);
	writer.Write(UnitSave_AmountForNativeTrade, m_iAmountForNativeTrade, defaultAmountForNativeTrade);
	writer.Write(UnitSave_MoneyToBuyLand, m_iMoneyToBuyLand, defaultMoneyToBuyLand);

	writer.Write(UnitSave_MadeAttack, m_bMadeAttack, defaultMadeAttack);
	writer.Write(UnitSave_PromotionReady, m_bPromotionReady, defaultPromotionReady);
	writer.Write(UnitSave_DeathDelay, m_bDeathDelay, defaultDeathDelay);
	writer.Write(UnitSave_CombatFocus, m_bCombatFocus, defaultCombatFocus);
	writer.Write(UnitSave_ColonistLocked, m_bColonistLocked, defaultColonistLocked);
	writer.Write(UnitSave_GatheringResource, m_bGatheringResource, defaultGatheringResource);
	writer.Write(UnitSave_IgnoreDanger, m_bIgnoreDanger, defaultIgnoreDanger);
	writer.Write(UnitSave_Barbarian, m_bBarbarian, defaultBarbarian);

	writer.Write(UnitSave_Profession, m_eProfession, defaultProfession);
	writer.Write(UnitSave_LastProfession, m_eLastProfession, defaultLastProfession);
	writer.Write(UnitSave_LastProfessionBefore, m_eLastProfessionBefore, defaultLastProfessionBefore);
	writer.Write(UnitSave_PlayerToBuyLand, m_ePlayerToBuyLand, defaultPlayerToBuyLand);
	writer.Write(UnitSave_YieldForNativeTrade, m_eYieldForNativeTrade, defaultYieldForNativeTrade);
	writer.Write(UnitSave_UnitTravelState, m_eUnitTravelState, defaultUnitTravelState);
	writer.Write(UnitSave_Owner, m_eOwner, defaultOwner);
	writer.Write(UnitSave_CapturingPlayer, m_eCapturingPlayer, defaultCapturingPlayer);
	writer.Write(UnitSave_LeaderUnitType, m_eLeaderUnitType, defaultLeaderUnitType);
	// WTP, Attached Land Leader
	writer.Write(UnitSave_AttachedLeaderName, m_szAttachedLeaderName);
	writer.Write(UnitSave_AttachedLeaderExperience, m_iAttachedLeaderExperience, defaultAttachedLeaderExperience);
	writer.Write(UnitSave_AttachedLeaderLevel, m_iAttachedLeaderLevel, defaultAttachedLeaderLevel);
	writer.Write(UnitSave_AttachedLeaderPromotions, m_embAttachedLeaderPromotions);
	writer.Write(UnitSave_LeaderInitialBonusGranted, m_bLeaderInitialBonusGranted, defaultLeaderInitialBonusGranted);
	writer.Write(UnitSave_AttachedLeaderInitialBonusGranted, m_bAttachedLeaderInitialBonusGranted, defaultAttachedLeaderInitialBonusGranted);
	writer.Write(UnitSave_LeaderReadyTurn, m_iLeaderReadyTurn, defaultLeaderReadyTurn);

	writer.Write(UnitSave_combatUnit, m_combatUnit);
	writer.Write(UnitSave_transportUnit, m_transportUnit);
	writer.Write(UnitSave_homeCity, m_homeCity);

	writer.Write(UnitSave_Name, m_szName);
	writer.Write(UnitSave_ScriptData, m_szScriptData);

	writer.Write(UnitSave_HasRealPromotion, m_embHasRealPromotion);
	writer.Write(UnitSave_FreePromotionCount, m_ja_iFreePromotionCount);
	writer.Write(UnitSave_AllowDangerousPath, m_bAllowDangerousPath, defaultAllowDangerousPath);
	writer.Write(UnitSave_AllowDirectPath, m_bAllowDirectPath, defaultAllowDirectPath);

	writer.Write(UnitSave_END);
}
