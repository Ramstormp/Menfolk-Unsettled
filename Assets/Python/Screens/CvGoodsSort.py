# Menfolk: the order of the goods in the settlement, Europe, Africa and Port Royal screens. The choice is shared by these screens
from CvPythonExtensions import *
import CvUtil

gc = CyGlobalContext()
ArtFileMgr = CyArtFileMgr()
localText = CyTranslator()

SORT_TYPE = 0
SORT_AMOUNT = 1
SORT_PRICE = 2
SORT_CHANGE = 3 # only in the settlement
SORT_DEFAULT = 4 # the order of the game itself (of the XML)
SORT_SHOWN = (SORT_DEFAULT, SORT_TYPE, SORT_AMOUNT, SORT_PRICE, SORT_CHANGE) # the buttons from left to right
SORT_TEXTS = ("TXT_KEY_GOODS_SORT_TYPE", "TXT_KEY_GOODS_SORT_AMOUNT", "TXT_KEY_GOODS_SORT_PRICE", "TXT_KEY_GOODS_SORT_CHANGE", "TXT_KEY_GOODS_SORT_DEFAULT")
SORT_BUTTON = "GoodsSortButton"
SORT_WIDGET_ID = 9100 # data 1 of the buttons (WIDGET_GENERAL): this + the order

CHOICE = [SORT_DEFAULT]

# the goods by kind, and every raw material before what is made from it: good -> place
PLACES = {}

def getPlace(iYield):
	if len(PLACES) == 0:
		for iType in (
			# food
			YieldTypes.YIELD_FOOD, YieldTypes.YIELD_RICE, YieldTypes.YIELD_CASSAVA, YieldTypes.YIELD_BAKERY_GOODS, YieldTypes.YIELD_MILK, YieldTypes.YIELD_CHEESE, YieldTypes.YIELD_RAW_SALT, YieldTypes.YIELD_SALT, YieldTypes.YIELD_RED_PEPPER, YieldTypes.YIELD_SPICES,
			# animals
			YieldTypes.YIELD_CHICKEN, YieldTypes.YIELD_GEESE, YieldTypes.YIELD_SHEEP, YieldTypes.YIELD_GOATS, YieldTypes.YIELD_PIGS, YieldTypes.YIELD_CATTLE, YieldTypes.YIELD_HORSES,
			# building materials (pottery is called bricks)
			YieldTypes.YIELD_LUMBER, YieldTypes.YIELD_HARDWOOD, YieldTypes.YIELD_VALUABLE_WOOD, YieldTypes.YIELD_STONE, YieldTypes.YIELD_CLAY, YieldTypes.YIELD_POTTERY,
			# metal, fuel, tools and arms
			YieldTypes.YIELD_ORE, YieldTypes.YIELD_COAL, YieldTypes.YIELD_CHAR_COAL, YieldTypes.YIELD_PEAT, YieldTypes.YIELD_BLADES, YieldTypes.YIELD_TOOLS, YieldTypes.YIELD_FIELD_WORKER_TOOLS, YieldTypes.YIELD_MUSKETS, YieldTypes.YIELD_BLACK_POWDER, YieldTypes.YIELD_CANNONS,
			# ship supplies
			YieldTypes.YIELD_HEMP, YieldTypes.YIELD_ROPE, YieldTypes.YIELD_FLAX, YieldTypes.YIELD_SAILCLOTH,
			# textiles
			YieldTypes.YIELD_COTTON, YieldTypes.YIELD_CLOTH, YieldTypes.YIELD_LOGWOOD, YieldTypes.YIELD_INDIGO, YieldTypes.YIELD_COCHINEAL, YieldTypes.YIELD_COLOURED_CLOTH, YieldTypes.YIELD_WOOL, YieldTypes.YIELD_WOOL_CLOTH, YieldTypes.YIELD_COLOURED_WOOL_CLOTH, YieldTypes.YIELD_EVERYDAY_CLOTHES, YieldTypes.YIELD_FESTIVE_CLOTHES,
			# hides and furs
			YieldTypes.YIELD_GOAT_HIDES, YieldTypes.YIELD_GOAT_HIDE_BOOTS, YieldTypes.YIELD_PIG_SKIN, YieldTypes.YIELD_PIG_LEATHER, YieldTypes.YIELD_HIDES, YieldTypes.YIELD_LEATHER, YieldTypes.YIELD_DOWNS, YieldTypes.YIELD_PADDED_LEATHER_COATS, YieldTypes.YIELD_FUR, YieldTypes.YIELD_COATS, YieldTypes.YIELD_PREMIUM_FUR, YieldTypes.YIELD_PREMIUM_COATS, YieldTypes.YIELD_WILD_FEATHERS,
			# sweets, tobacco and tea
			YieldTypes.YIELD_COCOA_FRUITS, YieldTypes.YIELD_COCOA, YieldTypes.YIELD_CHOCOLATE, YieldTypes.YIELD_COFFEE_BERRIES, YieldTypes.YIELD_COFFEE, YieldTypes.YIELD_PEANUTS, YieldTypes.YIELD_ROASTED_PEANUTS, YieldTypes.YIELD_VANILLA_PODS, YieldTypes.YIELD_VANILLA, YieldTypes.YIELD_MAPLE_SIRUP, YieldTypes.YIELD_TOBACCO, YieldTypes.YIELD_CIGARS, YieldTypes.YIELD_YERBA_LEAVES, YieldTypes.YIELD_YERBA_TEA, YieldTypes.YIELD_COCA_LEAVES,
			# drinks and oils
			YieldTypes.YIELD_BARLEY, YieldTypes.YIELD_BEER, YieldTypes.YIELD_SUGAR, YieldTypes.YIELD_RUM, YieldTypes.YIELD_FRUITS, YieldTypes.YIELD_HOOCH, YieldTypes.YIELD_GRAPES, YieldTypes.YIELD_WINE, YieldTypes.YIELD_OLIVES, YieldTypes.YIELD_OLIVE_OIL, YieldTypes.YIELD_RAPE, YieldTypes.YIELD_RAPE_OIL, YieldTypes.YIELD_WHALE_BLUBBER, YieldTypes.YIELD_WHALE_OIL,
			# household and trade goods
			YieldTypes.YIELD_FURNITURE, YieldTypes.YIELD_PADDED_FURNITURE, YieldTypes.YIELD_HOUSEHOLD_GOODS, YieldTypes.YIELD_LUXURY_GOODS, YieldTypes.YIELD_TRADE_GOODS, YieldTypes.YIELD_KAUTSCHUK,
			# treasure
			YieldTypes.YIELD_SILVER, YieldTypes.YIELD_GOLD, YieldTypes.YIELD_GEMS,
		):
			PLACES[int(iType)] = len(PLACES)
	return PLACES.get(int(iYield), len(PLACES) + iYield) # (a new good comes last)

