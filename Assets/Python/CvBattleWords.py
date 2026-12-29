# Menfolk: a few words over the ground of the last fights, that come and go while the player thinks (see CvBattleSmoke, same option).
# They tell only what is seen there. Drawn on the main interface at the place of the plot on the screen; should the engine not
# tell that place, a sign of the map is set up for a moment instead, and taken away before the game is saved.

from CvPythonExtensions import *
import CvUtil
import CvScreenEnums
import random
import time

gc = CyGlobalContext()

FADE_IN, STAY, FADE_OUT = 0.8, 3.6, 1.6 # seconds
PAUSE = (3.5, 7.0)
MAX_PAUSE = 13.0
NAMES = ("MenfolkBattleWordsShadow", "MenfolkBattleWords")

# how many texts there are of each: TXT_KEY_MENFOLK_FIELD_<name>_<number>
WORDS = {"WOUNDED": 4, "LEADER": 3, "GUNS": 4, "CANNONS": 2, "HORSES": 2, "BLADES": 2, "THEIR_WOUNDED": 3, "THEM": 3, "NATIVES": 2, "OUR_DEAD": 2, "THEIR_DEAD": 2, "FIRE": 2}

g_fNext = 0.0
g_iTold = 0
g_iTurn = -1
g_aLast = [] # the last texts, not told again so soon
g_shown = None # [text, point, start, last drawn state]
g_sign = None # (x, y, player, end)
g_bProject = True # does the engine tell the place on the screen?

def getScreen():
	return CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE)

def hide():
	global g_shown
	if g_shown is not None:
		g_shown = None
		screen = getScreen()
		for szName in NAMES:
			screen.hide(szName)

def removeSign():
	global g_sign
	if g_sign is not None:
		(iX, iY, iPlayer, fEnd) = g_sign
		g_sign = None
		CyEngine().removeSign(CyMap().plot(iX, iY), iPlayer)

def clear():
	global g_iTold, g_iTurn, g_sign
	hide()
	g_sign = None # (another game may be there already, and no game is saved with a sign)
	g_iTold = 0
	g_iTurn = -1

def onCombat():
	global g_fNext, g_iTold
	g_iTold = 0
	g_fNext = max(g_fNext, time.clock() + 2.5)

# the place of a point of the world on the screen in pixels, or None
def project(x, y, z):
	engine = CyEngine()
	low = engine.worldPointToScreenPoint(NiPoint3(x, y, z))
	high = engine.worldPointToScreenPoint(NiPoint3(x, y, z + 60.0))
	(fX, fY, fHigh) = (low.x, low.y, high.y)
	screen = getScreen()
	xRes = screen.getXResolution()
	yRes = screen.getYResolution()
	if abs(fX) <= 2.0 and abs(fY) <= 2.0: # (parts of the screen instead of pixels)
		fX *= xRes
		fY *= yRes
		fHigh *= yRes
	if fHigh > fY: # (what stands higher in the world has to stand higher on the screen)
		fHigh = yRes - fHigh
	if fX < xRes * 0.05 or fX > xRes * 0.95 or fHigh < yRes * 0.09 or fHigh > yRes * 0.74:
		return None
	return (int(fX), int(fHigh))

# the kinds of words that are true at this place, the likelier ones more than once
def getKinds(iX, iY, place, iFire):
	aKinds = []
	iPlayer = gc.getGame().getActivePlayer()
	eTeam = gc.getGame().getActiveTeam()
	if place[0] == iFire:
		aKinds += ["FIRE"] * 4
	pPlot = CyMap().plot(iX, iY)
	if pPlot.isWater(): # (the sea keeps no dead)
		return aKinds
	if place[2] == 1:
		aKinds += ["OUR_DEAD"] * 2
	elif place[2] == 2:
		aKinds += ["THEIR_DEAD"] * 2
	for i in range(min(pPlot.getNumUnits(), 8)):
		pUnit = pPlot.getUnit(i)
		if pUnit.isInvisible(eTeam, False) or pUnit.getDomainType() == DomainTypes.DOMAIN_SEA or pUnit.isBarbarian(): # (nor of wild beasts)
			continue
		if pUnit.getOwner() == iPlayer:
			if pUnit.getDamage() >= 50:
				aKinds += ["WOUNDED"] * 3
			if pUnit.getLeaderUnitType() >= 0:
				aKinds += ["LEADER"] * 2
			eCombat = pUnit.getUnitCombatType()
			for (szCombat, szKind) in (("UNITCOMBAT_GUN", "GUNS"), ("UNITCOMBAT_SIEGE", "CANNONS"), ("UNITCOMBAT_MOUNTED", "HORSES"), ("UNITCOMBAT_MELEE", "BLADES")):
				if eCombat == gc.getInfoTypeForString(szCombat):
					aKinds += [szKind] * 2
		elif gc.getTeam(eTeam).isAtWar(pUnit.getTeam()):
			if pUnit.getDamage() >= 50:
				aKinds += ["THEIR_WOUNDED"] * 3
			else:
				aKinds.append("THEM")
			if gc.getPlayer(pUnit.getOwner()).isNative():
				aKinds += ["NATIVES"] * 2
	return aKinds

