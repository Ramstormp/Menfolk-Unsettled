# Menfolk: the order of the goods in the settlement, Europe, Africa and Port Royal screens. The choice is shared by these screens
from CvPythonExtensions import *
import CvUtil

gc = CyGlobalContext()
ArtFileMgr = CyArtFileMgr()
localText = CyTranslator()

SORT_TYPE = 0
SORT_AMOUNT = 1
SORT_PRICE = 2
SORT_NAME = 3
SORT_CHANGE = 4 # only in the settlement
SORT_TEXTS = ("TXT_KEY_GOODS_SORT_TYPE", "TXT_KEY_GOODS_SORT_AMOUNT", "TXT_KEY_GOODS_SORT_PRICE", "TXT_KEY_GOODS_SORT_NAME", "TXT_KEY_GOODS_SORT_CHANGE")
SORT_BUTTON = "GoodsSortButton"
SORT_WIDGET_ID = 9100 # data 1 of the buttons (WIDGET_GENERAL): this + the order

CHOICE = [SORT_TYPE]

# the kinds of goods, by the first good of each (the goods stand together by kind in the XML): the good, the place of its kind
KINDS = []

def getKinds():
	if len(KINDS) == 0:
		KINDS.extend([
			(YieldTypes.YIELD_FOOD, 0), # food
			(YieldTypes.YIELD_LUMBER, 3), # building materials and mining
			(YieldTypes.YIELD_SILVER, 6), # treasure
			(YieldTypes.YIELD_CHICKEN, 1), # animals
			(YieldTypes.YIELD_BAKERY_GOODS, 0),
			(YieldTypes.YIELD_ROPE, 4), # tools, arms, supplies
			(YieldTypes.YIELD_COCOA_FRUITS, 2), # raw materials
			(YieldTypes.YIELD_EVERYDAY_CLOTHES, 5), # manufactured goods
		])
	return KINDS

def getKind(iYield):
	iKind = 0
	for iFirst, iPlace in getKinds():
		if iYield >= iFirst:
			iKind = iPlace
	return iKind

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
		iOrder = SORT_TYPE
	aSorted = []
	for iYield in aiYields:
		if iOrder == SORT_AMOUNT:
			key = -getAmount(iYield)
		elif iOrder == SORT_PRICE:
			key = -getPrice(iYield)
		elif iOrder == SORT_NAME:
			key = gc.getYieldInfo(iYield).getDescription().lower()
		elif iOrder == SORT_CHANGE:
			key = -getChange(iYield)
		else:
			key = getKind(iYield)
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
		iChosen = SORT_TYPE
	for iOrder in range(len(SORT_TEXTS)):
		if iOrder == SORT_CHANGE and not bChange:
			continue
		aszNew, iX = drawWordButton(screen, SORT_BUTTON + str(iOrder), localText.getText(SORT_TEXTS[iOrder], ()), iOrder == iChosen, iX, iY, iHeight, WidgetTypes.WIDGET_GENERAL, SORT_WIDGET_ID + iOrder)
		aszNames.extend(aszNew)
	return aszNames, iX

# the same on a dark band, for the screens of the ports
def drawSortBand(screen, iX, iY, iHeight):
	iWidth = CyInterface().determineWidth(u"<font=2>" + localText.getText("TXT_KEY_GOODS_SORT", ()) + u"</font>") + 18
	for iOrder in range(SORT_CHANGE):
		iWidth += CyInterface().determineWidth(u"<font=2>" + localText.getText(SORT_TEXTS[iOrder], ()) + u"</font>") + iHeight
	screen.addDDSGFC(SORT_BUTTON + "Band", "Art/Interface/Screens/City_Management/Menfolk_shade.dds", iX, iY, iWidth + 10, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
	drawSortButtons(screen, iX + 6, iY + 2, iHeight - 4, False)