def getOrder():
	return CHOICE[0]

def isSortButton(inputClass):
	return inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getFunctionName().startswith(SORT_BUTTON)

def clickSortButton(inputClass):
	CHOICE[0] = inputClass.getData1() - SORT_WIDGET_ID

# aiYields in the chosen order. The functions give the amount, the price and the change of a good
def sortGoods(aiYields, getAmount, getPrice, getChange=None):
	iOrder = CHOICE[0]
	if iOrder == SORT_CHANGE and getChange is None:
		iOrder = SORT_DEFAULT
	aSorted = []
	for iYield in aiYields:
		if iOrder == SORT_AMOUNT:
			key = -getAmount(iYield)
		elif iOrder == SORT_PRICE:
			key = -getPrice(iYield)
		elif iOrder == SORT_CHANGE:
			key = -getChange(iYield)
		elif iOrder == SORT_TYPE:
			key = getPlace(iYield)
		else:
			key = 0 # (then by the number of the good)
		aSorted.append((key, iYield))
	aSorted.sort()
	return [iYield for key, iYield in aSorted]

# a small button with words: a box, brighter if it is chosen, and the text on it. Returns the names and where the next one starts
def drawWordButton(screen, szName, szText, bChosen, iX, iY, iHeight, eWidget, iData):
	szColor = "200,190,165"
	if bChosen:
		szColor = "255,215,110"
	szText = u"<font=2><color=" + szColor + u">" + szText + u"</color></font>"
	iWidth = CyInterface().determineWidth(szText) + iHeight
	szEdge = "Art/Interface/Screens/City_Management/Menfolk_shade.dds"
	if bChosen:
		szEdge = "Art/Interface/Screens/City_Management/Menfolk_edge.dds"
	screen.addDDSGFC(szName + "Edge", szEdge, iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
	screen.setImageButton(szName, "Art/Interface/Screens/City_Management/Menfolk_panel.dds", iX + 1, iY + 1, iWidth - 2, iHeight - 2, eWidget, iData, -1)
	screen.setLabel(szName + "Text", "Background", szText, CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + max(0, (iHeight - 18) / 2), -0.3, FontTypes.SMALL_FONT, eWidget, iData, -1)
	screen.setHitTest(szName + "Text", HitTestTypes.HITTEST_NOHIT)
	aszNames = [szName + "Edge", szName, szName + "Text"]
	for szPart in aszNames:
		screen.show(szPart)
	return aszNames, iX + iWidth + 4

# the words "Sort by" and a button for each order
def drawSortButtons(screen, iX, iY, iHeight, bChange):
	aszNames = [SORT_BUTTON + "Title"]
	szText = u"<font=2><color=215,180,110>" + localText.getText("TXT_KEY_GOODS_SORT", ()) + u"</color></font>"
	screen.setLabel(aszNames[0], "Background", szText, CvUtil.FONT_LEFT_JUSTIFY, iX, iY + max(0, (iHeight - 18) / 2), -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
	screen.show(aszNames[0])
	iX += CyInterface().determineWidth(szText) + 8
	iChosen = CHOICE[0]
	if iChosen == SORT_CHANGE and not bChange:
		iChosen = SORT_DEFAULT
	for iOrder in SORT_SHOWN:
		if iOrder == SORT_CHANGE and not bChange:
			continue
		aszNew, iX = drawWordButton(screen, SORT_BUTTON + str(iOrder), localText.getText(SORT_TEXTS[iOrder], ()), iOrder == iChosen, iX, iY, iHeight, WidgetTypes.WIDGET_GENERAL, SORT_WIDGET_ID + iOrder)
		aszNames.extend(aszNew)
	return aszNames, iX

# the same on a dark band, for the screens of the ports
def drawSortBand(screen, iX, iY, iHeight):
	iWidth = CyInterface().determineWidth(u"<font=2>" + localText.getText("TXT_KEY_GOODS_SORT", ()) + u"</font>") + 18
	for iOrder in SORT_SHOWN:
		if iOrder == SORT_CHANGE:
			continue
		iWidth += CyInterface().determineWidth(u"<font=2>" + localText.getText(SORT_TEXTS[iOrder], ()) + u"</font>") + iHeight
	screen.addDDSGFC(SORT_BUTTON + "Band", "Art/Interface/Screens/City_Management/Menfolk_shade.dds", iX, iY, iWidth + 10, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
	drawSortButtons(screen, iX + 6, iY + 2, iHeight - 4, False)