def hasSign(iX, iY):
	engine = CyEngine()
	for i in range(engine.getNumSigns()):
		pPlot = engine.getSignByIndex(i).getPlot()
		if pPlot.getX() == iX and pPlot.getY() == iY:
			return True
	return False

def say(places, iFire, fNow):
	global g_shown, g_sign, g_bProject, g_iTold
	aKeys = places.keys()
	random.shuffle(aKeys)
	for key in aKeys:
		pPlot = CyMap().plot(key[0], key[1])
		if not pPlot.isVisible(gc.getGame().getActiveTeam(), False):
			continue
		point = pPlot.getPoint()
		if g_bProject:
			try:
				if project(point.x, point.y, point.z) is None:
					continue # (not where the player looks)
			except:
				g_bProject = False
		if not g_bProject and (pPlot.isCity() or hasSign(key[0], key[1])):
			continue
		aTexts = []
		for szKind in getKinds(key[0], key[1], places[key], iFire):
			szKey = "TXT_KEY_MENFOLK_FIELD_%s_%d" % (szKind, random.randint(1, WORDS[szKind]))
			if szKey not in g_aLast:
				aTexts.append(szKey)
		if len(aTexts) == 0:
			continue
		szKey = random.choice(aTexts)
		g_aLast.append(szKey)
		del g_aLast[:-8]
		g_iTold += 1
		szText = CyTranslator().getText(szKey, ())
		if g_bProject:
			g_shown = [szText, (point.x, point.y, point.z), fNow, None]
		else:
			iPlayer = gc.getGame().getActivePlayer()
			CyEngine().addSign(pPlot, iPlayer, szText.encode("latin_1", "replace"))
			g_sign = (key[0], key[1], iPlayer, fNow + FADE_IN + STAY + FADE_OUT)
		return

def draw(fNow):
	(szText, point, fStart, tOld) = g_shown
	fAge = fNow - fStart
	if fAge < 0.0 or fAge >= FADE_IN + STAY + FADE_OUT:
		hide()
		return
	fPart = min(1.0, fAge / FADE_IN, (FADE_IN + STAY + FADE_OUT - fAge) / FADE_OUT)
	tPlace = project(point[0], point[1], point[2])
	if tPlace is None:
		hide()
		return
	iY = tPlace[1] - int(fAge * 3) # (it rises a little)
	tNew = (tPlace[0], iY, int(fPart * 16))
	if tNew == tOld:
		return
	g_shown[3] = tNew
	iAlpha = tNew[2] * 15
	screen = getScreen()
	for (szName, iOff, szColor) in ((NAMES[0], 1, "20,15,10"), (NAMES[1], 0, "240,228,196")):
		screen.setLabel(szName, "Background", u"<font=3><color=%s,%d>%s</color></font>" % (szColor, iAlpha, szText), CvUtil.FONT_CENTER_JUSTIFY, tNew[0] + iOff, iY + iOff, -0.1 - 0.1 * (iOff == 0), FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)

# every frame while there is a place to tell of (CvBattleSmoke.update)
def update(places, iFire):
	global g_fNext, g_iTold, g_iTurn
	if len(places) == 0 and g_shown is None and g_sign is None:
		return
	fNow = time.clock()
	bQuiet = (not gc.getActivePlayer().isTurnActive() or CyInterface().isCityScreenUp() or CyEngine().isGlobeviewUp()
		or CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_SHOW)
	if g_sign is not None and (bQuiet or fNow >= g_sign[3]):
		removeSign()
	if bQuiet:
		hide()
		return
	if g_shown is not None:
		draw(fNow)
		return
	if g_sign is not None or fNow < g_fNext:
		return
	iTurn = gc.getGame().getGameTurn()
	if iTurn != g_iTurn:
		g_iTurn = iTurn
		g_iTold = 0
		g_fNext = fNow + 2.0
		return
	g_fNext = fNow + 1.0 # (nothing to tell where the player looks: soon again)
	say(places, iFire, fNow)
	if g_shown is not None or g_sign is not None:
		g_fNext = fNow + FADE_IN + STAY + FADE_OUT + min(random.uniform(PAUSE[0], PAUSE[1]) * (1.0 + g_iTold * 0.08), MAX_PAUSE)
