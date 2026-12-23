#pragma once

// Menfolk: a badly damaged ship does not set out across the ocean (from the map to Europe or Africa). The health it needs is
// OCEAN_MIN_HEALTH_PERCENT in GlobalDefinesAlt.xml (0: no limit). Port Royal is near, and the ships of the kings are not concerned
inline int getOceanMinHealth()
{
	static const int iMinHealth = GC.getDefineINT("OCEAN_MIN_HEALTH_PERCENT");
	return iMinHealth;
}

inline bool isSeaworthy(const CvUnit& kUnit)
{
	return kUnit.getDomainType() != DOMAIN_SEA || kUnit.getUnitTravelState() != NO_UNIT_TRAVEL_STATE || GET_PLAYER(kUnit.getOwnerINLINE()).isEurope()
		|| (kUnit.maxHitPoints() - kUnit.getDamage()) * 100 >= getOceanMinHealth() * kUnit.maxHitPoints();
}

inline bool isSeaworthy(const CvUnit& kUnit, UnitTravelStates eNewState)
{
	return (eNewState != UNIT_TRAVEL_STATE_TO_EUROPE && eNewState != UNIT_TRAVEL_STATE_TO_AFRICA) || isSeaworthy(kUnit);
}
