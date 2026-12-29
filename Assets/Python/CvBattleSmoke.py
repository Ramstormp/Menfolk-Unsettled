# Menfolk: smoke, dust and distant sounds over the ground of the last fights, while the player thinks. Only for show: nothing of the game
# is changed, and the dice of the game are not touched (python's own random). Player option PLAYEROPTION_MODDER_3.

from CvPythonExtensions import *
import random
import time
import CvBattleWords

gc = CyGlobalContext()

GUNS, CANNONS, HORSES, BLADES, FIRE = range(5)
MAX_PLACES = 12
FIRST_PAUSE = 1.5 # seconds
PAUSE = (2.5, 5.5)
MAX_PAUSE = 25.0 # the field grows quiet the longer the player thinks

# what rises over the place, and the sounds: names, and how often one of them is heard with it (percent)
SHOWS = {
	GUNS: (("EFFECT_MENFOLK_POWDER_SMOKE", "EFFECT_MENFOLK_POWDER_SMOKE", "EFFECT_MENFOLK_THIN_SMOKE"), ("AS3D_MENFOLK_FAR_MUSKET",), 35),
	CANNONS: (("EFFECT_MENFOLK_THICK_SMOKE", "EFFECT_MENFOLK_POWDER_SMOKE"), ("AS3D_MENFOLK_FAR_CANNON", "AS3D_MENFOLK_FAR_MUSKET"), 35),
	HORSES: (("EFFECT_HORSEHOOFDUST", "EFFECT_MENFOLK_THIN_SMOKE"), ("AS3D_MENFOLK_FAR_HORSE",), 30),
	BLADES: (("EFFECT_MENFOLK_THIN_SMOKE",), (), 0),
	FIRE: (("EFFECT_MENFOLK_FLAMES", "EFFECT_MENFOLK_THICK_SMOKE"), (), 0),
}

g_places = {} # (x, y): [kind, game turn of the fight, who fell there (0 nobody known, 1 ours, 2 theirs)]
g_iTurn = -1
g_fNext = 0.0
g_iPuffs = 0
g_dNames = {}

def getType(szName):
	if not g_dNames.has_key(szName):
		g_dNames[szName] = gc.getInfoTypeForString(szName)
	return g_dNames[szName]

def isOn():
	return gc.getGame().getActivePlayer() >= 0 and gc.getActivePlayer().isOption(PlayerOptionTypes.PLAYEROPTION_MODDER_3)

def clear():
	global g_fNext, g_iPuffs, g_iTurn
	g_places.clear()
	g_fNext = 0.0
	g_iPuffs = 0
	g_iTurn = -1
	CvBattleWords.clear()

def getKind(pUnit):
	eCombat = pUnit.getUnitCombatType()
	if pUnit.getDomainType() == DomainTypes.DOMAIN_SEA or eCombat == getType("UNITCOMBAT_SIEGE"):
		return CANNONS
	if eCombat == getType("UNITCOMBAT_GUN"):
		return GUNS
	if eCombat == getType("UNITCOMBAT_MOUNTED"):
		return HORSES
	return BLADES

# a fight is over (CvEventManager.onCombatResult)
def onCombat(pWinner, pLoser):
	global g_fNext, g_iPuffs
	if not isOn():
		return
	eTeam = gc.getGame().getActiveTeam()
	iTurn = gc.getGame().getGameTurn()
	for pUnit in (pWinner, pLoser):
		pPlot = pUnit.plot()
		if pPlot is None or pPlot.isNone() or not pPlot.isVisible(eTeam, False):
			continue
		key = (pPlot.getX(), pPlot.getY())
		iKind = getKind(pUnit)
		if g_places.has_key(key):
			iOld = g_places[key][0]
			for iFirst in (FIRE, CANNONS, GUNS, HORSES):
				if iFirst in (iKind, iOld):
					iKind = iFirst
					break
		elif len(g_places) >= MAX_PLACES:
			continue
		# cannon at a town: it burns
		if pPlot.isCity() and CANNONS in (getKind(pWinner), getKind(pLoser)):
			iKind = FIRE
		iFallen = 0
		if g_places.has_key(key):
			iFallen = g_places[key][2]
		if pUnit.getID() == pLoser.getID() and pUnit.getOwner() == pLoser.getOwner() and pUnit.getDamage() >= 100 and not pUnit.isBarbarian():
			iFallen = 2 - (pUnit.getOwner() == gc.getGame().getActivePlayer())
		g_places[key] = [iKind, iTurn, iFallen]
	g_iPuffs = 0
	g_fNext = time.clock() + FIRST_PAUSE
	CvBattleWords.onCombat()

