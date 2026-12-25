# Menfolk: the window in which units are bought in Europe, Africa and Port Royal. It replaces the long list of the DLL (CvDLLButtonPopup)
# On the left the units of the chosen kind, on the right the chosen unit with its picture and the buttons to buy one or more of it
# The window stays open until it is closed. drawContents of the screens draws it again after every purchase, with the new prices
from CvPythonExtensions import *
import CvUtil

gc = CyGlobalContext()
localText = CyTranslator()

EUROPE = 0
AFRICA = 1
PORT_ROYAL = 2

# data 1 of the buttons (WIDGET_GENERAL). CvGoodsSort uses 9100 and on
TAB = 9200
SELECT = 9201
BUY = 9202
CLOSE = 9203

KIND_SHIPS = 0
KIND_SOLDIERS = 1
KIND_FIELD = 2
KIND_CRAFT = 3
KIND_OTHERS = 4
KIND_TEXTS = ("TXT_KEY_MENFOLK_BUY_SHIPS", "TXT_KEY_MENFOLK_BUY_SOLDIERS", "TXT_KEY_MENFOLK_BUY_FIELD", "TXT_KEY_MENFOLK_BUY_CRAFT", "TXT_KEY_MENFOLK_BUY_OTHERS")

AMOUNTS = (1, 2, 5, 10)
COLUMNS = 3
ROOT = "MenfolkBuy"
ART = "Art/Interface/Screens/City_Management/Menfolk_"

GOLD = u"255,215,110"
LIGHT = u"235,225,200"
DIM = u"130,120,105"