# something is burned down (CvEventManager.onUnitPillage)
def onPillage(pPlot, iImprovement):
	global g_fNext
	if iImprovement < 0 or not isOn() or not pPlot.isVisible(gc.getGame().getActiveTeam(), False):
		return
	g_places[(pPlot.getX(), pPlot.getY())] = [FIRE, gc.getGame().getGameTurn(), 0]
	g_fNext = time.clock() + 0.5

# do men of nations at war still stand close to each other here?
def isContested(iX, iY):
	aTeams = []
	eTeam = gc.getGame().getActiveTeam()
	for iDX in range(-2, 3):
		for iDY in range(-2, 3):
			pPlot = plotXY(iX, iY, iDX, iDY)
			if pPlot is None or pPlot.isNone() or not pPlot.isVisible(eTeam, False):
				continue
			for i in range(min(pPlot.getNumUnits(), 8)):
				pUnit = pPlot.getUnit(i)
				if pUnit.isInvisible(eTeam, False):
					continue
				eOther = pUnit.getTeam()
				if eOther in aTeams:
					continue
				for eFirst in aTeams:
					if gc.getTeam(eFirst).isAtWar(eOther):
						return True
				aTeams.append(eOther)
	return False

# a fight is remembered for the turn it was fought in, and on into the next while the armies stand close
def forgetOld(iTurn):
	for key in g_places.keys():
		iAge = iTurn - g_places[key][1]
		if iAge < 0 or iAge > 2 or (iAge > 0 and g_places[key][0] != FIRE and not isContested(key[0], key[1])):
			del g_places[key]

# every frame (CvMainInterface.update)
def update():
	global g_fNext, g_iPuffs, g_iTurn
	CvBattleWords.update(g_places, FIRE)
	if len(g_places) == 0:
		return
	fNow = time.clock()
	if fNow < g_fNext:
		return
	g_fNext = fNow + 1.0
	if not isOn():
		clear()
		return
	if not gc.getActivePlayer().isTurnActive() or CyInterface().isCityScreenUp() or CyEngine().isGlobeviewUp():
		return
	iTurn = gc.getGame().getGameTurn()
	if iTurn != g_iTurn:
		g_iTurn = iTurn
		g_iPuffs = 0
	forgetOld(iTurn)
	if len(g_places) == 0:
		return

	key = random.choice(g_places.keys())
	pPlot = CyMap().plot(key[0], key[1])
	if pPlot.isVisible(gc.getGame().getActiveTeam(), False):
		(aEffects, aSounds, iHeard) = SHOWS[g_places[key][0]]
		point = pPlot.getPoint()
		fX = point.x + random.uniform(-45.0, 45.0)
		fY = point.y + random.uniform(-45.0, 45.0)
		eEffect = getType(random.choice(aEffects))
		if eEffect >= 0:
			CyEngine().triggerEffect(eEffect, NiPoint3(fX, fY, point.z))
		if len(aSounds) > 0 and random.randint(0, 99) < iHeard:
			CyAudioGame().Play3DSound(random.choice(aSounds), fX, fY, point.z)
	g_iPuffs += 1
	g_fNext = fNow + min(random.uniform(PAUSE[0], PAUSE[1]) * (1.0 + g_iPuffs * 0.12) / min(3, len(g_places)), MAX_PAUSE)