class BuyWindow:
	def __init__(self, iPlace):
		self.iPlace = iPlace
		self.bOpen = False
		self.iKind = -1
		self.iUnit = -1
		self.aszWidgets = []

	# the price of the next one, -1 if it is not for sale. The same rules as in the old list
	def getPrice(self, player, iUnit):
		if self.iPlace == AFRICA:
			return player.getAfricaUnitBuyPrice(iUnit)
		elif self.iPlace == PORT_ROYAL:
			return player.getPortRoyalUnitBuyPrice(iUnit)
		iPrice = player.getEuropeUnitBuyPrice(iUnit)
		if iPrice >= 0 and gc.getUnitInfo(iUnit).getGameYearAvailable() + gc.getGame().getTeamRank(player.getTeam()) - 1 > gc.getGame().getGameTurnYear():
			return -1
		return iPrice

	# what the price would be if iBought units of this kind had been bought before (CvPlayer::getEuropeUnitBuyPrice and the others)
	def getPriceAfter(self, player, iUnit, iBought):
		info = gc.getUnitInfo(iUnit)
		if self.iPlace == AFRICA:
			iBase, iIncrease = info.getAfricaCost(), info.getAfricaCostIncrease()
		elif self.iPlace == PORT_ROYAL:
			iBase, iIncrease = info.getPortRoyalCost(), info.getPortRoyalCostIncrease()
		else:
			iBase, iIncrease = info.getEuropeCost(), info.getEuropeCostIncrease()
		iPrice = min(iBase + iBought * iIncrease, iBase * 2)
		iPrice = iPrice * gc.getGameSpeedInfo(gc.getGame().getGameSpeedType()).getTrainPercent() / 100
		iPrice = iPrice * gc.getEraInfo(gc.getGame().getStartEra()).getTrainPercent() / 100
		for iTrait in range(gc.getNumTraitInfos()):
			if player.hasTrait(iTrait):
				trait = gc.getTraitInfo(iTrait)
				if self.iPlace == AFRICA:
					iDiscount = trait.getRecruitPriceDiscountAfrica()
				elif self.iPlace == PORT_ROYAL:
					iDiscount = trait.getRecruitPriceDiscountPortRoyal()
				else:
					iDiscount = trait.getRecruitPriceDiscount()
				iPrice = iPrice * max(0, 100 - iDiscount) / 100
		return iPrice

	# the prices of the next units, the first one is the price of today
	def getPrices(self, player, iUnit, iAmount):
		iPrice = self.getPrice(player, iUnit)
		iBought = 0
		while iBought < 60 and self.getPriceAfter(player, iUnit, iBought) != iPrice:
			iBought += 1
		if iBought >= 60: # (not a price which can be explained here)
			return [iPrice] * iAmount
		return [self.getPriceAfter(player, iUnit, iBought + i) for i in range(iAmount)]

	def getKind(self, iUnit):
		info = gc.getUnitInfo(iUnit)
		if info.getDomainType() == DomainTypes.DOMAIN_SEA:
			return KIND_SHIPS
		if info.getDefaultUnitAIType() in (UnitAITypes.UNITAI_OFFENSIVE, UnitAITypes.UNITAI_DEFENSIVE, UnitAITypes.UNITAI_COUNTER):
			return KIND_SOLDIERS
		if info.getDefaultUnitAIType() != UnitAITypes.UNITAI_COLONIST: # settlers, pioneers, missionaries, traders, scouts and supplies
			return KIND_OTHERS
		# the goods he is good at, and whether they are made on the land or in a building
		iKind = KIND_OTHERS
		for iProfession in range(gc.getNumProfessionInfos()):
			profession = gc.getProfessionInfo(iProfession)
			for i in range(profession.getNumYieldsProduced()):
				iYield = profession.getYieldsProduced(i)
				if iYield < 0:
					continue
				if profession.isWorkPlot():
					if info.getYieldModifier(iYield) > 0 or info.getYieldChange(iYield) > 0:
						iKind = KIND_FIELD
				elif info.getYieldModifier(iYield) > 0 and (gc.getYieldInfo(iYield).isCargo() or iYield == YieldTypes.YIELD_HAMMERS):
					return KIND_CRAFT # (some craftsmen are also a little better on the land)
		return iKind

	# kind -> [(name, unit, price)]
	def getUnits(self, player):
		aUnits = {}
		civilization = gc.getCivilizationInfo(player.getCivilizationType())
		for iClass in range(gc.getNumUnitClassInfos()):
			iUnit = civilization.getCivilizationUnits(iClass)
			if iUnit < 0:
				continue
			iPrice = self.getPrice(player, iUnit)
			if iPrice >= 0:
				aUnits.setdefault(self.getKind(iUnit), []).append((gc.getUnitInfo(iUnit).getDescription(), iUnit, iPrice))
		for iKind in aUnits.keys():
			if iKind in (KIND_SHIPS, KIND_SOLDIERS):
				aSorted = [(iPrice, szName, iUnit) for szName, iUnit, iPrice in aUnits[iKind]]
				aSorted.sort()
				aUnits[iKind] = [(szName, iUnit, iPrice) for iPrice, szName, iUnit in aSorted]
			else:
				aUnits[iKind].sort()
		return aUnits

	def name(self, szName):
		szName = ROOT + szName
		self.aszWidgets.append(szName)
		return szName

	def text(self, screen, szText, szColor, iSize, iAlign, iX, iY):
		szName = self.name("Text" + str(len(self.aszWidgets)))
		screen.setLabelAt(szName, ROOT, u"<font=%d><color=%s>%s</color></font>" % (iSize, szColor, szText), iAlign, iX, iY, 0, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)

	def picture(self, screen, szArt, iX, iY, iW, iH):
		szName = self.name("Art" + str(len(self.aszWidgets)))
		screen.addDDSGFCAt(szName, ROOT, szArt, iX, iY, iW, iH, WidgetTypes.WIDGET_GENERAL, -1, -1, False)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)

	# a box which can be clicked, with a light edge if it is chosen
	def button(self, screen, bChosen, iX, iY, iW, iH, iAction, iData):
		szEdge = "shade.dds"
		if bChosen:
			szEdge = "edge.dds"
		self.picture(screen, ART + szEdge, iX, iY, iW, iH)
		screen.setImageButtonAt(self.name("Button" + str(len(self.aszWidgets))), ROOT, ART + "panel.dds", iX + 1, iY + 1, iW - 2, iH - 2, WidgetTypes.WIDGET_GENERAL, iAction, iData)

	def remove(self, screen):
		self.aszWidgets.reverse()
		for szName in self.aszWidgets:
			screen.deleteWidget(szName)
		self.aszWidgets = []

	def open(self, screen, player):
		self.bOpen = True
		self.draw(screen, player)

	def close(self, screen):
		self.bOpen = False
		self.remove(screen)

	def reset(self): # (the screen is opened: its widgets are gone)
		self.bOpen = False
		self.aszWidgets = []

	def draw(self, screen, player):
		self.remove(screen)
		if not self.bOpen:
			return
		aUnits = self.getUnits(player)
		aKinds = aUnits.keys()
		aKinds.sort()
		if len(aKinds) == 0:
			self.bOpen = False
			return
		if self.iKind not in aKinds:
			self.iKind = aKinds[0]
		aShown = aUnits[self.iKind]
		if self.iUnit not in [aUnit[1] for aUnit in aShown]:
			self.iUnit = aShown[0][1]

		iScreenW = screen.getXResolution()
		iScreenH = screen.getYResolution()
		iW = min(iScreenW - 20, max(1000, iScreenW * 72 / 100))
		iH = min(iScreenH - 60, max(560, iScreenH * 70 / 100))
		iX = (iScreenW - iW) / 2
		iY = max(45, (iScreenH - iH) / 3)
		iGap = 10
		iTop = 40
		iTabH = 32
		iRightW = iW * 32 / 100
		iListW = iW - iRightW - iGap * 3

		# a click beside the window closes it
		screen.addPanel(self.name("Around"), u"", u"", True, False, 0, 0, iScreenW, iScreenH, PanelStyles.PANEL_STYLE_EMPTY, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setImageButtonAt(self.name("AroundButton"), ROOT + "Around", "", 0, 45, iScreenW, iScreenH - 45, WidgetTypes.WIDGET_GENERAL, CLOSE, -1)
		screen.addPanel(self.name(""), u"", u"", True, False, iX, iY, iW, iH, PanelStyles.PANEL_STYLE_EMPTY, WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.picture(screen, ART + "edge.dds", 0, 0, iW, iH)
		# (this one takes the clicks between the buttons, so that they do not close the window)
		screen.setImageButtonAt(self.name("Back"), ROOT, ART + "panel.dds", 2, 2, iW - 4, iH - 4, WidgetTypes.WIDGET_GENERAL, -1, -1)

		self.text(screen, localText.getText("TXT_KEY_PURCHASE_EUROPE_UNIT", ()), GOLD, 4, CvUtil.FONT_LEFT_JUSTIFY, iGap + 4, 10)
		self.text(screen, localText.getText("TXT_KEY_FINANCIAL_ADVISOR_TREASURY", (player.getGold(), )), LIGHT, 3, CvUtil.FONT_RIGHT_JUSTIFY, iW - 60, 12)
		self.button(screen, False, iW - iGap - 28, 8, 28, 28, CLOSE, -1)
		self.text(screen, u"X", GOLD, 3, CvUtil.FONT_CENTER_JUSTIFY, iW - iGap - 14, 12)

		# the kinds
		iTabW = iListW / len(aKinds)
		for i in range(len(aKinds)):
			iKind = aKinds[i]
			szColor = LIGHT
			if iKind == self.iKind:
				szColor = GOLD
			self.button(screen, iKind == self.iKind, iGap + i * iTabW, iTop, iTabW - 4, iTabH, TAB, iKind)
			self.text(screen, localText.getText(KIND_TEXTS[iKind], ()), szColor, 3, CvUtil.FONT_CENTER_JUSTIFY, iGap + i * iTabW + iTabW / 2, iTop + 7)

		# the units: every one with its icon, name and price
		iListY = iTop + iTabH + 8
		iRows = (len(aShown) + COLUMNS - 1) / COLUMNS
		iRowH = min(56, (iH - iListY - iGap) / max(1, iRows))
		iColumnW = iListW / COLUMNS
		iIcon = iRowH - 8
		for i in range(len(aShown)):
			szName, iUnit, iPrice = aShown[i]
			iCellX = iGap + (i / iRows) * iColumnW # from top to bottom, then the next column
			iCellY = iListY + (i % iRows) * iRowH
			szColor = LIGHT
			if iPrice > player.getGold():
				szColor = DIM
			elif iUnit == self.iUnit:
				szColor = GOLD
			self.button(screen, iUnit == self.iUnit, iCellX, iCellY, iColumnW - 4, iRowH - 3, SELECT, iUnit)
			self.picture(screen, player.getUnitButton(iUnit), iCellX + 4, iCellY + 3, iIcon, iIcon)
			self.text(screen, szName, szColor, 2, CvUtil.FONT_LEFT_JUSTIFY, iCellX + iIcon + 10, iCellY + iRowH / 2 - 18)
			self.text(screen, u"%d%c" % (iPrice, CyGame().getSymbolID(FontSymbols.GOLD_CHAR)), szColor, 2, CvUtil.FONT_LEFT_JUSTIFY, iCellX + iIcon + 10, iCellY + iRowH / 2 - 2)

		# the chosen unit
		info = gc.getUnitInfo(self.iUnit)
		iRightX = iW - iRightW - iGap
		iBuyH = 34
		iBuyY = iH - iGap - iBuyH * 2 - 6
		self.picture(screen, ART + "shade.dds", iRightX, iTop, iRightW, iBuyY - iTop - 8)
		self.text(screen, info.getDescription(), GOLD, 3, CvUtil.FONT_CENTER_JUSTIFY, iRightX + iRightW / 2, iTop + 8)
		iPictureH = (iBuyY - iTop) * 52 / 100
		iPictureW = iPictureH / 2
		if info.getDomainType() == DomainTypes.DOMAIN_SEA:
			iPictureW = iPictureH * 4 / 7
		iStyle = gc.getCivilizationInfo(player.getCivilizationType()).getUnitArtStyleType()
		szPicture = info.getUnitArtStylesArtInfo(0, info.getDefaultProfession(), iStyle).getFullLengthIcon()
		if szPicture:
			self.picture(screen, szPicture, iRightX + (iRightW - iPictureW) / 2, iTop + 32, iPictureW, iPictureH)
		iHelpY = iTop + 36 + iPictureH
		screen.addMultilineText(self.name("Help"), u"<font=2>" + CyGameTextMgr().getUnitHelp(self.iUnit, False, False, None) + u"</font>", iX + iRightX + 6, iY + iHelpY, iRightW - 12, iBuyY - iHelpY - 12, WidgetTypes.WIDGET_GENERAL, -1, -1, CvUtil.FONT_LEFT_JUSTIFY)

		# one or more of it at once
		aiPrices = self.getPrices(player, self.iUnit, AMOUNTS[-1])
		iBuyW = iRightW / 2
		for i in range(len(AMOUNTS)):
			iTotal = 0
			for iPrice in aiPrices[:AMOUNTS[i]]:
				iTotal += iPrice
			iBuyX = iRightX + (i % 2) * iBuyW
			iThisY = iBuyY + (i / 2) * (iBuyH + 4)
			szColor = GOLD
			iAmount = AMOUNTS[i]
			if iTotal > player.getGold():
				szColor = DIM
				iAmount = 0
			self.button(screen, iAmount > 0, iBuyX, iThisY, iBuyW - 4, iBuyH, BUY, iAmount)
			self.text(screen, localText.getText("TXT_KEY_MENFOLK_BUY_AMOUNT", (AMOUNTS[i], iTotal)), szColor, 3, CvUtil.FONT_CENTER_JUSTIFY, iBuyX + iBuyW / 2 - 2, iThisY + 8)

	# True if the click was for this window
	def handleClick(self, screen, player, inputClass):
		if not self.bOpen or inputClass.getButtonType() != WidgetTypes.WIDGET_GENERAL:
			return False
		iAction = inputClass.getData1()
		iData = inputClass.getData2()
		if iAction == TAB:
			self.iKind = iData
			self.draw(screen, player)
		elif iAction == SELECT:
			self.iUnit = iData
			self.draw(screen, player)
		elif iAction == CLOSE:
			self.close(screen)
		elif iAction == BUY:
			eAction = PlayerActionTypes.PLAYER_ACTION_BUY_EUROPE_UNIT
			if self.iPlace == AFRICA:
				eAction = PlayerActionTypes.PLAYER_ACTION_BUY_AFRICA_UNIT
			elif self.iPlace == PORT_ROYAL:
				eAction = PlayerActionTypes.PLAYER_ACTION_BUY_PORT_ROYAL_UNIT
			for i in range(iData):
				CyMessageControl().sendPlayerAction(player.getID(), eAction, self.iUnit, -1, -1)
		else:
			return False
		return True

	def getHelp(self, player, iData1, iData2):
		if not self.bOpen:
			return None
		if iData1 == SELECT:
			return CyGameTextMgr().getUnitHelp(iData2, False, False, None)
		elif iData1 == CLOSE:
			return u""
		elif iData1 == BUY and iData2 == 0:
			return localText.getText("TXT_KEY_MENFOLK_BUY_NO_GOLD", ())
		elif iData1 in (TAB, BUY):
			return u""
		return None
