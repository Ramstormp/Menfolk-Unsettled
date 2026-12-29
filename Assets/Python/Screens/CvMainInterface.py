## Sid Meier's Civilization 4
## Copyright Firaxis Games 2005
##
## New TAC - Interface
## Version 1.02
## by koma13 & Fankman
##


from CvPythonExtensions import *
import CvUtil
import ScreenInput
import CvScreenEnums
import CvGoodsSort
import CvBattleSmoke # Menfolk
import CvWtpHud # Menfolk: the message panel and tooltips of Resettled
# Achievements START
import CvScreensInterface
# Achievements END
import CvEventInterface
import sys
import time
import math

# GLOBAL SYSTEM SHORTCUTS
gc = CyGlobalContext()
ArtFileMgr = CyArtFileMgr()
localText = CyTranslator()

# GLOBAL INFOCLASS COUNTS
g_NumEmphasizeInfos = 0
g_NumHurryInfos = 0
g_NumActionInfos = 0
g_eEndTurnButtonState = -1

# GLOBAL INITIALIZATION BOOLEAN
INITIALIZED = False
abandon_city_ZeroRedraw = True # TAC abandon city - Do we redraw if a pop 0 city is viewed?

# GLOBAL RESOLUTION VALUES
xResolution = -1
yResolution = -1

# GLOBAL INTERFACE FUNDAMENTAL CONSTRUCTS
FLAG_WIDTH = -1
FLAG_PERCENT_WIDTH = 8

MINI_MAP_WIDTH = -1
MINI_MAP_PERCENT_WIDTH = 30

LOWER_RIGHT_CORNER_BACKGROUND_WIDTH = MINI_MAP_WIDTH

SADDLE_HEIGHT = -1
SADDLE_HEIGHT_PERCENT = 31

LOWER_LEFT_CORNER_BACKGROUND_WIDTH = -1
LOWER_LEFT_CORNER_BACKGROUND_PERCENT_WIDTH = 22

LOWER_LEFT_CORNER_BACKGROUND_HEIGHT = -1
LOWER_LEFT_CORNER_BACKGROUND_PERCENT_HEIGHT = 25

LOWER_RIGHT_CORNER_BACKGROUND_WIDTH = -1
LOWER_RIGHT_CORNER_BACKGROUND_WIDTH_PERCENT = 19

LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT = -1
LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT_PERCENT = 10

BOTTOM_CENTER_HUD_HEIGHT = -1
BOTTOM_CENTER_HUD_PERCENT_HEIGHT = 15

TOP_CORNER_HUD_WIDTHS = -1
TOP_CORNER_HUD_PERCENT_WIDTH = 20

TOP_CORNER_HUD_HEIGHT = -1
TOP_CORNER_HUD_PERCENT_HEIGHT = 8

TOP_CENTER_HUD_HEIGHT = -1
TOP_CENTER_HUD_PERCENT_HEIGHT = 8

TOP_CENTER_HUD_WIDTH = -1
TOP_CENTER_HUD_PERCENT_WIDTH = 45

CITIZEN_BAR_HEIGHT = -1
CITIZEN_BAR_PERCENT_HEIGHT = 10

CITY_TITLE_BAR_HEIGHT = -1
CITY_TITLE_BAR_PERCENT_HEIGHT = 5

TRANSPORT_AREA_HEIGHT = -1

CITIZEN_BAR_WIDTH = -1
CITIZEN_BAR_WIDTH_PERCENT = 80

STACK_BAR_HEIGHT = -1
STACK_BAR_PERCENT_HEIGHT = 2.7

EJECT_AREA_WIDTH = -1
EJECT_AREA_PERCENT_WIDTH = 6

MINI_MAP_RADIUS = -1
MINI_MAP_PERCENT_RADIUS = 31

LEFT_PLOT_LIST_EDGE = -1
LEFT_PLOT_LIST_PERCENT_EDGE = 40

RIGHT_PLOT_LIST_EDGE = -1
RIGHT_PLOT_LIST_PERCENT_EDGE = 25

MAIN_LARGE_PORTRAIT_HEIGHT = -1
MAIN_LARGE_PORTRAIT_PERCENT_HEIGHT = 22

MAIN_LARGE_PORTRAIT_WIDTH = -1
MAIL_LARGE_PORTRAIT_PERCENT_WIDTH = 10

UNIT_PORTRAIT_HEIGHT = -1
UNIT_PORTRAIT_PERCENT_HEIGHT = 15

UNIT_HEALTH_BAR_WIDTH = -1
UNIT_HEALHT_BAR_PERCENT_WIDTH = 17

CITY_VIEW_BOX_HEIGHT_AND_WIDTH = -1
CITY_VIEW_BOX_PERCENT_HEIGHT = 38
CITY_VIEW_BOX_MODIFIED_PERCENT_HEIGHT_AND_WIDTH = -1

CITY_MULTI_TAB_AREA_HEIGHT = -1
CITY_MULTI_TAB_SIZE = -1

MAP_EDGE_MARGIN_WIDTH = -1
MAP_EDGE_MARGIN_PERCENT_WIDTH = 0.7

BUILD_AREA_WIDTH = -1
BUILD_AREA_HEIGHT = -1

SMALL_BUTTON_SIZE = -1
MEDIUM_BUTTON_SIZE = -1
LARGE_BUTTON_SIZE = -1
STANDARD_FONT_SIZE = -1

ASPECT_RATIO = -1
ASPECT_ADJUSTMENT = -1

RESOURCE_TABLE_COLUMN_WIDTH = -1
RESOURCE_TABLE_MARGIN = -1

AVOID_GROWTH = -1
SHOW_ALL_YIELDS = -1

HELPTEXT_AREA_Y_MARGIN = 0
HELTTEXT_AREA_X_MARGIN = 7
HELPTEXT_AREA_MAX_WIDTH = 400
HELPTEXT_AREA_MIN_WIDTH = 150

# CITY BUILDINGS GRID MAP: position of each building of the town, set by drawTown
BUILDING_GRID = []

BUILDING_AREA_WIDTH = -1
BUILDING_AREA_HEIGHT = -1

# PANEL TOGGLE CONTROLS
BUILDING_MANAGMENT_TOGGLE = 1000
AUTOMATION_MANAGMENT_TOGGLE = 1001
MAP_MANAGMENT_TOGGLE = 1002
GO_TO_CITY = 1003

# Achievements START
ACHIEVE_ADVISOR_SCREEN_MI = 4200
# Achievements END

# R&R, Robert Surcouf VET NewCapacity Help - Start
VET_NEW_CAPACITY = 4201
# R&R, Robert Surcouf VET NewCapacity Help - End

TIMETEXT_ID = 4202
FOOD_STORAGE = 4203
# CITY HAPPINESS vs UNHAPPINESS - START
HELP_TOTAL_HAPPINESS_POSITIVE = 4301
HELP_TOTAL_HAPPINESS_NEGATIVE = 4302
HELP_TOTAL_HAPPINESS_ZERO = 4303
# CITY HAPPINESS vs UNHAPPINESS - END

NEW_HARBOUR_SYSTEM = 4304 # WTP, ray, new Harbour System - START
NEW_BARRACKS_SYSTEM = 4305 # WTP, ray, new Barracks System - START

# CRIME and LAW - START
HELP_TOTAL_LAW_POSITIVE = 4401
HELP_TOTAL_LAW_NEGATIVE = 4402
HELP_TOTAL_LAW_ZERO = 4403
# CRIME and LAW - END

BUILDING_MANAGMENT_PANEL_UP = True
BUILDING_CHANGE_MANAGMENT_PANEL_UP = False
SHIP_MANAGMENT_PANEL_UP = False
AUTOMATION_MANAGMENT_PANEL_UP = False
MAP_MANAGMENT_PANEL_UP = False
GARRISON_MANAGMENT_PANEL_UP = False
SHOW_ALL_YIELDS = False # Menfolk: the goods in stock or changing; the button next to the colony map shows all of them

# Menfolk: the views of the city screen: on the left the buildings or VIEW_ORDERS, in the box on the right the others; the first three are also the numbers of the drop zones (see the DLL)
VIEW_BUILDINGS = 0
VIEW_LAND = 1
VIEW_SHIPS = 2
# the ground in the pictures of the buildings (percent of the height, from the top): the feet of the people stand there
TOWN_PROJECT_PARTS = ["TownProject", "TownProjectBar", "TownProjectText1", "TownProjectText-1", "TownProjectText0", "TownProjectUp"]
# Menfolk: the pictures of buildings that have a faint copy in City_Management/Faint (for the building under construction)
TOWN_FAINT = ('city_buildings_rar1.dds', 'city_buildings_rar2.dds', 'city_courthouse.dds', 'jail.dds', 'oil_factory_city.dds', 'oil_trader_house_city.dds', 'oil_trader_shop_city.dds', 'potters_house.dds', 'potters_shop.dds', 'pottery.dds', 'roaster_factory.dds', 'roaster_house.dds', 'roaster_shop.dds', 'supreme_court.dds', 'tailor_house.dds', 'tailor_shop.dds', 'tailory.dds', 'town_courthouse.dds', 'village_courthouse.dds')
TOWN_FEET = {
	"city_buildings_rar1.dds,1,1": 96, "city_buildings_rar1.dds,1,2": 95, "city_buildings_rar1.dds,1,3": 85, "city_buildings_rar1.dds,1,4": 83,
	"city_buildings_rar1.dds,1,5": 89, "city_buildings_rar1.dds,1,8": 89, "city_buildings_rar1.dds,2,1": 75, "city_buildings_rar1.dds,2,2": 98,
	"city_buildings_rar1.dds,2,3": 98, "city_buildings_rar1.dds,2,4": 96, "city_buildings_rar1.dds,2,5": 98, "city_buildings_rar1.dds,2,8": 98,
	"city_buildings_rar1.dds,3,1": 82, "city_buildings_rar1.dds,3,2": 78, "city_buildings_rar1.dds,3,3": 94, "city_buildings_rar1.dds,3,4": 98,
	"city_buildings_rar1.dds,3,5": 89, "city_buildings_rar1.dds,3,6": 98, "city_buildings_rar1.dds,3,7": 94, "city_buildings_rar1.dds,3,8": 86,
	"city_buildings_rar1.dds,4,1": 91, "city_buildings_rar1.dds,4,2": 84, "city_buildings_rar1.dds,4,3": 96, "city_buildings_rar1.dds,4,4": 75,
	"city_buildings_rar1.dds,4,5": 92, "city_buildings_rar1.dds,4,8": 94, "city_buildings_rar1.dds,5,1": 77, "city_buildings_rar1.dds,5,2": 97,
	"city_buildings_rar1.dds,5,3": 83, "city_buildings_rar1.dds,5,4": 82, "city_buildings_rar1.dds,5,5": 98, "city_buildings_rar1.dds,5,8": 88,
	"city_buildings_rar1.dds,6,1": 88, "city_buildings_rar1.dds,6,2": 90, "city_buildings_rar1.dds,6,3": 89, "city_buildings_rar1.dds,6,4": 96,
	"city_buildings_rar1.dds,6,5": 89, "city_buildings_rar1.dds,6,6": 98, "city_buildings_rar1.dds,6,7": 95, "city_buildings_rar1.dds,6,8": 92,
	"city_buildings_rar1.dds,7,1": 91, "city_buildings_rar1.dds,7,2": 90, "city_buildings_rar1.dds,7,3": 94, "city_buildings_rar1.dds,7,4": 92,
	"city_buildings_rar1.dds,7,5": 88, "city_buildings_rar1.dds,7,6": 75, "city_buildings_rar1.dds,7,7": 95, "city_buildings_rar1.dds,7,8": 96,
	"city_buildings_rar1.dds,8,1": 82, "city_buildings_rar1.dds,8,2": 98, "city_buildings_rar1.dds,8,3": 94, "city_buildings_rar1.dds,8,4": 98,
	"city_buildings_rar1.dds,8,5": 86, "city_buildings_rar1.dds,8,6": 98, "city_buildings_rar1.dds,8,7": 96, "city_buildings_rar1.dds,8,8": 93,
	"city_buildings_rar2.dds,1,1": 86, "city_buildings_rar2.dds,1,2": 97, "city_buildings_rar2.dds,1,3": 85, "city_buildings_rar2.dds,1,4": 91,
	"city_buildings_rar2.dds,1,6": 85, "city_buildings_rar2.dds,1,7": 73, "city_buildings_rar2.dds,1,8": 88, "city_buildings_rar2.dds,2,1": 95,
	"city_buildings_rar2.dds,2,2": 95, "city_buildings_rar2.dds,2,3": 90, "city_buildings_rar2.dds,2,4": 83, "city_buildings_rar2.dds,2,5": 82,
	"city_buildings_rar2.dds,2,6": 96, "city_buildings_rar2.dds,2,7": 82, "city_buildings_rar2.dds,2,8": 89, "city_buildings_rar2.dds,3,1": 91,
	"city_buildings_rar2.dds,3,2": 86, "city_buildings_rar2.dds,3,3": 96, "city_buildings_rar2.dds,3,4": 85, "city_buildings_rar2.dds,3,5": 76,
	"city_buildings_rar2.dds,3,6": 89, "city_buildings_rar2.dds,3,7": 81, "city_buildings_rar2.dds,3,8": 82, "city_buildings_rar2.dds,4,1": 93,
	"city_buildings_rar2.dds,4,2": 94, "city_buildings_rar2.dds,4,3": 85, "city_buildings_rar2.dds,4,4": 82, "city_buildings_rar2.dds,4,5": 83,
	"city_buildings_rar2.dds,4,6": 97, "city_buildings_rar2.dds,4,7": 88, "city_buildings_rar2.dds,4,8": 80, "city_buildings_rar2.dds,5,1": 89,
	"city_buildings_rar2.dds,5,2": 94, "city_buildings_rar2.dds,5,3": 92, "city_buildings_rar2.dds,5,4": 92, "city_buildings_rar2.dds,5,5": 84,
	"city_buildings_rar2.dds,5,6": 96, "city_buildings_rar2.dds,5,7": 85, "city_buildings_rar2.dds,5,8": 80, "city_buildings_rar2.dds,6,1": 91,
	"city_buildings_rar2.dds,6,2": 86, "city_buildings_rar2.dds,6,3": 91, "city_buildings_rar2.dds,6,4": 95, "city_buildings_rar2.dds,6,5": 91,
	"city_buildings_rar2.dds,6,6": 92, "city_buildings_rar2.dds,6,7": 94, "city_buildings_rar2.dds,6,8": 93, "city_buildings_rar2.dds,7,1": 94,
	"city_buildings_rar2.dds,7,2": 90, "city_buildings_rar2.dds,7,3": 75, "city_buildings_rar2.dds,7,4": 85, "city_buildings_rar2.dds,7,5": 84,
	"city_buildings_rar2.dds,7,6": 84, "city_buildings_rar2.dds,7,7": 85, "city_buildings_rar2.dds,7,8": 90, "city_buildings_rar2.dds,8,1": 93,
	"city_buildings_rar2.dds,8,2": 95, "city_buildings_rar2.dds,8,3": 88, "city_buildings_rar2.dds,8,4": 82, "city_buildings_rar2.dds,8,5": 93,
	"city_buildings_rar2.dds,8,6": 92, "city_buildings_rar2.dds,8,7": 82, "city_buildings_rar2.dds,8,8": 82, "city_courthouse.dds": 78,
	"jail.dds": 81, "oil_factory_city.dds": 96, "oil_trader_house_city.dds": 88, "oil_trader_shop_city.dds": 97,
	"potters_house.dds": 94, "potters_shop.dds": 95, "pottery.dds": 97, "roaster_factory.dds": 89,
	"roaster_house.dds": 82, "roaster_shop.dds": 96, "supreme_court.dds": 75, "tailor_house.dds": 98,
	"tailor_shop.dds": 98, "tailory.dds": 98, "town_courthouse.dds": 78, "village_courthouse.dds": 82,
}
# the orders on the cards of the ships and wagons: number of the order (CvUnit::CityOrderTypes), its button
SHIP_ORDER_FIRST = 10
SHIP_ORDER_MARGIN = 15 # (percent: the round buttons have an empty margin, which may lie over the next one)
NOTICE_LINE = 40123 # Menfolk: data 1 of a message that waits for a click (data 2: which one)
NOTICE_PLACE = 40124 # and of the picture before it, which shows the place
NOTICE_ALL = 40125
NOTICES_SHOWN = 7
SOLDIER_PAY = 40121 # Menfolk: data 1 of the text that pays the soldiers
CROWN_DEBT = 40122 # Menfolk: and of the one that pays the king
HERITAGE_PROMISE = 40129 # Menfolk: the promise to a people, on the city screen
SHIP_NEXT = 40120 # (the arrow on the transport button)
SHIP_ORDERS_LEFT = ((0, "unload_all_high_res.dds"), (1, "go_to_city_high_res.dds"), (2, "automate_transport_high_res.dds"))
SHIP_ORDERS_RIGHT = ((3, "sail_to_mother_high_res.dds"), (4, "sail_to_africa_high_res.dds"), (5, "sail_to_portroyal_high_res.dds"), (6, "Menfolk_overhaul.dds"))
VIEW_ORDERS = 3 # construction list, governor, city list
VIEW_BUILD = 4 # what can be built (only in the box on the right, as VIEW_LAND and VIEW_SHIPS)
VIEW_STOP_PLACING = 9
PLOT_ICONS_TOGGLE = 9050 # data 1 of the button (WIDGET_GENERAL): the harvest beside the views as boxes or as the icons of the game

# Menfolk: what is only shown in the view of the construction list, the governor and the city list
CITY_HEADINGS = ("CityHeadList", "CityHeadNeeds", "CityHeadTurns", "CityHeadWork", "CityHeadWorkTurns", "CityHeadQueue", "CityLandHeadList", "CityLandHeadNeeds", "CityLandHeadTurns", "CityLandHeadWork", "CityMarketHeadGood", "CityMarketHeadStored", "CityMarketHeadRate", "CityMarketHeadDemand", "CityMarketHeadSold", "CityMarketHeadPrice", "CityMarketHeadIncome", "CityMarketHeadKeep") # Menfolk
CITY_ORDER_WIDGETS = ("CityMarketTable", "CityMarketHeadGood", "CityMarketHeadStored", "CityMarketHeadRate", "CityMarketHeadDemand", "CityMarketHeadSold", "CityMarketHeadPrice", "CityMarketHeadIncome", "CityMarketHeadKeep", "CityBuildList", "CityHeadList", "CityHeadNeeds", "CityHeadTurns", "CityHeadWork", "CityHeadWorkTurns", "CityHeadQueue", "AutomateProduction", "HurryGold", "EmphasizeTable", "CityBuildQueue", "InterfaceUnitModel", "CityList", "TradeRouteText", "ImportTradeRouteText", "ExportTradeRouteText", "ImportButton", "ExportButton", "ImportLabel", "ExportLabel", "TeacherListButton", "CustomHouseButton", "DomesticMarketButton", "MapHighlightButton", "BuildHighlightButton", "GovernorHighlightButton", "_FXS_Screen_Bogus_Minimap_Name")

# Menfolk: these tables are made anew when their contents change; updateMiscButtons hides them
CITY_REMADE_TABLES = ("CityMarketTable", "CityBuildList", "CityLandBuildList", "CityLandQueue")

# Menfolk: layout of the city screen: name -> (x, y, width, height), see setCityLayout
CITY = {}

# Menfolk: order of the buildings in the town; anything not listed follows at the end
TOWN_ORDER = ["BELLS", "LAW", "CROSSES", "EDUCATION", "HEALTH", "TAVERN", "PRINT", "TRADE", "DOCK", "HAMMERS", "TOOLS", "MUSKETS", "BLACK_POWDER", "HORSES", "MEAT", "BAKER", "BEER", "RUM", "WINE", "CIGARS", "SPICES", "CONFECTIONER", "ROASTER", "OIL_TRADER", "WHALE_OIL", "CLOTH", "COLOURED_CLOTH", "TAILOR", "COATS", "LEATHER", "LEATHER_PADDER", "FURNITURE", "POTTERY", "WAREHOUSE", "CORN", "MILL", "WELL", "WALLS", "DEFENSE", "TRAIN_STATION", "STATUE", "JAIL", "GRAVEYARD"]

# HIDE TYPE
HIDE_TYPE_CITY = 0
HIDE_TYPE_MAP = 1
HIDE_TYPE_GLOBAL = 2
HIDE_TYPE_ADVANCED_START = 3
HIDE_TYPE_MINI_MAP = 4
NUM_HIDE_TYPES = 5

# HIDE LEVEL
HIDE_LEVEL_OFF = 0
HIDE_LEVEL_ALL = 1
HIDE_LEVEL_HIDE = 2
HIDE_LEVEL_NORMAL = 3
HIDE_LEVEL_UBER = 4
NUM_HIDE_LEVELS = 5

# BONUS HIDE GROUPS
RESOURCE_TABLE_HIDE = (NUM_HIDE_TYPES * NUM_HIDE_LEVELS) + 1
CITIZEN_HIDE = (NUM_HIDE_TYPES * NUM_HIDE_LEVELS) + 2
ACTION_BUTTON_HIDE = (NUM_HIDE_TYPES * NUM_HIDE_LEVELS) + 3

# EMPHASIZE DATA
EMPHASIZEYIELDS = []

# INIT MASTER HIDE LIST
MasterHideList = []
for i in range(NUM_HIDE_TYPES):
	SubList = []
	for j in range(NUM_HIDE_LEVELS):
		SubSubList = []
		SubList.append(SubSubList)
	MasterHideList.append(SubList)

# PLOT LIST BUTTONS
NUM_PLOT_LIST_BUTTONS = 1

# GLOBE LAYER OPTION POSITIONING
iGlobeLayerOptionsY_Minimal = 38 # distance from bottom edge
iGlobeLayerOptionHeight = 24

g_pSelectedUnit = 0

class CvMainInterface(CvWtpHud.CvWtpHud):
	"Main Interface Screen"
	bExtraFailed = False

	BUTTON_TERRITORIAL_INFLUENCE = 750
	BUTTON_AUTO_ASSIGN_TARGET = 755 # WTP: city screen: the colony takes colonists of the job automation
	iCityView = 0 # Menfolk: city screen: the view shown (VIEW_...)
	iHeldUnit = -1 # Menfolk: city screen: the colonist the player is placing
	iHeldCity = -1
	iWaitingShown = 0
	bPlaced = False # Menfolk: this colonist has got a place already and can still be moved
	iShownShip = -1 # Menfolk: the ship on the transport button
	tNoticesKey = None # Menfolk: the messages that wait for a click, as last drawn
	aszNotices = []
	dTownAbove = {}
	dTownPeople = {} # Menfolk: height of the people in front of a building
	iTownMarket = -1 # Menfolk: the building slot of the market
	iNextShip = -1
	aszShipParts = [] # Menfolk: what is drawn for the ships in the transport view
	iShownCargo = 0
	tShownCenter = None # Menfolk: the harvest drawn on the plot of the city
	tShownHold = () # Menfolk: what the transport square has drawn on board: (unit, amount)
	iRedrawIn = 0 # Menfolk: frames until the city is drawn again after loading a ship
	dTownGoods = {} # Menfolk: building slot -> goods made there
	dTown = {} # Menfolk: building slot -> building of the city
	tMapDrawn = None # Menfolk: position of the colony map when its buttons were placed, and in the last frame
	tMapSeen = None
	dZoomFactor = {} # Menfolk: size of the map -> correction of the camera distance, measured on the screen
	iZoomSize = -1 # Menfolk: the size of the map the camera is set for, the plot size measured before that, and the frames since then
	iZoomBefore = -1
	iZoomWait = 0
	iRightBox = VIEW_LAND # Menfolk: the box on the right of the city screen: the plots (VIEW_LAND), VIEW_BUILD or VIEW_SHIPS
	aiLandCells = [] # Menfolk: the plots drawn in that box: (plot, x, y, size, worker or -1)
	bHeldLand = False # Menfolk: the colonist being placed goes to a plot, not to a building
	bPlotIcons = False # Menfolk: the harvest beside the views: the icons the game draws on the map, or (False) boxes with one large icon
	bCameraFixed = False # Menfolk: the game does not move the camera while a city is open: then the box has pictures of the terrain
	bLookAgain = False # Menfolk: the camera has to be told to take the new distance
	iLookWay = 0 # Menfolk: the way to tell it that worked (see lookAtCity), and the attempts since the size of the map changed
	iLookTries = 0
	iZoomTries = 0
	iZoomMeasured = -1
	tDropped = None # Menfolk: what was dropped on the button of a view: (view, unit or -1)
	dHideNames = {} # Menfolk: what updateCitizenButtons, updateSelectionButtons and the goods table hide before they draw anew
	tTownKey = None # Menfolk: the buildings the town is laid out for
	tGoodsKey = None # Menfolk: the goods the table is laid out for
	dGoodsBack = {} # Menfolk: shadow of a number in the goods bar -> its text
	# WTP: the elements of the production bar of a building (icon, text) and the building slot they belong to (the bar itself is named ProductionBox + slot)
	dBarSpecial = {}
	BUTTON_BUILDING_UPGRADE_CLOSE = 760 # WTP: building upgrade panel of the city screen: close

	def numPlotListButtons( self ):
		return NUM_PLOT_LIST_BUTTONS

	# Adds the Widget to a list for hiding and unhiding as the screen updates
	def appendtoHideState( self, screen, Name, Type, Level ):
		global MasterHideList
		screen.hide(Name)
		MasterHideList[Type][Level].append(Name)

	# Menfolk: the hide lists of the game keep the widget and not its name. When a widget is made anew (a table, a bar with another width)
	# the list still has the old one, and that is a C++ exception. So everything is hidden and shown by its name
	def hideNames( self, screen, aszNames ):
		for szName in aszNames:
			screen.hide(szName)

	# Shows Widgets of the specified Type at and above a particular Hiding level
	def SetHideState( self, screen, Type, Level ):

		for T in range(NUM_HIDE_TYPES):
			if T != Type:
				for L in range(NUM_HIDE_LEVELS):
					self.hideNames(screen, MasterHideList[T][L])

		for T in range(NUM_HIDE_TYPES):
			if T == Type:
				for L in range(NUM_HIDE_LEVELS):
					if (L > Level):
						self.hideNames(screen, MasterHideList[T][L])
					else:
						for szName in MasterHideList[T][L]:
							screen.show(szName)

	# Sets Global screen construct values based on our Resolution
	def SetGlobals ( self, screen ):

	# GET RESOLUTION
		global xResolution
		global yResolution

		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

	# ADJUST FOR RESOLUTION
		global FLAG_WIDTH
		FLAG_WIDTH = int((FLAG_PERCENT_WIDTH * xResolution) / 100)

		global MINI_MAP_WIDTH
		MINI_MAP_WIDTH = int((MINI_MAP_PERCENT_WIDTH * xResolution) / 100)

		global SADDLE_HEIGHT
		SADDLE_HEIGHT = int((SADDLE_HEIGHT_PERCENT * yResolution) / 100)

		global MINIMAP_HEIGHT
		MINIMAP_HEIGHT = SADDLE_HEIGHT - 5

		global LOWER_RIGHT_CORNER_BACKGROUND_WIDTH
		LOWER_RIGHT_CORNER_BACKGROUND_WIDTH = int((LOWER_RIGHT_CORNER_BACKGROUND_WIDTH_PERCENT * xResolution) / 100)

		global LOWER_LEFT_CORNER_BACKGROUND_WIDTH
		LOWER_LEFT_CORNER_BACKGROUND_WIDTH = int((LOWER_LEFT_CORNER_BACKGROUND_PERCENT_WIDTH * xResolution) / 100)

		global LOWER_LEFT_CORNER_BACKGROUND_HEIGHT
		LOWER_LEFT_CORNER_BACKGROUND_HEIGHT = int((LOWER_LEFT_CORNER_BACKGROUND_PERCENT_HEIGHT * yResolution) / 100)

		global LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT
		LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT = int((LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT_PERCENT * yResolution) / 100)

		global BOTTOM_CENTER_HUD_HEIGHT
		BOTTOM_CENTER_HUD_HEIGHT = int((BOTTOM_CENTER_HUD_PERCENT_HEIGHT * yResolution) / 100)

		global TOP_CORNER_HUD_WIDTHS
		TOP_CORNER_HUD_WIDTHS = int((TOP_CORNER_HUD_PERCENT_WIDTH * xResolution) / 100)

		global TOP_CORNER_HUD_HEIGHT
		TOP_CORNER_HUD_HEIGHT = int((TOP_CORNER_HUD_PERCENT_HEIGHT * yResolution) / 100)

		global TOP_CENTER_HUD_HEIGHT
		TOP_CENTER_HUD_HEIGHT = int((TOP_CENTER_HUD_PERCENT_HEIGHT * yResolution) / 100)

		global TOP_CENTER_HUD_WIDTH
		TOP_CENTER_HUD_WIDTH = max(400, int((TOP_CENTER_HUD_PERCENT_WIDTH * xResolution) / 100))

		global CITY_TITLE_BAR_HEIGHT
		CITY_TITLE_BAR_HEIGHT = int((CITY_TITLE_BAR_PERCENT_HEIGHT * yResolution) / 100)

		global CITIZEN_BAR_HEIGHT
		CITIZEN_BAR_HEIGHT = int((CITIZEN_BAR_PERCENT_HEIGHT * yResolution) / 100)

		global STACK_BAR_HEIGHT
		STACK_BAR_HEIGHT = int((STACK_BAR_PERCENT_HEIGHT * yResolution) / 100)

		global EJECT_AREA_WIDTH
		EJECT_AREA_WIDTH = int((EJECT_AREA_PERCENT_WIDTH * xResolution) / 100)

		global MINI_MAP_RADIUS
		MINI_MAP_RADIUS = int((MINI_MAP_PERCENT_RADIUS * xResolution) / 100)

		global LEFT_PLOT_LIST_EDGE
		LEFT_PLOT_LIST_EDGE = int((LEFT_PLOT_LIST_PERCENT_EDGE * xResolution) / 100)

		global RIGHT_PLOT_LIST_EDGE
		RIGHT_PLOT_LIST_EDGE = int((RIGHT_PLOT_LIST_PERCENT_EDGE * xResolution) / 100)

		global MAIN_LARGE_PORTRAIT_HEIGHT
		MAIN_LARGE_PORTRAIT_HEIGHT = int((MAIN_LARGE_PORTRAIT_PERCENT_HEIGHT * yResolution) / 100)

		global MAIN_LARGE_PORTRAIT_WIDTH
		MAIN_LARGE_PORTRAIT_WIDTH = int((MAIL_LARGE_PORTRAIT_PERCENT_WIDTH * xResolution) / 100)

		global UNIT_PORTRAIT_HEIGHT
		UNIT_PORTRAIT_HEIGHT = int((UNIT_PORTRAIT_PERCENT_HEIGHT * yResolution) / 100)

		global UNIT_HEALTH_BAR_WIDTH
		UNIT_HEALTH_BAR_WIDTH = int((UNIT_HEALHT_BAR_PERCENT_WIDTH * xResolution) / 100)

		global SMALL_BUTTON_SIZE
		global MEDIUM_BUTTON_SIZE
		global LARGE_BUTTON_SIZE
		global STANDARD_FONT_SIZE

		if xResolution > 1600 and yResolution > 1024:
			SMALL_BUTTON_SIZE = 36
			MEDIUM_BUTTON_SIZE = 42
			LARGE_BUTTON_SIZE =	48
			STANDARD_FONT_SIZE = 4
		elif xResolution > 1280 and yResolution > 800:
			SMALL_BUTTON_SIZE = 32
			MEDIUM_BUTTON_SIZE = 36
			LARGE_BUTTON_SIZE = 40
			STANDARD_FONT_SIZE = 3
		else:
			SMALL_BUTTON_SIZE = 24
			MEDIUM_BUTTON_SIZE = 32
			LARGE_BUTTON_SIZE = 36
			STANDARD_FONT_SIZE = 3

		global ASPECT_RATIO
		ASPECT_RATIO = xResolution / yResolution

		global ASPECT_ADJUSTMENT
		ASPECT_ADJUSTMENT = ((float(xResolution) / float(yResolution)) * 3.0) / 4.0

		AspectAdjustment = 1 - ((1 - ASPECT_ADJUSTMENT) / 3)
		global CITY_VIEW_BOX_MODIFIED_PERCENT_HEIGHT_AND_WIDTH
		CITY_VIEW_BOX_MODIFIED_PERCENT_HEIGHT_AND_WIDTH = int(CITY_VIEW_BOX_PERCENT_HEIGHT * AspectAdjustment)

		global MAP_EDGE_MARGIN_WIDTH
		MAP_EDGE_MARGIN_WIDTH = int((MAP_EDGE_MARGIN_PERCENT_WIDTH * xResolution) / 100)

		global CITY_VIEW_BOX_HEIGHT_AND_WIDTH
		CITY_VIEW_BOX_HEIGHT_AND_WIDTH = int((CITY_VIEW_BOX_MODIFIED_PERCENT_HEIGHT_AND_WIDTH * yResolution) / 100)

		global CITIZEN_BAR_WIDTH
		CITIZEN_BAR_WIDTH = int((CITIZEN_BAR_WIDTH_PERCENT * (xResolution - CITY_VIEW_BOX_HEIGHT_AND_WIDTH)) / 100)

		global BUILD_AREA_WIDTH
		BUILD_AREA_WIDTH = int(((100 - CITIZEN_BAR_WIDTH_PERCENT) * (xResolution - CITY_VIEW_BOX_HEIGHT_AND_WIDTH )) / 100)

		global BUILD_AREA_HEIGHT
		BUILD_AREA_HEIGHT = CITY_VIEW_BOX_HEIGHT_AND_WIDTH - STACK_BAR_HEIGHT

		global BUILDING_AREA_WIDTH
		BUILDING_AREA_WIDTH = int(CITIZEN_BAR_WIDTH - (STACK_BAR_HEIGHT * 2))

		global BUILDING_AREA_HEIGHT
		BUILDING_AREA_HEIGHT = yResolution - BOTTOM_CENTER_HUD_HEIGHT - STACK_BAR_HEIGHT - CITY_TITLE_BAR_HEIGHT

		global TRANSPORT_AREA_HEIGHT
		TRANSPORT_AREA_HEIGHT = (yResolution - BOTTOM_CENTER_HUD_HEIGHT - CITY_TITLE_BAR_HEIGHT - CITY_VIEW_BOX_HEIGHT_AND_WIDTH) / 2

		global TRANSPORT_AREA_WIDTH
		TRANSPORT_AREA_WIDTH = (xResolution - CITIZEN_BAR_WIDTH) * 7 / 10

		global CITY_MULTI_TAB_AREA_HEIGHT
		CITY_MULTI_TAB_AREA_HEIGHT = ((yResolution - BOTTOM_CENTER_HUD_HEIGHT - CITY_TITLE_BAR_HEIGHT - CITY_VIEW_BOX_HEIGHT_AND_WIDTH) / 2) - (STACK_BAR_HEIGHT * 3 / 2)

		global CITY_MULTI_TAB_SIZE
		CITY_MULTI_TAB_SIZE = (TRANSPORT_AREA_HEIGHT - STACK_BAR_HEIGHT - MAP_EDGE_MARGIN_WIDTH) / 3

		global RIGHT_PANEL_WIDTH
		RIGHT_PANEL_WIDTH = LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 6 / 5

		global MINIMAP_WIDTH
		MINIMAP_WIDTH = MINIMAP_HEIGHT * 87 / 100

		global UPPER_SADDLE_HEIGHT
		UPPER_SADDLE_HEIGHT = SADDLE_HEIGHT * 29 / 56

		global LOWER_SADDLE_HEIGHT
		LOWER_SADDLE_HEIGHT = SADDLE_HEIGHT * 28 / 100

		global DOMESTIC_ADVISOR_HEIGHT
		DOMESTIC_ADVISOR_HEIGHT = yResolution * 69 / 100

		global DOMESTIC_ADVISOR_SPACE
		DOMESTIC_ADVISOR_SPACE = yResolution - DOMESTIC_ADVISOR_HEIGHT

		global BOTTOM_BUTTON_SIZE
		BOTTOM_BUTTON_SIZE = (BUILD_AREA_WIDTH - (STACK_BAR_HEIGHT * 3 / 2)) / 4

		global BUILDING_GRID
		BUILDING_GRID = []
		for iSpecial in range(gc.getNumSpecialBuildingInfos()):
			BUILDING_GRID.append([0, 0, 0, 1, 0])

		self.setCityLayout()

		global AVOID_GROWTH
		for iEmphasize in range(gc.getNumEmphasizeInfos()):
			if gc.getEmphasizeInfo(iEmphasize).isAvoidGrowth():
				AVOID_GROWTH = iEmphasize
				break

	# EMPHASIZE YIELDS
		global EMPHASIZEYIELDS
		EMPHASIZEYIELDS = []
		for iYield in range(YieldTypes.NUM_YIELD_TYPES):
			for iEmp in range(gc.getNumEmphasizeInfos()):
				if gc.getEmphasizeInfo(iEmp).getYieldChange(iYield) != 0:
					EMPHASIZEYIELDS.append(iYield)
					break

	# LAST CACHED UNITS COUNT
		global LAST_CACHED_GARRISON_UNITS_COUNT
		LAST_CACHED_GARRISON_UNITS_COUNT = 0

		global LAST_CACHED_TRANSPORT_UNITS_COUNT
		LAST_CACHED_TRANSPORT_UNITS_COUNT = 0

	# SET INITIALIZATION
		global INITIALIZED
		INITIALIZED = True

		global HELPTEXT_AREA_Y_MARGIN
		if gc.getGame().isOption(GameOptionTypes.GAMEOPTION_NO_MORE_VARIABLES_HIDDEN):
			HELPTEXT_AREA_Y_MARGIN = 40
		elif yResolution<800:
			HELPTEXT_AREA_Y_MARGIN = 10
		else:
			HELPTEXT_AREA_Y_MARGIN = 0

	# Menfolk: the bar of the rebels ends at the same place, but is shorter while the promise to a people stands before it
	def drawRebelBar( self, screen, iWidth ):
		if iWidth == self.iRebelWidth:
			return
		self.iRebelWidth = iWidth
		iX, iY, iFull, iHeight = CITY["Rebel"]
		iX += iFull - iWidth
		screen.addStackedBarGFC("RebelBar", iX, iY, iWidth, iHeight, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_HELP_REBEL, 1, -1 )
		screen.setStackedBarColors("RebelBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_BLUE)
		screen.setStackedBarColors("RebelBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_BLUE)
		screen.setStackedBarColors("RebelBar", InfoBarTypes.INFOBAR_RATE_EXTRA, ColorTypes.COLOR_EMPTY)
		screen.setStackedBarColors("RebelBar", InfoBarTypes.INFOBAR_EMPTY, ColorTypes.COLOR_EMPTY)

		screen.addPanel("RebelBarFrame", u"", u"", True, False, iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_HELP_REBEL, 1, -1 )
		screen.addDrawControl("RebelBarFrame", ArtFileMgr.getInterfaceArtInfo("INTERFACE_REBEL_PROGRESS_BAR").getPath(), iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_HELP_REBEL, 1, -1 )

		screen.setLabelAt("RebelText", "RebelBar", "", CvUtil.FONT_CENTER_JUSTIFY, iWidth / 2, 0, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )

	# Menfolk: what was promised to a people of the settlement and the turns left, in the strip between the two bars
	def drawPromise( self, screen, pCity ):
		iTurns = pCity.getPromiseTurns()
		iX, iY, iFull, iHeight = CITY["Rebel"]
		if iTurns <= 0:
			self.drawRebelBar(screen, iFull)
			screen.hide("PromiseText")
			return
		iSlot = iFull * 55 / 100
		self.drawRebelBar(screen, iFull - iSlot)
		szColor = "255,225,140"
		if iTurns <= 5:
			szColor = "255,110,90"
		for iForm, iSize in ((0, 0), (0, -1), (1, 0), (1, -1)): # the longest that has room
			szText = self.setFontSize(u"<color=" + szColor + u">" + pCity.getPromiseText(iForm) + u"</color>", iSize)
			if CyInterface().determineWidth(szText) <= iSlot - 12:
				break
		screen.setText("PromiseText", "Background", szText, CvUtil.FONT_CENTER_JUSTIFY, iX + iSlot / 2 - 3, iY + iHeight / 8, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, HERITAGE_PROMISE, -1)
		screen.show("PromiseText")

	# Wraps <Font> tags around text
	def setFontSize( self, Text, relativeSize ):
		size = STANDARD_FONT_SIZE + relativeSize
		if size > 4:
			size = 4
		return "<font=" + str(size) + ">" + Text + "</font>"

	# Menfolk: the areas of the city screen. All boxes stand on one grid with the same small gap between them. Below the title a strip with
	# the bars and buttons, at the bottom the goods. Between them the large area (the buildings on the scroll, or
	# the map, or ships, or orders), and on the right a column that is the same in every view: the land around the city, the garrison and the transports
	def setCityLayout( self ):
		iGap = max(4, xResolution / 266)
		iTop = CITY_TITLE_BAR_HEIGHT + 2
		iStripHeight = STACK_BAR_HEIGHT * 3 / 2 + 4
		iMainY = iTop + iStripHeight + iGap
		iBandHeight = yResolution * 18 / 100
		iBandY = yResolution - iGap - iBandHeight
		iMainHeight = iBandY - iGap - iMainY
		iColumn = min(xResolution * 31 / 100, iMainHeight * 75 / 100)
		iColumnX = xResolution - iGap - iColumn
		iMainWidth = iColumnX - iGap * 2

		CITY["Strip"] = (iGap, iTop, xResolution - iGap * 2, iStripHeight)
		CITY["View"] = (0, CITY_TITLE_BAR_HEIGHT, xResolution, iBandY - iGap - CITY_TITLE_BAR_HEIGHT)
		CITY["Low"] = (0, iBandY - iGap, xResolution, yResolution - iBandY + iGap)

		# the strip: production | rebels | buttons
		iButton = iStripHeight - 10
		iStep = iButton * 5 / 4
		iX = xResolution - iGap * 2 - iStep * 6
		CITY["Buttons"] = (iX, iTop + 5, iButton, iStep) # one row, the last value is the distance of the buttons
		iBars = iX - iGap * 6
		iY = iTop + (iStripHeight - STACK_BAR_HEIGHT) / 2
		CITY["Production"] = (iGap * 2, iY, iBars * 60 / 100, STACK_BAR_HEIGHT)
		CITY["Rebel"] = (iGap * 4 + iBars * 60 / 100, iY, iBars * 40 / 100, STACK_BAR_HEIGHT)

		# the large area: the buildings on the scroll (its edges are torn, so the buildings keep a distance), or orders
		CITY["OrdersBox"] = (iGap, iMainY, iMainWidth, iMainHeight)
		CITY["Scroll"] = (iGap + 3, iMainY + 3, iMainWidth - 6, iMainHeight - 6)
		CITY["Town"] = (iGap + iMainWidth * 25 / 1000, iMainY + iMainHeight * 25 / 1000, iMainWidth * 95 / 100, iMainHeight * 95 / 100)

		# the land: the plots of the city in the middle, the land beside them is shaded
		CITY["Map"] = (iGap, iMainY, iMainWidth, iMainHeight)
		CITY["MapSize"] = min(iMainWidth, iMainHeight) - iGap * 2 # the plots of the city, a square
		# the tabs of the box on the right, at the right edge of the buildings (narrow: beside the goods of the last buildings)
		iTab = iMainWidth * 32 / 1000
		iTabStep = iTab * 2 + iTab / 4 # (three of them, see drawViewSwitch; the last value is their distance)
		CITY["Switch"] = (iGap + iMainWidth - iTab - 4, iMainY + (iMainHeight - iTabStep * 3) / 2, iTab, iTab * 2, iTabStep)

		# the column: the land (square, with its name above) and the garrison
		iLand = iColumn + STACK_BAR_HEIGHT * 9 / 10
		CITY["TileR"] = (iColumnX, iMainY, iColumn, iLand)
		iHead = STACK_BAR_HEIGHT * 9 / 10
		iCell = min(iColumn - 10, iLand - iHead - 8) / gc.getCityDiameter()
		CITY["LandMap"] = (iColumnX, iMainY + iHead, iColumn, iLand - iHead)
		CITY["LandMapSize"] = iCell * gc.getCityDiameter()
		CITY["LandList"] = (iColumnX + iGap, iMainY + STACK_BAR_HEIGHT * 5 / 4 + 4, iColumn - iGap * 2, iLand - STACK_BAR_HEIGHT * 5 / 4 - 4 - iGap)
		iY = iMainY + iLand + iGap
		iHeight = iBandY - iGap - iY
		# below the land the garrison and, right of it, the transports; the goods have the whole width at the bottom, in every view
		iShip = iColumn * 57 / 100
		CITY["GarrisonR"] = (iColumnX, iY, iColumn - iShip - iGap, iHeight)
		iText = STACK_BAR_HEIGHT * 9 / 10 + 2 # the heading
		CITY["Garrison"] = (iColumnX + 4, iY + iText, iColumn - iShip - iGap - 8, iHeight - iText - 4)
		CITY["Transport"] = (iColumnX + iColumn - iShip, iY, iShip, iHeight)
		CITY["GoodsBox"] = (iGap, iBandY, xResolution - iGap * 2, iBandHeight)
		iX, iY, iWidth, iHeight = CITY["GoodsBox"]
		# at its top the band with the ways to sort the goods
		iHead = STACK_BAR_HEIGHT + 6
		CITY["GoodsHead"] = (iX + 4, iY + 4, iWidth - 8, iHead)
		CITY["Goods"] = (iX + iGap, iY + iHead + 6, iWidth - iGap * 2, iHeight - iHead - 10)
		# the ships and wagons in the box on the right, below its name
		iX, iY, iWidth, iHeight = CITY["LandMap"]
		CITY["Ships"] = (iX + 4, iY + 2, iWidth - 8, iHeight - 6)

		# construction list, governor, city list
		iList = iMainWidth * 60 / 100
		# two boxes side by side, each with a dark band for its heading at the top
		iHead = STACK_BAR_HEIGHT * 5 / 4
		CITY["ListBox"] = (iGap, iMainY, iList, iMainHeight)
		CITY["WorkBox"] = (iGap * 2 + iList, iMainY, iMainWidth - iList - iGap, iMainHeight)
		for szKey in ("List", "Work"):
			iX, iY, iWidth, iHeight = CITY[szKey + "Box"]
			CITY[szKey + "Head"] = (iX + 4, iY + 4, iWidth - 8, iHead)
			CITY[szKey] = (iX + iGap, iY + iHead + 4 + iGap, iWidth - iGap * 2, iHeight - iHead - 4 - iGap * 2)
		# in the right box: the picture of the project with the two buttons left of it, below it what comes next
		iX, iY, iWidth, iHeight = CITY["Work"]
		iPicture = iHeight * 52 / 100
		CITY["Picture"] = (iX + iButton + iGap * 2, iY, iWidth - iButton - iGap * 2, iPicture)
		CITY["WorkButtons"] = (iX + iGap / 2, iY + iGap / 2, iButton)
		CITY["QueueHead"] = (CITY["WorkHead"][0], iY + iPicture + iGap, CITY["WorkHead"][2], iHead)
		iTop = iPicture + iHead + iGap * 2
		CITY["Queue"] = (iX, iY + iTop, iWidth, iHeight - iTop)
		iTable = iMainWidth * 28 / 100
		CITY["EmphasizeBox"] = (iGap, iMainY, iTable, iMainHeight)
		CITY["TradeBox"] = (iGap * 2 + iTable, iMainY, iMainWidth - iTable - iGap, iMainHeight)
		for szKey in ("Emphasize", "Trade"):
			iX, iY, iWidth, iHeight = CITY[szKey + "Box"]
			CITY[szKey] = (iX + iGap, iY + iGap, iWidth - iGap * 2, iHeight - iGap * 2)

	# Menfolk: position of the buttons in the strip
	def getCityButton( self, iGroup, iIndex ):
		iX, iY, iSize, iStep = CITY["Buttons"]
		return (iX + (iGroup * 3 + iIndex) * iStep, iY, iSize)

	# Menfolk: a panel of the city screen with a picture as background
	def addCityBackground( self, screen, szName, szArt, tArea ):
		iX, iY, iWidth, iHeight = tArea
		screen.addPanel(szName, u"", u"", True, False, iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl(szName, szArt, iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, szName, HIDE_TYPE_CITY, HIDE_LEVEL_ALL)

	# Menfolk: a box with a thin border that is equally wide on all sides: the border colour, and the wood on it a little smaller
	def addCityBox( self, screen, szName, tArea ):
		iX, iY, iWidth, iHeight = tArea
		self.addCityBackground(screen, szName, "Art/Interface/Screens/City_Management/Menfolk_edge.dds", tArea)
		self.addCityBackground(screen, szName + "Inside", "Art/Interface/Screens/City_Management/Menfolk_panel.dds", (iX + 2, iY + 2, iWidth - 4, iHeight - 4))

	# Menfolk: the goods of this game (the option with fewer goods is only known once a game has started)
	def updateTableYields( self ):
		self.TableYields = []
		for iYield in range(YieldTypes.NUM_YIELD_TYPES):
			if gc.getYieldInfo(iYield).isCargo():
				self.TableYields.append(iYield)

	# Will Initialize the majority of Background panels and Widgets
	def interfaceScreen ( self ):
		if (CyGame().isPitbossHost()):
			return

		self.bTerritorialInfluenceMode = False
		self.m_pCurrentTerritorialInfluencePlot = None
		self.bTerritorialInfluenceLeftMouseDown = False
		self.bTerritorialInfluenceRightMouseDown = False
		self.bTerritorialInfluenceOldNoUnitCycling = False
		self.aszUpgradeWidgets = [] # WTP: building upgrade panel of the city screen
		self.iUpgradeCity = -1
		self.tTownKey = None
		self.tNoticesKey = None
		self.aszNotices = []
		self.tGoodsKey = None
		self.aszGoodsHead = []

		self.updateTableYields()
	# GLOBAL NUM VARIABLES SET
		global g_NumEmphasizeInfos
		global g_NumHurryInfos
		global g_NumActionInfos

		g_NumEmphasizeInfos = gc.getNumEmphasizeInfos()
		g_NumHurryInfos = gc.getNumHurryInfos()
		g_NumActionInfos = gc.getNumActionInfos()

	# INIT MAIN INTERFACE SCREEN
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		self.SetGlobals (screen)
		screen.setForcedRedraw(True)
		screen.setMainInterface(True)

	# CITY BURLAP BACKGROUND PANELS
		screen.addPanel("CityTopBackground", u"", u"", True, False, 0, 0, xResolution, CITY_TITLE_BAR_HEIGHT, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("CityTopBackground", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_BG_TOP").getPath(), 0, 0, xResolution, CITY_TITLE_BAR_HEIGHT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, "CityTopBackground", HIDE_TYPE_CITY, HIDE_LEVEL_ALL)

		# Menfolk: planks as background, the scroll for the buildings, and a frame around every area; the view of the land has a gap
		# for the colony map
		szPlanks = "Art/Interface/Screens/City_Management/Menfolk_planks.dds" # (INTERFACE_CITY_BG_LEFT without its light scratches)
		iX, iY, iWidth, iHeight = CITY["View"]
		self.addCityBackground(screen, "CityViewBackground", szPlanks, CITY["View"])
		# the same with a gap for the real map behind the plots beside the views, a heading and a thin border
		iBoxX, iBoxY, iBoxWidth, iBoxHeight = CITY["LandMap"]
		iBottom = iBoxY + iBoxHeight
		self.addCityBackground(screen, "CityLandBox0", szPlanks, (0, iY, iBoxX, iHeight))
		self.addCityBackground(screen, "CityLandBox1", szPlanks, (iBoxX, iY, iWidth - iBoxX, iBoxY - iY))
		self.addCityBackground(screen, "CityLandBox2", szPlanks, (iBoxX, iBottom, iWidth - iBoxX, iY + iHeight - iBottom))
		self.addCityBackground(screen, "CityLandBox3", szPlanks, (iBoxX + iBoxWidth, iBoxY, iWidth - iBoxX - iBoxWidth, iBoxHeight))
		szEdge = "Art/Interface/Screens/City_Management/Menfolk_edge.dds"
		iTopY = CITY["TileR"][1]
		self.addCityBackground(screen, "CityLandBox4", szEdge, (iBoxX, iTopY, iBoxWidth, iBoxY - iTopY))
		self.addCityBackground(screen, "CityLandBox5", "Art/Interface/Screens/City_Management/Menfolk_panel.dds", (iBoxX + 2, iTopY + 2, iBoxWidth - 4, iBoxY - iTopY - 4))
		self.addCityBackground(screen, "CityLandBox6", szEdge, (iBoxX, iBottom - 2, iBoxWidth, 2))
		self.addCityBackground(screen, "CityLandBox7", szEdge, (iBoxX, iBoxY, 2, iBoxHeight))
		self.addCityBackground(screen, "CityLandBox8", szEdge, (iBoxX + iBoxWidth - 2, iBoxY, 2, iBoxHeight))
		self.addCityBackground(screen, "CityLowBackground", szPlanks, CITY["Low"])
		for szBox in ("OrdersBox", "ListBox", "WorkBox", "EmphasizeBox", "TradeBox", "Strip", "TileR", "GarrisonR", "GoodsBox", "Transport"):
			self.addCityBox(screen, "CityFrame" + szBox, CITY[szBox])
		for szBand in ("GoodsHead", "ListHead", "WorkHead", "QueueHead", "Picture"):
			self.addCityBackground(screen, "CityBand" + szBand, "Art/Interface/Screens/City_Management/Menfolk_shade.dds", CITY[szBand])
		self.addCityBackground(screen, "CityScroll", "Art/Interface/Screens/City_Management/Menfolk_scroll.dds", CITY["Scroll"]) # (the scroll of the mod without its empty margins)

	# CITY FRAMING PANELS
		screen.addPanel("CityTitlePanel", u"", u"", True, False, 0, 0, xResolution, CITY_TITLE_BAR_HEIGHT, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("CityTitlePanel", ArtFileMgr.getInterfaceArtInfo("INTERFACE_SCREEN_TITLE").getPath(), 0, 0, xResolution, int(CITY_TITLE_BAR_HEIGHT * 1.3), WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, "CityTitlePanel", HIDE_TYPE_CITY, HIDE_LEVEL_ALL)

	# MAP BACKGROUND SADDLE

		screen.addPanel("InterfaceMapViewSaddleLeft", u"", u"", True, False, 0, yResolution - UPPER_SADDLE_HEIGHT, xResolution - RIGHT_PANEL_WIDTH, SADDLE_HEIGHT * 4 / 7, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("InterfaceMapViewSaddleLeft", ArtFileMgr.getInterfaceArtInfo("SCREEN_BG_MAP_SADDLE_LEFT").getPath(), 0, yResolution - UPPER_SADDLE_HEIGHT, xResolution, SADDLE_HEIGHT * 4 / 7, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, "InterfaceMapViewSaddleLeft", HIDE_TYPE_MAP, HIDE_LEVEL_NORMAL)

		screen.addPanel("InterfaceMapViewSaddleRight", u"", u"", True, False, xResolution - RIGHT_PANEL_WIDTH, yResolution - UPPER_SADDLE_HEIGHT, RIGHT_PANEL_WIDTH, SADDLE_HEIGHT * 4 / 7, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("InterfaceMapViewSaddleRight", ArtFileMgr.getInterfaceArtInfo("SCREEN_BG_MAP_SADDLE_RIGHT").getPath(), xResolution - RIGHT_PANEL_WIDTH, yResolution - UPPER_SADDLE_HEIGHT, RIGHT_PANEL_WIDTH, SADDLE_HEIGHT * 4 / 7, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, "InterfaceMapViewSaddleRight", HIDE_TYPE_MAP, HIDE_LEVEL_NORMAL)


	# MULITPANEL TABS
		iRow = 0
		for szTab, szTabArt, iTabData in (("Map", "INTERFACE_CITY_MAP_BUTTON", MAP_MANAGMENT_TOGGLE), ("Build", "INTERFACE_CITY_BUILD_BUTTON", BUILDING_MANAGMENT_TOGGLE), ("Governor", "INTERFACE_CITY_GOVENOR_BUTTON", AUTOMATION_MANAGMENT_TOGGLE)):
			iX, iY, iSize = self.getCityButton(1, iRow)
			iBorder = iSize * 15 / 100
			screen.setImageButton(szTab + "HighlightButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath(), iX - iBorder, iY - iBorder, iSize + iBorder * 2, iSize + iBorder * 2, WidgetTypes.WIDGET_GENERAL, -1, -1 )
			screen.setImageButton(szTab + "Toggle", ArtFileMgr.getInterfaceArtInfo(szTabArt).getPath(), iX, iY, iSize, iSize, WidgetTypes.WIDGET_GENERAL, iTabData, -1)
			self.appendtoHideState(screen, szTab + "Toggle", HIDE_TYPE_CITY, HIDE_LEVEL_ALL)
			self.appendtoHideState(screen, szTab + "HighlightButton", HIDE_TYPE_CITY, HIDE_LEVEL_ALL)
			iRow += 1

	# CITY BUILDING LIST
		# Menfolk: a list with names, filled by updateBuildList
		self.dBuildList = {}
		iX, iY, iWidth, iHeight = CITY["List"]
		screen.addTableControlGFC("CityBuildList", 3, iX, iY, iWidth, iHeight, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
		screen.hide("CityBuildList")
		# the same list in the box on the right
		iX, iY, iWidth, iHeight = CITY["LandList"]
		screen.addTableControlGFC("CityLandBuildList", 3, iX, iY, iWidth, iHeight, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
		screen.hide("CityLandBuildList")
		CITY["LandBox"] = CITY["LandList"]
		# above it what is being built and what comes next, see drawLandBuildList
		screen.addTableControlGFC("CityLandQueue", 2, iX, iY, iWidth, MEDIUM_BUTTON_SIZE, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
		screen.hide("CityLandQueue")

		screen.addDDSGFC("MapCityLeftPanelShadow", "Art/Interface/Game Hud/shadow_box_2.dds", 0, DOMESTIC_ADVISOR_HEIGHT, MINIMAP_WIDTH, DOMESTIC_ADVISOR_SPACE - LOWER_SADDLE_HEIGHT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.hide("MapCityLeftPanelShadow")
		screen.addDDSGFC("MapCityRightPanelShadow", "Art/Interface/Game Hud/shadow_box_2.dds", xResolution - MINIMAP_WIDTH, DOMESTIC_ADVISOR_HEIGHT, MINIMAP_WIDTH, DOMESTIC_ADVISOR_SPACE - LOWER_SADDLE_HEIGHT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.hide("MapCityRightPanelShadow")

	# CITY BUILDING MAP CONSTRUCTION BAR
		screen.addStackedBarGFC("MapCityProductionBar", xResolution - MINIMAP_WIDTH + 3, yResolution - LOWER_SADDLE_HEIGHT - STACK_BAR_HEIGHT * 3 / 2 - 6, MINIMAP_WIDTH - 6, STACK_BAR_HEIGHT * 3 / 2, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
		screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREAT_PEOPLE_STORED)
		screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_GREAT_PEOPLE_RATE)
		screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, ColorTypes.COLOR_EMPTY)
		screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_EMPTY, ColorTypes.COLOR_EMPTY)
		screen.hide("MapCityProductionBar")

	# EMPHASIZE TABLE
		iX, iY, iWidth, iHeight = CITY["Emphasize"]
		screen.addTableControlGFC("EmphasizeTable", 1, iX, iY, iWidth, iHeight, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
		self.appendtoHideState(screen, "EmphasizeTable", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)
		screen.setStyle("EmphasizeTable", "Table_EmptyScroll_Style")
		screen.appendTableRow("EmphasizeTable")
		for iYield in EMPHASIZEYIELDS:
			screen.appendTableRow("EmphasizeTable")

	# HELP TEXT AREA
		screen.setHelpTextArea( HELPTEXT_AREA_MAX_WIDTH, FontTypes.SMALL_FONT, HELTTEXT_AREA_X_MARGIN, yResolution - SADDLE_HEIGHT, -0.1, False, "", True, False, CvUtil.FONT_LEFT_JUSTIFY, HELPTEXT_AREA_MIN_WIDTH)
		self.setupWtpHud(screen)

	# ADVISOR BUTTONS

		SpaceAvailable = (xResolution / 2)
		self.ADVISOR_BUTTON_SPACING = SpaceAvailable / 15
		self.ADVISOR_BUTTON_SIZE = SMALL_BUTTON_SIZE * 2
		iBtnX = xResolution / 6 - self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("MainMenuButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_GENERAL_MENU_ICON").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_MENU_ICON, -1, -1 )
		screen.setImageShape("MainMenuButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("MainMenuButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "MainMenuButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("InterfaceHelpButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_GENERAL_CIVILOPEDIA_ICON").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_CIVILOPEDIA).getActionInfoIndex(), -1 )
		screen.setImageShape("InterfaceHelpButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("InterfaceHelpButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "InterfaceHelpButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING * 2

		screen.setImageButton("AchieveAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_ACHIEVE_BUTTON").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_GENERAL, ACHIEVE_ADVISOR_SCREEN_MI, -1 )
		screen.setImageShape("AchieveAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("AchieveAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "AchieveAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("TurnLogButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_GENERAL_TURNLOG_ICON").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_TURN_LOG).getActionInfoIndex(), -1 )
		screen.setImageShape("TurnLogButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("TurnLogButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "TurnLogButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("CongressAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CONTINENTAL_CONGRESS").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_CONGRESS_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("CongressAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("CongressAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "CongressAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("InfoAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_INFO").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_INFO).getActionInfoIndex(), -1 )
		screen.setImageShape("InfoAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("InfoAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "InfoAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton( "SettingsAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_VICTORY_ADVISOR").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_VICTORY_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("SettingsAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("SettingsAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "SettingsAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING * 2

		screen.setImageButton("EuropeScreenButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_EUROPE_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("EuropeScreenButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("EuropeScreenButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "EuropeScreenButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		self.addPortGlow(screen, "Europe", iBtnX)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("AfricaScreenButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_AFRICA").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_AFRICA_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("AfricaScreenButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("AfricaScreenButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "AfricaScreenButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		self.addPortGlow(screen, "Africa", iBtnX)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("PortRoyalScreenButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_PORT_ROYAL").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_PORT_ROYAL_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("PortRoyalScreenButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("PortRoyalScreenButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "PortRoyalScreenButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		self.addPortGlow(screen, "PortRoyal", iBtnX)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("DiplomacyButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_GENERAL_DIPLOMACY").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_DIPLOMACY).getActionInfoIndex(), -1 )
		screen.setImageShape("DiplomacyButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("DiplomacyButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "DiplomacyButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("TerritorialInfluenceButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_GENERAL_TERRITORIAL_INFLUENCE").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_GENERAL, self.BUTTON_TERRITORIAL_INFLUENCE, -1 )
		screen.setImageShape("TerritorialInfluenceButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("TerritorialInfluenceButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "TerritorialInfluenceButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("DomesticAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_DOMESTIC_ADVISOR").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_DOMESTIC_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("DomesticAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("DomesticAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "DomesticAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("RevolutionAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_REVOLUTION_ADVISOR").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_REVOLUTION_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("RevolutionAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("RevolutionAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "RevolutionAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("ForeignAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_FOREIGN_ADVISOR").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_FOREIGN_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("ForeignAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("ForeignAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "ForeignAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

		screen.setImageButton("MilitaryAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_MILITARY_ADVISOR").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_MILITARY_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("MilitaryAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("MilitaryAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "MilitaryAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING * 2

		screen.setImageButton( "FatherAdvisorButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_FOUNDING_FATHER").getPath(), iBtnX, (TOP_CENTER_HUD_HEIGHT - self.ADVISOR_BUTTON_SIZE) / 2, self.ADVISOR_BUTTON_SIZE, self.ADVISOR_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(ControlTypes.CONTROL_FATHER_SCREEN).getActionInfoIndex(), -1 )
		screen.setImageShape("FatherAdvisorButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("FatherAdvisorButton", self.ADVISOR_BUTTON_SIZE / 6, self.ADVISOR_BUTTON_SIZE / 6)
		self.appendtoHideState(screen, "FatherAdvisorButton", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		iBtnX += self.ADVISOR_BUTTON_SPACING

	# MINIMAP RING
		self.MINIMAP_SIDE_MARGIN = MINIMAP_HEIGHT * 13 / 100

		screen.addPanel("MiniMapRing", u"", u"", True, False, 0, yResolution - SADDLE_HEIGHT + self.MINIMAP_SIDE_MARGIN, SADDLE_HEIGHT, SADDLE_HEIGHT, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("MiniMapRing", ArtFileMgr.getInterfaceArtInfo("SCREEN_MINI_MAP_RING").getPath(), 0, yResolution - SADDLE_HEIGHT + self.MINIMAP_SIDE_MARGIN, SADDLE_HEIGHT, SADDLE_HEIGHT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		self.appendtoHideState(screen, "MiniMapRing", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		self.appendtoHideState(screen, "MiniMapRing", HIDE_TYPE_GLOBAL, HIDE_LEVEL_HIDE)

	# MINIMAP INITIALIZATION
		screen.initMinimap(self.MINIMAP_SIDE_MARGIN, MINIMAP_HEIGHT - self.MINIMAP_SIDE_MARGIN, yResolution - MINIMAP_HEIGHT + self.MINIMAP_SIDE_MARGIN, yResolution - self.MINIMAP_SIDE_MARGIN, -0.1, True )
		self.appendtoHideState(screen, "_FXS_Screen_Bogus_Minimap_Name", HIDE_TYPE_MAP, HIDE_LEVEL_ALL)
		self.appendtoHideState(screen, "_FXS_Screen_Bogus_Minimap_Name", HIDE_TYPE_CITY, HIDE_LEVEL_ALL)
		self.appendtoHideState(screen, "_FXS_Screen_Bogus_Minimap_Name", HIDE_TYPE_GLOBAL, HIDE_LEVEL_ALL)

	# UNIT HEALTH BAR
		screen.addStackedBarGFC("UnitHealthBar", xResolution - UNIT_HEALTH_BAR_WIDTH - 10, yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT - STACK_BAR_HEIGHT, UNIT_HEALTH_BAR_WIDTH, STACK_BAR_HEIGHT, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_CULTURE_STORED)
		screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_CULTURE_RATE)
		screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_RATE_EXTRA, ColorTypes.COLOR_EMPTY)
		screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_EMPTY, ColorTypes.COLOR_EMPTY)
		screen.hide("UnitHealthBar")

	# MINIMAP BUTTONS
		self.MINIMAP_BUTTON_SPACING = MEDIUM_BUTTON_SIZE
		self.MINIMAP_BUTTON_LEFT_OFFSET = 49

		self.ANGLE_SEPERATION = 90 / 4
		iAngle = 0
		iRadius = SADDLE_HEIGHT * 0.43

		self.MINI_MAP_BUTTON_SIZE = SMALL_BUTTON_SIZE * 15 / 8

		self.ButtonList = ["INTERFACE_MAP_UNIT", "INTERFACE_MAP_GRID_TOGGLE", "INTERFACE_MAP_SHOW_WORLD", "INTERFACE_MAP_INFO", "INTERFACE_MAP_ZOOM", "INTERFACE_MAP_YIELD", "INTERFACE_MAP_LIST"]
		self.ControlList = [ControlTypes.CONTROL_UNIT_ICONS, ControlTypes.CONTROL_GRID, ControlTypes.CONTROL_BARE_MAP, ControlTypes.CONTROL_RESOURCE_ALL, ControlTypes.CONTROL_GLOBELAYER, ControlTypes.CONTROL_YIELDS, ControlTypes.CONTROL_SCORES]
		self.ButtonNames = ["UnitIcons", "Grid", "BareMap", "ResourceIcons", "GlobeToggle", "Yields", "ScoresVisible"]

		for iButtonIndex in range(len(self.ButtonList)):
			Xcord = -math.sin(math.radians(self.ANGLE_SEPERATION * iButtonIndex + 45)) * int(iRadius) + int(SADDLE_HEIGHT / 2)
			Ycord = math.cos(math.radians(self.ANGLE_SEPERATION * iButtonIndex + 45)) * int(iRadius) - int(SADDLE_HEIGHT / 2) + yResolution + 3 + self.MINIMAP_SIDE_MARGIN

			szName = self.ButtonNames[iButtonIndex]
			screen.setImageButton(szName, ArtFileMgr.getInterfaceArtInfo(self.ButtonList[iButtonIndex]).getPath(), int(Xcord) - (self.MINI_MAP_BUTTON_SIZE / 2), int(Ycord) - (self.MINI_MAP_BUTTON_SIZE / 2), self.MINI_MAP_BUTTON_SIZE, self.MINI_MAP_BUTTON_SIZE, WidgetTypes.WIDGET_ACTION, gc.getControlInfo(self.ControlList[iButtonIndex]).getActionInfoIndex(), -1)
			screen.setImageShape(szName, ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
			screen.setHitMargins(szName, 5, 5)
			self.appendtoHideState(screen, szName, HIDE_TYPE_GLOBAL, HIDE_LEVEL_ALL)
			self.appendtoHideState(screen, szName, HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)

	# GLOBAL VIEW BUTTONS
		for i in range (CyGlobeLayerManager().getNumLayers()):
			szButtonID = "GlobeLayer" + str(i)
			szStyle = ArtFileMgr.getInterfaceArtInfo(CyGlobeLayerManager().getLayer(i).getButtonStyle()).getPath()

			Xcord = -math.sin(math.radians(self.ANGLE_SEPERATION * i + 45)) * int(iRadius) + int(SADDLE_HEIGHT / 2)
			Ycord = math.cos(math.radians(self.ANGLE_SEPERATION * i + 45)) * int(iRadius) - int(SADDLE_HEIGHT / 2) + yResolution + 3 + self.MINIMAP_SIDE_MARGIN

			screen.setImageButton( szButtonID, szStyle, int(Xcord) - (self.MINI_MAP_BUTTON_SIZE / 2), int(Ycord) - (self.MINI_MAP_BUTTON_SIZE / 2), self.MINI_MAP_BUTTON_SIZE, self.MINI_MAP_BUTTON_SIZE, WidgetTypes.WIDGET_GLOBELAYER, i, -1)
			screen.setImageShape(szButtonID, ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
			screen.setHitMargins(szButtonID, 5, 5)
			screen.hide( szButtonID )

	# GOLD PILE
		screen.addDDSGFC("GoldPile", ArtFileMgr.getInterfaceArtInfo("SCREEN_GOLD_PILE").getPath(), 60, 8, 50, 50, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setImageShape("GoldPile", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("GoldPile", 30, 30)
		self.appendtoHideState(screen, "GoldPile", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)

		# desync log writing button
		# TODO figure out how to make it appear as needed instead of always or never
		if (0):
			screen.setImageButton("DesyncButton", "pink", 100, 100, 100, 100, WidgetTypes.WIDGET_NETWORK_DESYNC, -1, -1)

	# AUTOMATE PRODUCTION & CITIZEN BUTTON
		iX, iY, iSize = CITY["WorkButtons"]
		screen.addCheckBoxGFC("AutomateProduction", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_AUTOMATE_PRODUCTION").getPath(), ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath(), iX, iY + iSize * 5 / 4, iSize, iSize, WidgetTypes.WIDGET_AUTOMATE_PRODUCTION, -1, -1, ButtonStyles.BUTTON_STYLE_LABEL )
		self.appendtoHideState(screen, "AutomateProduction", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

		iX, iY, iSize = self.getCityButton(0, 0)
		screen.setImageButton("AutomateCitizens", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_AUTOMATE_CITIZENS").getPath(), iX, iY, iSize, iSize, WidgetTypes.WIDGET_AUTOMATE_CITIZENS, 1, -1)
		self.appendtoHideState(screen, "AutomateCitizens", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

		iX, iY, iSize = self.getCityButton(0, 1)
		screen.setImageButton("LockCitizens", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_CITIZEN_LOCK").getPath(), iX, iY, iSize, iSize, WidgetTypes.WIDGET_AUTOMATE_CITIZENS, 0, -1)
		self.appendtoHideState(screen, "LockCitizens", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

		# WTP: the colony takes colonists of the job automation (Auto Assign Job); off by default
		iX, iY, iSize = self.getCityButton(0, 2)
		screen.setImageButton("AutoAssignTarget", "Art/Interface/Game Hud/Actions/auto_assign_target_off.dds", iX, iY, iSize, iSize, WidgetTypes.WIDGET_GENERAL, self.BUTTON_AUTO_ASSIGN_TARGET, -1)
		self.appendtoHideState(screen, "AutoAssignTarget", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# RESOURCE TABLE
		# Menfolk: only the area; updateResourceTable places the goods; cargo can be dropped anywhere on the area
		iX, iY, iWidth, iHeight = CITY["Goods"]
		screen.addScrollPanel("ResourceTable", u"", iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_EMPTY, False, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
		screen.hide("ResourceTable")
		iX, iY, iWidth, iHeight = CITY["Goods"]

		screen.addScrollPanel("CityReciveCargo", u"", iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_EMPTY, False, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
		self.appendtoHideState(screen, "CityReciveCargo", HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)

	# MAP YIELD EMPHASIZE
		BOX_WIDTH = xResolution / len(EMPHASIZEYIELDS)
		BOX_HEIGHT = BOX_WIDTH
		xLocation = (xResolution - BOX_WIDTH * len(EMPHASIZEYIELDS)) / 2
		yLocation = yResolution - SADDLE_HEIGHT * 13 / 100 - BOX_HEIGHT / 2

		for iYield in EMPHASIZEYIELDS:
			screen.addDDSGFC("MapYieldBox" + str(iYield), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_BOX_PRICE").getPath(), xLocation, yLocation, BOX_WIDTH, BOX_HEIGHT, WidgetTypes.WIDGET_GENERAL, iYield, -1 )
			screen.hide("MapYieldBox" + str(iYield))
			screen.addDDSGFC("MapYieldEmphasize" + str(iYield), "Art/Interface/Game Hud/box_green.dds", xLocation, yLocation, BOX_WIDTH, BOX_HEIGHT, WidgetTypes.WIDGET_GENERAL, iYield, -1 )
			screen.hide("MapYieldEmphasize" + str(iYield))
			screen.addDDSGFC("MapYieldDe-Emphasize" + str(iYield), "Art/Interface/Game Hud/box_red.dds", xLocation, yLocation, BOX_WIDTH, BOX_HEIGHT, WidgetTypes.WIDGET_GENERAL, iYield, -1 )
			screen.hide("MapYieldDe-Emphasize" + str(iYield))
			screen.setImageButton("MapYieldIcon" + str(iYield), gc.getYieldInfo(iYield).getIcon(), xLocation + BOX_WIDTH / 14, yLocation + BOX_HEIGHT / 14, BOX_WIDTH * 6 / 7, BOX_WIDTH * 6 / 7, WidgetTypes.WIDGET_EMPHASIZE, iYield, -1)
			screen.hide("MapYieldIcon" + str(iYield))

			xLocation += BOX_WIDTH

	# YIELD LOZENGE
		screen.addDDSGFC("BonusPaneNeg" + str(int(YieldTypes.YIELD_BELLS)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_DEEMPHASIZE_LOZENGE").getPath(), (xResolution * 30 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPaneNeg" + str(int(YieldTypes.YIELD_BELLS)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPaneNeg" + str(int(YieldTypes.YIELD_CROSSES)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_DEEMPHASIZE_LOZENGE").getPath(), (xResolution * 70 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPaneNeg" + str(int(YieldTypes.YIELD_CROSSES)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPaneNeg" + str(int(YieldTypes.YIELD_HAMMERS)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_DEEMPHASIZE_LOZENGE").getPath(), (xResolution * 25 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPaneNeg" + str(int(YieldTypes.YIELD_HAMMERS)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPaneNeg" + str(int(YieldTypes.YIELD_EDUCATION)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_DEEMPHASIZE_LOZENGE").getPath(), (xResolution * 75 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPaneNeg" + str(int(YieldTypes.YIELD_EDUCATION)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)

		screen.addDDSGFC("BonusPanePos" + str(int(YieldTypes.YIELD_BELLS)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EMPHASIZE_LOZENGE").getPath(), (xResolution * 30 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPanePos" + str(int(YieldTypes.YIELD_BELLS)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPanePos" + str(int(YieldTypes.YIELD_CROSSES)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EMPHASIZE_LOZENGE").getPath(), (xResolution * 70 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPanePos" + str(int(YieldTypes.YIELD_CROSSES)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPanePos" + str(int(YieldTypes.YIELD_HAMMERS)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EMPHASIZE_LOZENGE").getPath(), (xResolution * 25 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPanePos" + str(int(YieldTypes.YIELD_HAMMERS)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)
		screen.addDDSGFC("BonusPanePos" + str(int(YieldTypes.YIELD_EDUCATION)), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EMPHASIZE_LOZENGE").getPath(), (xResolution * 75 / 100) - STACK_BAR_HEIGHT, STACK_BAR_HEIGHT / 3, STACK_BAR_HEIGHT * 2, STACK_BAR_HEIGHT , WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.appendtoHideState(screen, "BonusPanePos" + str(int(YieldTypes.YIELD_EDUCATION)), HIDE_TYPE_CITY, HIDE_LEVEL_NORMAL)

	# MAP PLOT LIST BUTTONS
		self.END_TURN_TEXT_BOTTOM_MARGIN = 55
		self.PLOT_LIST_BUTTON_SPACER = 6
		self.PLOT_LIST_HEALTH_BAR_SHORTENING_CORRECTION = 6
		self.PLOT_LIST_HEALTH_BAR_HEIGHT = 11
		self.PLOT_LIST_ICON_SIZE = 12

		self.PLOT_LIST_BUTTON_AREA_MARGIN = 10
		Width = xResolution - (SADDLE_HEIGHT + RIGHT_PANEL_WIDTH)
		Height = LARGE_BUTTON_SIZE + self.PLOT_LIST_BUTTON_SPACER
		global NUM_PLOT_LIST_BUTTONS
		NUM_PLOT_LIST_BUTTONS = int(Width / Height)
		iMargin = (Width - NUM_PLOT_LIST_BUTTONS * Height) / 2

		for j in range(gc.getMAX_PLOT_LIST_ROWS()):
			iRow = gc.getMAX_PLOT_LIST_ROWS() - (j + 1)
			yPixel = yResolution - LOWER_SADDLE_HEIGHT - (LARGE_BUTTON_SIZE + 4) - iRow * (LARGE_BUTTON_SIZE + self.PLOT_LIST_BUTTON_SPACER)
			xPixel = SADDLE_HEIGHT + iMargin
			szStringPanel = "PlotListPanelMulti" + str(j)
			screen.addPanel(szStringPanel, u"", u"", True, False, xPixel, yPixel, Width, Height, PanelStyles.PANEL_STYLE_EMPTY, WidgetTypes.WIDGET_GENERAL, -1, -1)
			self.appendtoHideState(screen, "PlotListPanelMulti", HIDE_TYPE_MAP, HIDE_LEVEL_ALL)

			for i in range(self.numPlotListButtons()):
				k = j * self.numPlotListButtons() + i
				xOffset = i * (LARGE_BUTTON_SIZE + self.PLOT_LIST_BUTTON_SPACER)

				szString = "PlotListButtonMulti" + str(k)
				screen.addCheckBoxGFCAt(szStringPanel, szString, ArtFileMgr.getInterfaceArtInfo("INTERFACE_BUTTONS_GOVERNOR").getPath(), ArtFileMgr.getInterfaceArtInfo("BUTTON_HILITE_SQUARE").getPath(), xOffset, 0, LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE, WidgetTypes.WIDGET_PLOT_LIST, k, -1, ButtonStyles.BUTTON_STYLE_LABEL )
				screen.hide( szString )

				szStringHealth = szString + "Health"
				screen.addStackedBarGFCAt( szStringHealth, szStringPanel, xOffset, LARGE_BUTTON_SIZE - self.PLOT_LIST_HEALTH_BAR_SHORTENING_CORRECTION, LARGE_BUTTON_SIZE, self.PLOT_LIST_HEALTH_BAR_HEIGHT, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_GENERAL, k, -1 )
				screen.hide( szStringHealth )

				szStringIcon = szString + "Icon"
				szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_MOVE").getPath()
				screen.addDDSGFCAt( szStringIcon, szStringPanel, szFileName, xOffset, 0, self.PLOT_LIST_ICON_SIZE, self.PLOT_LIST_ICON_SIZE, WidgetTypes.WIDGET_PLOT_LIST, k, -1, False )
				screen.hide( szStringIcon )

	# ENDTURN TEXT & BUTTON
		screen.setLabel("EndTurnText", "Background", u"", CvUtil.FONT_CENTER_JUSTIFY, 0, yResolution - LOWER_SADDLE_HEIGHT - 12, -0.1, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.setHitTest("EndTurnText", HitTestTypes.HITTEST_NOHIT )

		self.CENTER_POINT_HEIGHT = 1.45
		self.CENTER_HUD_HEIGHT = 0.095

		iRadius = SADDLE_HEIGHT * 0.43
		Xcord = math.sin(math.radians(135)) * int(iRadius) + int(SADDLE_HEIGHT / 2)
		Ycord = math.cos(math.radians(135)) * int(iRadius) - int(SADDLE_HEIGHT / 2) + yResolution + self.MINIMAP_SIDE_MARGIN

		screen.addPanel("EndTurnRing", u"", u"", True, False, int(Xcord) - LARGE_BUTTON_SIZE * 3 / 4, int(Ycord) - LARGE_BUTTON_SIZE * 3 / 4, LARGE_BUTTON_SIZE * 3 / 2, LARGE_BUTTON_SIZE * 3 / 2, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.addDrawControl("EndTurnRing", ArtFileMgr.getInterfaceArtInfo("SCREEN_END_TURN_RING").getPath(), int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.setHitTest("EndTurnRing", HitTestTypes.HITTEST_NOHIT)
		self.appendtoHideState(screen, "EndTurnRing", HIDE_TYPE_MAP, HIDE_LEVEL_HIDE)
		self.appendtoHideState(screen, "EndTurnRing", HIDE_TYPE_GLOBAL, HIDE_LEVEL_HIDE)

		screen.setImageButton("EndTurnButton", "", int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_GENERAL, -1, -1 )
		screen.setHitTest("EndTurnButton", HitTestTypes.HITTEST_NOHIT)
		screen.setStyle("EndTurnButton", "Button_HUDEndTurn_Style")
		screen.setEndTurnState("EndTurnButton", "Red")
		screen.hide("EndTurnButton")

		screen.setImageButton("EndTurnLayer", "", int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_END_TURN, -1, -1 )
		screen.setImageShape("EndTurnLayer", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
		screen.setHitMargins("EndTurnLayer", LARGE_BUTTON_SIZE / 3, LARGE_BUTTON_SIZE / 3)
		screen.hide("EndTurnLayer")


	# BUILDING CONSTRUCTION BAR
		iX, iY, iWidth, iHeight = CITY["Production"]
		screen.addStackedBarGFC("CityProductionBar", iX, iY, iWidth, iHeight, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
		screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREAT_PEOPLE_STORED)
		screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_GREAT_PEOPLE_RATE)
		screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, ColorTypes.COLOR_EMPTY)
		screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_EMPTY, ColorTypes.COLOR_EMPTY)
		self.appendtoHideState(screen, "CityProductionBar", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

		screen.addPanel("CityProductionBarFrame", u"", u"", True, False, iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_STANDARD, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
		screen.addDrawControl("CityProductionBarFrame", ArtFileMgr.getInterfaceArtInfo("INTERFACE_BUILD_PROGRESS_BAR").getPath(), iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
		self.appendtoHideState(screen, "CityProductionBarFrame", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)
		screen.setLabelAt("ProductionText", "CityProductionBar", "", CvUtil.FONT_CENTER_JUSTIFY, iWidth / 2, 0, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )

	# CITY REBEL BAR
		self.iRebelWidth = 0
		self.drawRebelBar(screen, CITY["Rebel"][2])
		for szName in ("RebelBar", "RebelBarFrame"):
			self.appendtoHideState(screen, szName, HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# CITY BUILDING GRID
		# Menfolk: which building slots have work for colonists, and the first building of each slot (drawTown creates the buttons)
		self.aiTownTarget = [-1] * gc.getNumSpecialBuildingInfos()
		self.abTownWork = [False] * gc.getNumSpecialBuildingInfos()
		eCivilization = gc.getActivePlayer().getCivilizationType()
		for iBuilding in range(gc.getNumBuildingInfos()):
			iSpecial = gc.getBuildingInfo(iBuilding).getSpecialBuildingType()
			if iSpecial >= 0 and self.aiTownTarget[iSpecial] < 0:
				if gc.getCivilizationInfo(eCivilization).getCivilizationBuildings(gc.getBuildingInfo(iBuilding).getBuildingClassType()) == iBuilding:
					self.aiTownTarget[iSpecial] = iBuilding
		for iProfession in range(gc.getNumProfessionInfos()):
			iSpecial = gc.getProfessionInfo(iProfession).getSpecialBuilding()
			if iSpecial >= 0 and gc.getProfessionInfo(iProfession).isCitizen() and not gc.getProfessionInfo(iProfession).isWorkPlot():
				self.abTownWork[iSpecial] = True
		self.aiTownOrder = []
		dSpecial = {}
		for iSpecial in range(gc.getNumSpecialBuildingInfos()):
			dSpecial[gc.getSpecialBuildingInfo(iSpecial).getType()] = iSpecial
		self.iTownMarket = dSpecial.get("SPECIALBUILDING_TRADE", -1)
		for szSpecial in TOWN_ORDER:
			if ("SPECIALBUILDING_" + szSpecial) in dSpecial:
				self.aiTownOrder.append(dSpecial["SPECIALBUILDING_" + szSpecial])
		for iSpecial in range(gc.getNumSpecialBuildingInfos()):
			if iSpecial not in self.aiTownOrder:
				self.aiTownOrder.append(iSpecial)

	# BUTTONS
		iX, iY, iSize = CITY["WorkButtons"]
		screen.setImageButton("HurryGold", ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_PURCHASE_UNIT").getPath(), iX, iY, iSize, iSize, WidgetTypes.WIDGET_HURRY, HurryTypes.HURRY_GOLD, -1)
		self.appendtoHideState(screen, "HurryGold", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# CITY AND PLOT SCROLL BUTTONS
		ScrollButtonSize = MEDIUM_BUTTON_SIZE
		# R&R, Robert Surcouf Screen Resolution/Ratio - Start
		#iXmodifier = xResolution * 5 / 100 - (xResolution - 1000)/200 					# More or less: 1024 -> 5% 1280 -> 4% / 1600 -> 2% / 1980 -> 0%
		#screen.setImageButton("CityScrollMinus",ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_LEFT_ARROW").getPath(), (xResolution * 35 / 100) - (ScrollButtonSize / 2), (STACK_BAR_HEIGHT / 2) - (ScrollButtonSize / 3), ScrollButtonSize, ScrollButtonSize, WidgetTypes.WIDGET_CITY_SCROLL, -1, -1)
		screen.setImageButton("CityScrollMinus",ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_LEFT_ARROW").getPath(), (xResolution * 35 / 100) - (ScrollButtonSize / 2) +xResolution * 5 / 100 - (xResolution - 1000)/200 , (STACK_BAR_HEIGHT / 2) - (ScrollButtonSize / 3), ScrollButtonSize, ScrollButtonSize, WidgetTypes.WIDGET_CITY_SCROLL, -1, -1)
		self.appendtoHideState(screen, "CityScrollMinus", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)
		#screen.setImageButton("CityScrollPlus",ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_RIGHT_ARROW").getPath(), (xResolution * 65 / 100) - (ScrollButtonSize / 2), (STACK_BAR_HEIGHT / 2) - (ScrollButtonSize / 3), ScrollButtonSize, ScrollButtonSize, WidgetTypes.WIDGET_CITY_SCROLL, 1, -1)
		screen.setImageButton("CityScrollPlus",ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_RIGHT_ARROW").getPath(), (xResolution * 65 / 100) - (ScrollButtonSize / 2)-xResolution * 5 / 100 - (xResolution - 1000)/200 , (STACK_BAR_HEIGHT / 2) - (ScrollButtonSize / 3), ScrollButtonSize, ScrollButtonSize, WidgetTypes.WIDGET_CITY_SCROLL, 1, -1)
		self.appendtoHideState(screen, "CityScrollPlus", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)
		# R&R, Robert Surcouf Screen Resolution/Ratio - End

		screen.setButtonGFC("PlotListDown", u"", "", xResolution - RIGHT_PANEL_WIDTH, yResolution - UPPER_SADDLE_HEIGHT - MEDIUM_BUTTON_SIZE * 3 / 2, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, WidgetTypes.WIDGET_PLOT_LIST_SHIFT, -1, self.numPlotListButtons(), ButtonStyles.BUTTON_STYLE_ARROW_UP )
		screen.hide("PlotListDown")
		screen.setButtonGFC("PlotListUp", u"", "", xResolution - RIGHT_PANEL_WIDTH, yResolution - UPPER_SADDLE_HEIGHT - MEDIUM_BUTTON_SIZE / 2, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, WidgetTypes.WIDGET_PLOT_LIST_SHIFT, 1, self.numPlotListButtons(), ButtonStyles.BUTTON_STYLE_ARROW_DOWN )
		screen.hide("PlotListUp")

	# EXIT BUTTON
		screen.setText("CityExitText", "", u"<font=4>" + localText.getText("TXT_KEY_PEDIA_SCREEN_EXIT", ()).upper() + u"</font>", CvUtil.FONT_RIGHT_JUSTIFY, xResolution - 10, CITY_TITLE_BAR_HEIGHT / 12, 0, FontTypes.TITLE_FONT, WidgetTypes.WIDGET_CLOSE_SCREEN, -1, -1 )
		self.appendtoHideState(screen, "CityExitText", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# GROWTH EMPHASIZE/DEMPHASIZE
		#screen.setImageButton("AvoidGrowth", ArtFileMgr.getInterfaceArtInfo("INTERFACE_BUTTONS_CANCEL").getPath(), 0, CITY_TITLE_BAR_HEIGHT / 10, ScrollButtonSize, ScrollButtonSize, WidgetTypes.WIDGET_EMPHASIZE, -1, AVOID_GROWTH)
		#self.appendtoHideState(screen, "AvoidGrowth", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# Garrison and Transport Panel
		iX, iY, iWidth, iHeight = CITY["Garrison"]
		screen.addScrollPanel("CityGarrisonPanel", u"", iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_EMPTY, False, WidgetTypes.WIDGET_EJECT_CITIZEN, -1, -1 )
		self.appendtoHideState(screen, "CityGarrisonPanel", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)
		screen.setLabel("CityGarrisonTitle", "Background", self.setFontSize(u"<color=235,222,190>" + localText.getText("TXT_KEY_GARRISON_PANEL", ()) + u"</color>", 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, CITY["GarrisonR"][1] + 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_EJECT_CITIZEN, -1, -1)
		self.appendtoHideState(screen, "CityGarrisonTitle", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

		iX, iY, iWidth, iHeight = CITY["Ships"]
		screen.addScrollPanel("CityTransportPanel", u"", iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_EMPTY, False, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
		self.appendtoHideState(screen, "CityTransportPanel", HIDE_TYPE_CITY, HIDE_LEVEL_HIDE)

	# SCORES TABLE
		screen.addPanel("ScoreBackground", u"", u"", True, False, 0, 0, 0, 0, PanelStyles.PANEL_STYLE_HUD_HELP, WidgetTypes.WIDGET_GENERAL, -1, -1 )

		for i in range(gc.getMAX_PLAYERS()):
			szName = "ScoreText" + str(i)
			screen.setText( szName, "Background", u"", CvUtil.FONT_RIGHT_JUSTIFY, 996, 622, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_CONTACT_CIV, i, -1 )
			screen.hide( szName )

		# This should be a forced redraw screen
		screen.setForcedRedraw(True)

		# This should show the screen immidiately and pass input to the game
		screen.showScreen(PopupStates.POPUPSTATE_IMMEDIATE, True)

	# Will update the screen (every 250 MS)
	def updateScreen( self ):

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		messageControl = CyMessageControl()

		# Hide all interface widgets
		bShow = False
		if ( CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY ):
			if (gc.getGame().isPaused()):
				# Pause overrides other messages
				acOutput = localText.getText("SYSTEM_GAME_PAUSED", (gc.getPlayer(gc.getGame().getPausePlayer()).getNameKey(), ))
				screen.setEndTurnState("EndTurnText", acOutput )
				bShow = True
			elif (messageControl.GetFirstBadConnection() != -1):
				# Waiting on a bad connection to resolve
				if (messageControl.GetConnState(messageControl.GetFirstBadConnection()) == 1):
					if (gc.getGame().isMPOption(MultiplayerOptionTypes.MPOPTION_ANONYMOUS)):
						acOutput = localText.getText("SYSTEM_WAITING_FOR_PLAYER", (gc.getPlayer(messageControl.GetFirstBadConnection()).getNameKey(), 0))
					else:
						acOutput = localText.getText("SYSTEM_WAITING_FOR_PLAYER", (gc.getPlayer(messageControl.GetFirstBadConnection()).getNameKey(), (messageControl.GetFirstBadConnection() + 1)))
					screen.setEndTurnState("EndTurnText", acOutput )
					bShow = True
				elif (messageControl.GetConnState(messageControl.GetFirstBadConnection()) == 2):
					if (gc.getGame().isMPOption(MultiplayerOptionTypes.MPOPTION_ANONYMOUS)):
						acOutput = localText.getText("SYSTEM_PLAYER_JOINING", (gc.getPlayer(messageControl.GetFirstBadConnection()).getNameKey(), 0))
					else:
						acOutput = localText.getText("SYSTEM_PLAYER_JOINING", (gc.getPlayer(messageControl.GetFirstBadConnection()).getNameKey(), (messageControl.GetFirstBadConnection() + 1)))
					screen.setEndTurnState("EndTurnText", acOutput )
					bShow = True
			else:
				# Flash select messages if no popups are present
				if ( CyInterface().shouldDisplayWaitingOthers() ):
					acOutput = localText.getText("SYSTEM_WAITING", ())
					screen.setEndTurnState("EndTurnText", acOutput )
					bShow = True
				elif ( CyInterface().shouldDisplayEndTurn() ):
					acOutput = localText.getText("SYSTEM_END_TURN", ())
					screen.setEndTurnState("EndTurnText", acOutput )
					bShow = True
				elif ( CyInterface().shouldDisplayWaitingYou() ):
					acOutput = localText.getText("SYSTEM_WAITING_FOR_YOU", ())
					screen.setEndTurnState("EndTurnText", acOutput )
					bShow = True

		if ( bShow ):
			screen.showEndTurn("EndTurnText")
			if ( CyInterface().isCityScreenUp() ):
				screen.moveItem("EndTurnText", 0, yResolution - 194, -0.1 )
			else:
				screen.moveItem("EndTurnText", 0, yResolution - LOWER_SADDLE_HEIGHT - 24, -0.1 )
		else:
			screen.hideEndTurn("EndTurnText")

		self.updateEndTurnButton()

		if (CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_ADVANCED_START):
			if (CyInterface().isCityScreenUp()):
				screen.hide("ClockText")
			else:
				if (CyUserProfile().isClockOn()):
					screen.setLabel("ClockText", "Background", self.setFontSize(getClockText(), 0), CvUtil.FONT_RIGHT_JUSTIFY, xResolution - 24, 42, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
					screen.show("ClockText")
				else:
					screen.hide("ClockText")
		else:
			screen.hide("ClockText")

		if self.bHudPanelOption:
			self.updateMessagePanel()

		return 0

	# Will redraw the interface
	def redraw( self ):

		# WTP: while the amount dialog is drawn on this screen the interface must not be redrawn: the redraw then treats the city
		# screen like the map (minimap, date, money text, dark goods bar appear); the dirty bits stay set and are handled afterwards
		try:
			if CvScreensInterface.yieldAmountScreen.isHostMain():
				return 0
		except:
			pass

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		if not INITIALIZED:
			self.SetGlobals(screen)

		self.updateNotices()

		# Check Dirty Bits, see what we need to redraw...
		if ( CyInterface().isDirty(InterfaceDirtyBits.MiscButtons_DIRTY_BIT) ):
			# Miscellaneous buttons (civics screen, etc)
			self.updateMiscButtons()
			CyInterface().setDirty(InterfaceDirtyBits.MiscButtons_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.InfoPane_DIRTY_BIT) ):
			# Info Pane Dirty Bit
			# This must come before updatePlotListButtons so that the entity widget appears in front of the stats
			self.updateInfoPaneStrings()
			CyInterface().setDirty(InterfaceDirtyBits.InfoPane_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.PlotListButtons_DIRTY_BIT) ):
			# Plot List Buttons Dirty
			self.updatePlotListButtons()
			CyInterface().setDirty(InterfaceDirtyBits.PlotListButtons_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.SelectionButtons_DIRTY_BIT) ):
			# Selection Buttons Dirty
			self.updateSelectionButtons()
			CyInterface().setDirty(InterfaceDirtyBits.SelectionButtons_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.GameData_DIRTY_BIT) ):
			# Game Data Strings Dirty
			self.updateGameDataStrings()
			CyInterface().setDirty(InterfaceDirtyBits.GameData_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.Help_DIRTY_BIT) ):
			# Help Dirty bit
			self.updateHelpStrings()
			CyInterface().setDirty(InterfaceDirtyBits.Help_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.CityScreen_DIRTY_BIT) ):
			# Selection Data Dirty Bit
			self.updateCityScreen()
			#CyInterface().setDirty(InterfaceDirtyBits.Domestic_Advisor_DIRTY_BIT, True)
			CyInterface().setDirty(InterfaceDirtyBits.CityScreen_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.ResourceTable_DIRTY_BIT) ):
			# Resource Table
			self.updateResourceTable()
			CyInterface().setDirty(InterfaceDirtyBits.ResourceTable_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT) ):
			# Citizen Buttons Dirty
			self.updateCitizenButtons()
			CyInterface().setDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.Score_DIRTY_BIT) or CyInterface().checkFlashUpdate() ):
			# Scores!
			self.updateScoreStrings()
			CyInterface().setDirty(InterfaceDirtyBits.Score_DIRTY_BIT, False)
		if ( CyInterface().isDirty(InterfaceDirtyBits.GlobeInfo_DIRTY_BIT) ):
			# Globeview and Globelayer buttons
			CyInterface().setDirty(InterfaceDirtyBits.GlobeInfo_DIRTY_BIT, False)
			self.updateGlobeviewButtons()

		return 0

	# Will update the end Turn Button
	def updateEndTurnButton( self ):

		global g_eEndTurnButtonState
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		pHeadSelectedCity = CyInterface().getHeadSelectedCity()

		if (CyInterface().shouldDisplayEndTurnButton() and CyInterface().getShowInterface() <= InterfaceVisibility.INTERFACE_HIDE and (not pHeadSelectedCity or CyEngine().isGlobeviewUp())):
			eState = CyInterface().getEndTurnState()
			bShow = False

			if (eState == EndTurnButtonStates.END_TURN_OVER_HIGHLIGHT):
				screen.setEndTurnState("EndTurnButton", u"Red")
				bShow = True
			elif (eState == EndTurnButtonStates.END_TURN_OVER_DARK):
				screen.setEndTurnState("EndTurnButton", u"Red")
				bShow = True
			elif (eState == EndTurnButtonStates.END_TURN_GO ):
				screen.setEndTurnState("EndTurnButton", u"Green")
				bShow = True

			if (bShow):
				screen.showEndTurn("EndTurnButton")
				screen.show("EndTurnLayer")
			else:
				screen.hideEndTurn("EndTurnButton")
				screen.hide("EndTurnLayer")

			if (g_eEndTurnButtonState == eState):
				return

			g_eEndTurnButtonState = eState

		else:
			screen.hideEndTurn("EndTurnButton")
			screen.hide("EndTurnLayer")

		return 0

	# Update the miscellaneous buttons
	# Menfolk: the light around the button of a port where ships of the player wait
	def addPortGlow(self, screen, szPort, iX):
		szName = szPort + "ScreenGlow"
		iSize = self.ADVISOR_BUTTON_SIZE
		screen.addDDSGFC(szName, "Art/Interface/Game Hud/Top_buttons/Ship_waiting.dds", iX, (TOP_CENTER_HUD_HEIGHT - iSize) / 2, iSize, iSize, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
		screen.hide(szName)

	def updatePortGlow(self):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE)
		aWaiting = {}
		if CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp() and gc.getGame().getActivePlayer() >= 0:
			(pUnit, iter) = gc.getActivePlayer().firstUnit()
			while pUnit:
				if pUnit.getDomainType() == DomainTypes.DOMAIN_SEA and not pUnit.isDelayedDeath():
					aWaiting[int(pUnit.getUnitTravelState())] = True
				(pUnit, iter) = gc.getActivePlayer().nextUnit(iter)
		for szPort, eState in (("Europe", UnitTravelStates.UNIT_TRAVEL_STATE_IN_EUROPE), ("Africa", UnitTravelStates.UNIT_TRAVEL_STATE_IN_AFRICA), ("PortRoyal", UnitTravelStates.UNIT_TRAVEL_STATE_IN_PORT_ROYAL)):
			if aWaiting.has_key(int(eState)):
				screen.show(szPort + "ScreenGlow")
			else:
				screen.hide(szPort + "ScreenGlow")

	def updateMiscButtons( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		if (CyInterface().shouldDisplayFlag() and CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW):
			screen.show("CivilizationFlag")
		else:
			screen.hide("CivilizationFlag")

		if (CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW):
			iLevel = 3
		if (CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_HIDE):
			iLevel = 2
		if (CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_HIDE_ALL):
			iLevel = 1
		elif (CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_ADVANCED_START):
			iLevel = 0
		elif (CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_MINIMAP_ONLY):
			iLevel = 1

		if not CyInterface().isCityScreenUp() or iLevel < HIDE_LEVEL_HIDE:
			for szName in CITY_REMADE_TABLES:
				screen.hide(szName)
		if (CyInterface().isCityScreenUp()):
			self.SetHideState(screen, HIDE_TYPE_CITY, iLevel)
			self.applyCityView()
		elif (CyEngine().isGlobeviewUp()):
			self.SetHideState(screen, HIDE_TYPE_GLOBAL, iLevel)
		else:
			self.SetHideState(screen, HIDE_TYPE_MAP, iLevel)
		self.updatePortGlow()

		screen.updateMinimapVisibility()

		return 0

	# Update plot List Buttons
	def updatePlotListButtons( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()
		pHeadSelectedCity = CyInterface().getHeadSelectedCity()

		bHandled = False
		if (CyInterface().shouldDisplayUnitModel() and not CyEngine().isGlobeviewUp() and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and not pHeadSelectedCity):
			if (CyInterface().isCityScreenUp()):
				if ( not bHandled ):
					screen.hide("InterfaceUnitModel")
					bHandled = True

				screen.moveToFront("CityBuildQueue")
				screen.moveToFront("SelectedUnitText")
				screen.moveToFront("SelectedUnitName")

			elif (CyInterface().getHeadSelectedUnit()):
				screen.hide("InterfaceUnitModel")
				screen.moveToFront("SelectedUnitText")
				screen.moveToFront("SelectedUnitName")
				if (not pHeadSelectedCity):
					for iYield in EMPHASIZEYIELDS:
						screen.hide("MapYieldBox" + str(iYield))
						screen.hide("MapYieldIcon" + str(iYield))
						screen.hide("MapYieldEmphasize" + str(iYield))
						screen.hide("MapYieldDe-Emphasize" + str(iYield))

					screen.hide("MapBuildingSelectionMultiList")
					screen.hide("MapCityProductionBar")
					screen.hide("MapCityBuildQueue")
					screen.hide("MapCityLeftPanelShadow")
					screen.hide("MapCityRightPanelShadow")

			else:
				screen.hide("InterfaceUnitModel")
				if (not pHeadSelectedCity):
					for iYield in EMPHASIZEYIELDS:
						screen.hide("MapYieldBox" + str(iYield))
						screen.hide("MapYieldIcon" + str(iYield))
						screen.hide("MapYieldEmphasize" + str(iYield))
						screen.hide("MapYieldDe-Emphasize" + str(iYield))

					screen.hide("MapBuildingSelectionMultiList")
					screen.hide("MapCityProductionBar")
					screen.hide("MapCityBuildQueue")
					screen.hide("MapCityLeftPanelShadow")
					screen.hide("MapCityRightPanelShadow")

		else:
			screen.hide("InterfaceUnitModel")
			if (not pHeadSelectedCity):
				for iYield in EMPHASIZEYIELDS:
					screen.hide("MapYieldBox" + str(iYield))
					screen.hide("MapYieldIcon" + str(iYield))
					screen.hide("MapYieldEmphasize" + str(iYield))
					screen.hide("MapYieldDe-Emphasize" + str(iYield))

				screen.hide("MapBuildingSelectionMultiList")
				screen.hide("MapCityProductionBar")
				screen.hide("MapCityBuildQueue")
				screen.hide("MapCityLeftPanelShadow")
				screen.hide("MapCityRightPanelShadow")

		pPlot = CyInterface().getSelectionPlot()

		screen.hide("PlotListDown")
		screen.hide("PlotListUp")
		screen.hide("MapBuildingSelectionMultiList")
		screen.hide("MapCityProductionBar")
		screen.hide("MapCityBuildQueue")
		screen.hide("MapCityLeftPanelShadow")
		screen.hide("MapCityRightPanelShadow")

		for j in range(gc.getMAX_PLOT_LIST_ROWS()):
			for i in range(self.numPlotListButtons()):
				szString = "PlotListButtonMulti" + str(j * self.numPlotListButtons() + i)
				screen.hide( szString )
				screen.hide( szString + "Health")
				screen.hide( szString + "Icon")

		if ( pPlot and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and not CyEngine().isGlobeviewUp() and not CyInterface().isCityScreenUp() and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_ADVANCED_START):

			iVisibleUnits = CyInterface().getNumVisibleUnits()
			iCount = -(CyInterface().getPlotListColumn())
			bDownArrow = False
			bUpArrow = False

			pPlayer = gc.getPlayer(gc.getGame().getActivePlayer())
			if not CyInterface().isPlotListMultiRow():
				pPlayer.toggleMultiRowPlotList()

			iMaxRows = gc.getMAX_PLOT_LIST_ROWS()
			szPlotListButtonName = "PlotListButtonMulti"

			iCount += CyInterface().getPlotListOffset()
			iSkipped = 0

			CyInterface().cacheInterfacePlotUnits(pPlot)
			for i in range(CyInterface().getNumCachedInterfacePlotUnits()):
				pLoopUnit = CyInterface().getCachedInterfacePlotUnit(i)
				if (pLoopUnit):
					if ((iCount == 0) and (CyInterface().getPlotListColumn() > 0)):
						bDownArrow = True
					elif ((iCount == (iMaxRows * self.numPlotListButtons() - 1)) and ((iVisibleUnits - iCount - CyInterface().getPlotListColumn() + iSkipped) > 1)):
						bUpArrow = True

					if ((iCount >= 0) and (iCount <  self.numPlotListButtons() * iMaxRows)):
						if ((pLoopUnit.getTeam() != gc.getGame().getActiveTeam()) or pLoopUnit.isWaiting()):
							szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_FORTIFY").getPath()

						elif (pLoopUnit.canMove()):
							if (pLoopUnit.hasMoved()):
								szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_HASMOVED").getPath()
							else:
								szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_MOVE").getPath()
						else:
							szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_NOMOVE").getPath()

						szString = szPlotListButtonName + str(iCount)
						screen.changeImageButton( szString, pLoopUnit.getButton() )
						if ( pLoopUnit.getOwner() == gc.getGame().getActivePlayer() ):
							screen.enable(szString, True)
						else:
							screen.enable(szString, False)

						screen.setState(szString, pLoopUnit.IsSelected())
						screen.show( szString )

						# place the health bar
						if (pLoopUnit.isFighting()):
							bShowHealth = False
						else:
							bShowHealth = pLoopUnit.canFight()

						if bShowHealth:
							szStringHealth = szString + "Health"
							screen.setBarPercentage( szStringHealth, InfoBarTypes.INFOBAR_STORED, float( pLoopUnit.currHitPoints() ) / float( pLoopUnit.maxHitPoints() ) )
							if (pLoopUnit.getDamage() >= ((pLoopUnit.maxHitPoints() * 2) / 3)):
								screen.setStackedBarColors(szStringHealth, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_RED)
							elif (pLoopUnit.getDamage() >= (pLoopUnit.maxHitPoints() / 3)):
								screen.setStackedBarColors(szStringHealth, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_YELLOW)
							else:
								screen.setStackedBarColors(szStringHealth, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREEN)
							screen.show( szStringHealth )

						# Adds the overlay first
						szStringIcon = szString + "Icon"
						screen.changeDDSGFC( szStringIcon, szFileName )
						screen.show( szStringIcon )

					iCount += 1

			if (iVisibleUnits > self.numPlotListButtons() * iMaxRows):
				screen.enable("PlotListDown", bDownArrow)
				screen.show("PlotListDown")
				screen.enable("PlotListUp", bUpArrow)
				screen.show("PlotListUp")

		if (not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp()):
			if (pHeadSelectedCity):
				screen.hide("InterfaceMapViewSaddleRight")
				screen.hide("MiniMapRing")

				screen.hide("_FXS_Screen_Bogus_Minimap_Name")
				screen.hide("EndTurnRing")
				screen.hide("EndTurnText")
				screen.show("MapCityLeftPanelShadow")
				screen.show("MapCityRightPanelShadow")

				for i in EMPHASIZEYIELDS:
					screen.show("MapYieldBox" + str(i))
					screen.show("MapYieldIcon" + str(i))
					screen.hide("MapYieldEmphasize" + str(i))
					screen.hide("MapYieldDe-Emphasize" + str(i))

					if pHeadSelectedCity.AI_getEmphasizeYieldCount(i) > 0:
						screen.show("MapYieldEmphasize" + str(i))
					elif pHeadSelectedCity.AI_getEmphasizeYieldCount(i) < 0:
						screen.show("MapYieldDe-Emphasize" + str(i))

				screen.addMultiListControlGFC("MapBuildingSelectionMultiList", u"", 0, DOMESTIC_ADVISOR_HEIGHT + 3, MINIMAP_WIDTH - 3, DOMESTIC_ADVISOR_SPACE - LOWER_SADDLE_HEIGHT - 6, self.BOTTOM_BUTTON_ROWS, BOTTOM_BUTTON_SIZE, BOTTOM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD )
				screen.clearMultiList("MapBuildingSelectionMultiList")

				iCount = 0
				iRow = 0
				bFound = False
				for i in range (gc.getNumUnitClassInfos()):
					eLoopUnit = gc.getCivilizationInfo(pHeadSelectedCity.getCivilizationType()).getCivilizationUnits(i)
					if (eLoopUnit != UnitTypes.NO_UNIT):
						if (pHeadSelectedCity.canTrain(eLoopUnit, False, True)):
							szButton = gc.getPlayer(pHeadSelectedCity.getOwner()).getUnitButton(eLoopUnit)
							screen.appendMultiListButton("MapBuildingSelectionMultiList", szButton, iRow, WidgetTypes.WIDGET_TRAIN, i, -1, False)
							if ( not pHeadSelectedCity.canTrain(eLoopUnit, False, False) ):
								screen.disableMultiListButton("MapBuildingSelectionMultiList", iRow, iCount, szButton)
							elif pHeadSelectedCity.getUnitProduction(eLoopUnit) > 0:
								bUnitTypeInQueue = False
								for i in range(CyInterface().getNumOrdersQueued()):
									if (CyInterface().getOrderNodeType(i)  == OrderTypes.ORDER_TRAIN):
										if CyInterface().getOrderNodeData1(i) == eLoopUnit:
											bUnitTypeInQueue = True
											break
								if not bUnitTypeInQueue:
									screen.enableMultiListPulse("MapBuildingSelectionMultiList", True, iRow, iCount)

							iCount += 1
							bFound = True

				iCount = 0
				iRow += 1
				bFound = False
				for i in range (gc.getNumBuildingClassInfos()):
					eLoopBuilding = gc.getCivilizationInfo(pHeadSelectedCity.getCivilizationType()).getCivilizationBuildings(i)
					if (eLoopBuilding != BuildingTypes.NO_BUILDING):
						if (pHeadSelectedCity.canConstruct(eLoopBuilding, False, True, False)):
							screen.appendMultiListButton("MapBuildingSelectionMultiList", gc.getBuildingInfo(eLoopBuilding).getButton(), iRow, WidgetTypes.WIDGET_CONSTRUCT, i, -1, False )
							if (not pHeadSelectedCity.canConstruct(eLoopBuilding, False, False, False)):
								screen.disableMultiListButton("MapBuildingSelectionMultiList", iRow, iCount, gc.getBuildingInfo(eLoopBuilding).getButton())
							elif pHeadSelectedCity.getBuildingProduction(eLoopBuilding) > 0:
								screen.enableMultiListPulse("MapBuildingSelectionMultiList", True, iRow, iCount)

							iCount += 1
							bFound = True

				iCount = 0
				iRow += 1
				bFound = False
				for i in range (gc.getNumFatherPointInfos()):
					if (pHeadSelectedCity.canConvince(i, False, True)):
						screen.appendMultiListButton("MapBuildingSelectionMultiList", gc.getFatherPointInfo(i).getButton(), iRow, WidgetTypes.WIDGET_CONVINCE, i, -1, False )
						if (not pHeadSelectedCity.canConvince(i, False, False)):
							screen.disableMultiListButton("MapBuildingSelectionMultiList", iRow, iCount, gc.getFatherPointInfo(i).getButton())
						iCount += 1
						bFound = True

				screen.show("MapBuildingSelectionMultiList")

			# MAP BUILD QUEUE
				QueueWidth = LOWER_RIGHT_CORNER_BACKGROUND_WIDTH
				screen.addTableControlGFC("MapCityBuildQueue", 2, xResolution - MINIMAP_WIDTH + 3, DOMESTIC_ADVISOR_HEIGHT + STACK_BAR_HEIGHT + 9, MINIMAP_WIDTH, DOMESTIC_ADVISOR_SPACE - LOWER_SADDLE_HEIGHT - STACK_BAR_HEIGHT * 5 / 2 - 18, False, False, self.SELECTION_PANEL_ROW_HEIGHT, self.SELECTION_PANEL_ROW_HEIGHT, TableStyles.TABLE_STYLE_STANDARD)
				screen.setStyle("MapCityBuildQueue", "Table_EmptyScroll_Style")
				screen.hide("MapCityBuildQueue")
				screen.setTableColumnHeader("MapCityBuildQueue", 0, u"", MINIMAP_WIDTH - (QueueWidth * 3 / 10))
				screen.setTableColumnHeader("MapCityBuildQueue", 1, u"", QueueWidth * 3 / 10)

				iOrders = CyInterface().getNumOrdersQueued()
				iRow = 0

				for i in range(iOrders):
					szLeftBuffer = u""
					szRightBuffer = u""

					if ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_TRAIN ):
						szLeftBuffer = gc.getUnitInfo(CyInterface().getOrderNodeData1(i)).getDescription()
						szRightBuffer = str(pHeadSelectedCity.getUnitProductionTurnsLeft(CyInterface().getOrderNodeData1(i), i))

						if (CyInterface().getOrderNodeSave(i)):
							szLeftBuffer = u"*" + szLeftBuffer

					elif ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_CONSTRUCT ):
						szLeftBuffer = gc.getBuildingInfo(CyInterface().getOrderNodeData1(i)).getDescription()
						szRightBuffer = str(pHeadSelectedCity.getBuildingProductionTurnsLeft(CyInterface().getOrderNodeData1(i), i))

					elif ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_CONVINCE ):
						szLeftBuffer = gc.getFatherPointInfo(CyInterface().getOrderNodeData1(i)).getDescription()

					if i == 0:
						szLeftBuffer = u"<color=255,223,0>" + szLeftBuffer + u"</color>"
						szRightBuffer = u"<color=255,223,0>" + szRightBuffer + u"</color>"

					screen.appendTableRow("MapCityBuildQueue")
					screen.setTableText("MapCityBuildQueue", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_LEFT_JUSTIFY )
					screen.setTableText("MapCityBuildQueue", 1, iRow, szRightBuffer + "  ", "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_RIGHT_JUSTIFY )

					iRow += 1
				screen.show("MapCityBuildQueue")


			# CURRENT PRODUCTION BAR FILL
				fProductionNeeded = float(pHeadSelectedCity.getProductionNeeded(YieldTypes.YIELD_HAMMERS))
				iProductionDiffNoFood = pHeadSelectedCity.getCurrentProductionDifference(True)
				iProductionDiffJustFood = 0
				if (fProductionNeeded > 0):
					iFirst = ((float(pHeadSelectedCity.getProduction())) / fProductionNeeded)
					screen.setBarPercentage("MapCityProductionBar", InfoBarTypes.INFOBAR_STORED, iFirst )
					if ( iFirst == 1 ):
						iSecond = (((float(iProductionDiffNoFood)) / fProductionNeeded) )
					else:
						iSecond = (((float(iProductionDiffNoFood)) / fProductionNeeded) ) / ( 1 - iFirst )
					screen.setBarPercentage("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE, iSecond )
					if ( iFirst + iSecond == 1 ):
						screen.setBarPercentage("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, (((float(iProductionDiffJustFood)) / fProductionNeeded) ) )
					else:
						screen.setBarPercentage("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, (( ((float(iProductionDiffJustFood)) / fProductionNeeded) ) ) / ( 1 - ( iFirst + iSecond ) ) )

			# CURRENT PRODUCTION BAR TEXT
				if (pHeadSelectedCity.isProductionBuilding() or pHeadSelectedCity.isProductionUnit()):
					szBuffer = u"%s" % pHeadSelectedCity.getProductionName()
				elif pHeadSelectedCity.isProduction():
					szBuffer = pHeadSelectedCity.getProductionName()
				else:
					szBuffer = u""

				RedText = False
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					if iYield != YieldTypes.YIELD_HAMMERS:
						if (CyInterface().getOrderNodeType(0) == OrderTypes.ORDER_TRAIN ):
							YieldRequired = gc.getUnitInfo(CyInterface().getOrderNodeData1(0)).getYieldCost(iYield)
						elif (CyInterface().getOrderNodeType(0) == OrderTypes.ORDER_CONSTRUCT):
							YieldRequired = gc.getBuildingInfo(CyInterface().getOrderNodeData1(0)).getYieldCost(iYield)
						else:
							YieldRequired = 0

						if (YieldRequired > 0):
							if (YieldRequired >  pHeadSelectedCity.getYieldStored(iYield) + pHeadSelectedCity.getYieldRushed(iYield)):
								RedText = True
								break
				if (RedText):
					screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_RED)
					screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_WARNING_RATE)
				else:
					screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREAT_PEOPLE_STORED)
					screen.setStackedBarColors("MapCityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_GREAT_PEOPLE_RATE)

				screen.setLabelAt("ProductionText", "MapCityProductionBar", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, UNIT_HEALTH_BAR_WIDTH / 2, STACK_BAR_HEIGHT * 3 / 4, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
				screen.show("MapCityProductionBar")

			self.updateScoreStrings()


		return 0

	# Menfolk: what can be built, as a list: picture and name, the goods needed, the turns. First what can be started now, then in grey what
	# lacks something (the help text tells what). The table is only made anew if something has changed, so it keeps its scroll position
	def updateBuildList( self, pCity, szTable = "CityBuildList", szArea = "List" ):
		kCivilization = gc.getCivilizationInfo(pCity.getCivilizationType())
		pPlayer = gc.getPlayer(pCity.getOwner())
		aiQueued = [[], [], []]
		for i in range(CyInterface().getNumOrdersQueued()):
			iType = CyInterface().getOrderNodeType(i)
			for iKind, eOrder in ((0, OrderTypes.ORDER_CONSTRUCT), (1, OrderTypes.ORDER_TRAIN), (2, OrderTypes.ORDER_CONVINCE)):
				if iType == eOrder:
					aiQueued[iKind].append(CyInterface().getOrderNodeData1(i))

		aSections = []
		aRows = []
		for i in range(gc.getNumBuildingClassInfos()):
			iBuilding = kCivilization.getCivilizationBuildings(i)
			if iBuilding != BuildingTypes.NO_BUILDING and pCity.canConstruct(iBuilding, False, True, False):
				kBuilding = gc.getBuildingInfo(iBuilding)
				bCan = iBuilding in aiQueued[0] or pCity.canConstruct(iBuilding, False, False, False) # (what is in the queue cannot be ordered again)
				aiCost = []
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					aiCost.append(pCity.getBuildingYieldProductionNeeded(iBuilding, iYield))
				aRows.append((not bCan, kBuilding.getDescription(), kBuilding.getButton(), WidgetTypes.WIDGET_CONSTRUCT, i, self.getBuildCost(pCity, aiCost), pCity.getBuildingProductionTurnsLeft(iBuilding, 0), pCity.getBuildingProduction(iBuilding) > 0, iBuilding in aiQueued[0]))
		aSections.append(("TXT_KEY_PEDIA_CATEGORY_BUILDING", aRows))

		aRows = []
		for i in range(gc.getNumUnitClassInfos()):
			iUnit = kCivilization.getCivilizationUnits(i)
			if iUnit != UnitTypes.NO_UNIT and pCity.canTrain(iUnit, False, True):
				bCan = pCity.canTrain(iUnit, False, False)
				aiCost = []
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					aiCost.append(pPlayer.getUnitYieldProductionNeeded(iUnit, iYield))
				aRows.append((not bCan, gc.getUnitInfo(iUnit).getDescription(), pPlayer.getUnitButton(iUnit), WidgetTypes.WIDGET_TRAIN, i, self.getBuildCost(pCity, aiCost), pCity.getUnitProductionTurnsLeft(iUnit, 0), pCity.getUnitProduction(iUnit) > 0, iUnit in aiQueued[1]))
		aSections.append(("TXT_KEY_PEDIA_CATEGORY_UNIT", aRows))

		aRows = []
		for i in range(gc.getNumFatherPointInfos()):
			if pCity.canConvince(i, False, True):
				aRows.append((not pCity.canConvince(i, False, False), gc.getFatherPointInfo(i).getDescription(), gc.getFatherPointInfo(i).getButton(), WidgetTypes.WIDGET_CONVINCE, i, u"", -1, False, i in aiQueued[2]))
		aSections.append(("TXT_KEY_CONCEPT_FATHERS", aRows))

		tKey = (pCity.getID(), CITY[szArea], repr(aSections))
		if tKey == self.dBuildList.get(szTable):
			return
		self.dBuildList[szTable] = tKey

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		iX, iY, iWidth, iHeight = CITY[szArea]
		iIcon = max(SMALL_BUTTON_SIZE, yResolution * 34 / 1000)
		screen.addTableControlGFC(szTable, 3, iX, iY, iWidth, iHeight, False, False, iIcon, iIcon, TableStyles.TABLE_STYLE_STANDARD)
		screen.setStyle(szTable, "Table_EmptyScroll_Style")
		iTurns, iCost = self.getBuildColumns(szArea)
		screen.setTableColumnHeader(szTable, 0, u"", iWidth - iTurns - iCost - SMALL_BUTTON_SIZE)
		screen.setTableColumnHeader(szTable, 1, u"", iCost)
		screen.setTableColumnHeader(szTable, 2, u"", iTurns)
		for szKey, aRows in aSections:
			if len(aRows) == 0:
				continue
			iRow = screen.appendTableRow(szTable)
			screen.setTableRowHeight(szTable, iRow, iIcon + 2)
			screen.setTableText(szTable, 0, iRow, self.setFontSize(u"<color=215,180,110>" + localText.getText(szKey, ()) + u"</color>", 1), "", WidgetTypes.WIDGET_GENERAL, -1, -1, CvUtil.FONT_LEFT_JUSTIFY)
			for bLater in (False, True):
				for bLacks, szName, szButton, eWidget, iData, szCost, iLeft, bBegun, bQueued in aRows:
					if (bLacks and True or False) != bLater:
						continue
					szColor = "235,222,190"
					if bLacks:
						szColor = "140,132,118"
					elif bQueued:
						szColor = "150,205,130" # in the queue
					elif bBegun:
						szColor = "240,205,110" # begun earlier
					szTurns = u""
					if iLeft >= 0 and iLeft < 1000 and not bLacks:
						szTurns = unicode(iLeft)
					iRow = screen.appendTableRow(szTable)
					screen.setTableRowHeight(szTable, iRow, iIcon + 2) # (else a row is only as high as its text and the icons overlap)
					screen.setTableText(szTable, 0, iRow, self.setFontSize(u" <color=" + szColor + u">" + szName + u"</color>", 0), szButton, eWidget, iData, -1, CvUtil.FONT_LEFT_JUSTIFY)
					screen.setTableText(szTable, 1, iRow, self.setFontSize(szCost, 0), "", eWidget, iData, -1, CvUtil.FONT_RIGHT_JUSTIFY)
					screen.setTableText(szTable, 2, iRow, self.setFontSize(u"<color=" + szColor + u">" + szTurns + u"</color>", 0), "", eWidget, iData, -1, CvUtil.FONT_RIGHT_JUSTIFY)

	# Menfolk: the headings of the boxes with the construction list and the current project (or the settlements and the map)
	def drawOrderHeadings( self, screen, pCity ):
		aTexts = []
		iListX, iListY, iListWidth, iHead = CITY["ListHead"]
		iWorkX, iWorkY, iWorkWidth, iHead = CITY["WorkHead"]
		iPad = STACK_BAR_HEIGHT / 2
		if BUILDING_MANAGMENT_PANEL_UP:
			iX, iY, iWidth, iHeight = CITY["List"]
			iTurns, iCost = self.getBuildColumns("List")
			iRight = iX + iWidth - SMALL_BUTTON_SIZE
			aTexts.append(("CityHeadList", localText.getText("TXT_KEY_CITY_BUILD_TITLE", ()), CvUtil.FONT_LEFT_JUSTIFY, iListX + iPad, iListY))
			aTexts.append(("CityHeadNeeds", localText.getText("TXT_KEY_CITY_BUILD_NEEDS", ()), CvUtil.FONT_RIGHT_JUSTIFY, iRight - iTurns, iListY))
			aTexts.append(("CityHeadTurns", localText.getText("TXT_KEY_CITY_BUILD_TURNS", ()), CvUtil.FONT_RIGHT_JUSTIFY, iRight, iListY))
			szProject = localText.getText("TXT_KEY_CITY_BUILD_NOTHING", ())
			szTurns = u""
			if CyInterface().getNumOrdersQueued() > 0:
				szProject = pCity.getProductionName()
				iTurnsLeft = pCity.getProductionTurnsLeft()
				szTurns = self.getTurnsText(iTurnsLeft)
			aTexts.append(("CityHeadWork", szProject, CvUtil.FONT_LEFT_JUSTIFY, iWorkX + iPad, iWorkY))
			aTexts.append(("CityHeadWorkTurns", szTurns, CvUtil.FONT_RIGHT_JUSTIFY, iWorkX + iWorkWidth - iPad, iWorkY))
			aTexts.append(("CityHeadQueue", localText.getText("TXT_KEY_CITY_BUILD_NEXT", ()), CvUtil.FONT_LEFT_JUSTIFY, iWorkX + iPad, CITY["QueueHead"][1]))
		elif MAP_MANAGMENT_PANEL_UP:
			aTexts.append(("CityHeadList", localText.getText("TXT_KEY_CONCEPT_SETTLEMENTS", ()), CvUtil.FONT_LEFT_JUSTIFY, iListX + iPad, iListY))
			aTexts.append(("CityHeadWork", pCity.getName(), CvUtil.FONT_LEFT_JUSTIFY, iWorkX + iPad, iWorkY))
		for szName in CITY_HEADINGS:
			screen.hide(szName)
		self.drawHeadings(screen, aTexts)

	def drawHeadings( self, screen, aTexts ):
		for szName, szText, iJustify, iX, iY in aTexts:
			screen.setLabel(szName, "Background", self.setFontSize(u"<color=215,180,110>" + szText + u"</color>", 0), iJustify, iX, iY + STACK_BAR_HEIGHT / 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
			screen.show(szName)

	# Menfolk: the domestic market, in the place of the imports and exports. The table is only made anew when it changes, so that it
	# stays where the player has scrolled it
	bMarket = False
	def drawMarket( self, screen, pCity ):
		iX, iY, iWidth, iHeight = CITY["Trade"]
		iWidth -= CITY["Buttons"][2] + MAP_EDGE_MARGIN_WIDTH
		iHead = STACK_BAR_HEIGHT * 3 / 2
		aMarket = pCity.getDomesticMarketList()
		aiNet = pCity.calculateNetYieldList()
		iInner = iWidth - SMALL_BUTTON_SIZE # (without the scrollbar)
		aiColumns = [iInner * iPart / 100 for iPart in (28, 11, 11, 11, 11, 9, 9, 10)]
		aRows = []
		iTotal = 0
		for iYield, iDemand, iSold, iPrice, iIncome, bKept in aMarket:
			iTotal += iIncome
			szRate = u""
			if aiNet[iYield] != 0:
				szRate = u"%+d" % aiNet[iYield]
			szSold = u""
			szIncome = u""
			if iSold > 0:
				szSold = u"%d" % iSold
				szIncome = u"%d" % iIncome
			aRows.append((iYield, bKept, iDemand > 0, (u"%d" % pCity.getYieldStored(iYield), szRate, u"%d" % iDemand, szSold, u"%d" % iPrice, szIncome)))
		tKey = (pCity.getID(), iX, iY, iWidth, iHeight, repr(aRows))
		if tKey != self.dBuildList.get("CityMarketTable"):
			tOld = self.dBuildList.get("CityMarketTable")
			self.dBuildList["CityMarketTable"] = tKey
			if tOld is None or tOld[:5] != tKey[:5]:
				screen.addTableControlGFC("CityMarketTable", 8, iX, iY + iHead, iWidth, iHeight - iHead, False, True, SMALL_BUTTON_SIZE, SMALL_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
				screen.setStyle("CityMarketTable", "Table_EmptyScroll_Style")
				for i in range(8):
					screen.setTableColumnHeader("CityMarketTable", i, u"", aiColumns[i])
				for i in range(len(aRows)):
					screen.appendTableRow("CityMarketTable")
			for iRow in range(len(aRows)):
				iYield, bKept, bWanted, aszValues = aRows[iRow]
				szColor = u"<color=235,225,205>"
				if bKept or not bWanted:
					szColor = u"<color=150,145,135>"
				szName = u"%c %s%s</color>" % (gc.getYieldInfo(iYield).getChar(), szColor, gc.getYieldInfo(iYield).getDescription())
				screen.setTableText("CityMarketTable", 0, iRow, u"<font=3>" + szName + u"</font>", "", WidgetTypes.WIDGET_HELP_YIELD, iYield, -1, CvUtil.FONT_LEFT_JUSTIFY)
				for i in range(len(aszValues)):
					screen.setTableText("CityMarketTable", i + 1, iRow, u"<font=3>" + szColor + aszValues[i] + u"</color></font>", "", WidgetTypes.WIDGET_HELP_YIELD, iYield, -1, CvUtil.FONT_RIGHT_JUSTIFY)
				szKeep = u"<color=150,145,135>" + localText.getText("TXT_KEY_DOMESTIC_KEEP", ()) + u"</color>"
				if bKept:
					szKeep = u"<color=240,205,110>" + localText.getText("TXT_KEY_DOMESTIC_KEPT", ()) + u"</color>"
				screen.setTableText("CityMarketTable", 7, iRow, u"<font=3>" + szKeep + u"</font>", "", WidgetTypes.WIDGET_DOMESTIC_MARKET, iYield, -1, CvUtil.FONT_RIGHT_JUSTIFY)
		screen.show("CityMarketTable")
		szIncome = localText.getText("TXT_KEY_DOMESTIC_INCOME", ())
		if iTotal > 0:
			szIncome = u"%s %d" % (szIncome, iTotal)
		aTexts = [("CityMarketHeadGood", localText.getText("TXT_KEY_DOMESTIC_MARKET", ()), CvUtil.FONT_LEFT_JUSTIFY, iX + 4, iY)]
		iRight = iX + aiColumns[0]
		aszHeads = ("Stored", "Rate", "Demand", "Sold", "Price", "Income", "Keep")
		aszTexts = (localText.getText("TXT_KEY_STORED", ()), localText.getText("TXT_KEY_GOODS_SORT_CHANGE", ()), localText.getText("TXT_KEY_DOMESTIC_DEMAND", ()), localText.getText("TXT_KEY_DOMESTIC_SOLD", ()), localText.getText("TXT_KEY_DOMESTIC_PRICE", ()), szIncome, "")
		for i in range(len(aszHeads)):
			iRight += aiColumns[i + 1]
			aTexts.append(("CityMarketHead" + aszHeads[i], aszTexts[i], CvUtil.FONT_RIGHT_JUSTIFY, iRight, iY))
		self.drawHeadings(screen, aTexts)

	# Menfolk: what can be built, in the box on the right in the place of the plots
	def drawLandBuildList( self, screen, pCity ):
		iX, iY, iWidth, iHeight = CITY["LandBox"]
		iTopY = CITY["TileR"][1] + 2
		# on top the current project and the queue, at most three lines high (then with a scrollbar)
		aRows = self.getQueueRows(pCity)
		iIcon = max(SMALL_BUTTON_SIZE, yResolution * 34 / 1000)
		iLines = max(1, min(len(aRows), 3))
		iQueue = iLines * (iIcon + 2) + 6
		iHeadY = iY + iQueue + 2
		iHurry = iIcon + 4 # (the button that buys the current project)
		iListY = iHeadY + iY - iTopY
		CITY["LandList"] = (iX, iListY, iWidth, iY + iHeight - iListY)
		tKey = (pCity.getID(), CITY["LandList"], repr(aRows))
		if tKey != self.dBuildList.get("CityLandQueue"):
			self.dBuildList["CityLandQueue"] = tKey
			iWidth -= iHurry
			screen.addTableControlGFC("CityLandQueue", 2, iX, iY, iWidth, iQueue, False, False, iIcon, iIcon, TableStyles.TABLE_STYLE_STANDARD)
			screen.setStyle("CityLandQueue", "Table_EmptyScroll_Style")
			screen.setTableColumnHeader("CityLandQueue", 0, u"", iWidth * 7 / 10 - SMALL_BUTTON_SIZE)
			screen.setTableColumnHeader("CityLandQueue", 1, u"", iWidth * 3 / 10)
			for i in range(len(aRows)):
				szName, szButton, szTurns = aRows[i]
				szColor = "150,205,130" # (as in the list below)
				if i == 0:
					szColor = "240,205,110"
				iRow = screen.appendTableRow("CityLandQueue")
				screen.setTableRowHeight("CityLandQueue", iRow, iIcon + 2)
				screen.setTableText("CityLandQueue", 0, iRow, self.setFontSize(u" <color=" + szColor + u">" + szName + u"</color>", 0), szButton, WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_LEFT_JUSTIFY)
				screen.setTableText("CityLandQueue", 1, iRow, self.setFontSize(u"<color=" + szColor + u">" + szTurns + u"</color>", 0), "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_RIGHT_JUSTIFY)
			iWidth += iHurry
		screen.show("CityLandQueue")
		screen.setImageButton("CityLandHurry", ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_PURCHASE_UNIT").getPath(), iX + iWidth - iHurry + 2, iY + 2, iIcon, iIcon, WidgetTypes.WIDGET_HURRY, HurryTypes.HURRY_GOLD, -1)
		screen.enable("CityLandHurry", len(aRows) > 0 and pCity.canHurry(HurryTypes.HURRY_GOLD, False))
		screen.show("CityLandHurry")
		szWork = localText.getText("TXT_KEY_CITY_BUILD_CURRENT", ())
		if len(aRows) == 0:
			szWork = localText.getText("TXT_KEY_CITY_BUILD_NOTHING", ())
		iTurns, iCost = self.getBuildColumns("LandList")
		iRight = iX + iWidth - SMALL_BUTTON_SIZE
		self.updateBuildList(pCity, "CityLandBuildList", "LandList")
		screen.show("CityLandBuildList")
		self.drawHeadings(screen, (
			("CityLandHeadWork", szWork, CvUtil.FONT_LEFT_JUSTIFY, iX + 4, iTopY),
			("CityLandHeadGold", self.getHurryText(pCity), CvUtil.FONT_RIGHT_JUSTIFY, iX + iWidth - 2, iTopY),
			("CityLandHeadList", localText.getText("TXT_KEY_CITY_BUILD_TITLE", ()), CvUtil.FONT_LEFT_JUSTIFY, iX + 4, iHeadY),
			("CityLandHeadNeeds", localText.getText("TXT_KEY_CITY_BUILD_NEEDS", ()), CvUtil.FONT_RIGHT_JUSTIFY, iRight - iTurns, iHeadY),
			("CityLandHeadTurns", localText.getText("TXT_KEY_CITY_BUILD_TURNS", ()), CvUtil.FONT_RIGHT_JUSTIFY, iRight, iHeadY)))

	# Menfolk: the current project and the queue behind it: (name, picture, turns)
	def getQueueRows( self, pCity ):
		pPlayer = gc.getPlayer(pCity.getOwner())
		aRows = []
		for i in range(CyInterface().getNumOrdersQueued()):
			iType = CyInterface().getOrderNodeType(i)
			iData = CyInterface().getOrderNodeData1(i)
			if iType == OrderTypes.ORDER_TRAIN:
				szName = gc.getUnitInfo(iData).getDescription()
				if CyInterface().getOrderNodeSave(i):
					szName = u"*" + szName
				aRows.append((szName, pPlayer.getUnitButton(iData), self.getTurnsText(pCity.getUnitProductionTurnsLeft(iData, i))))
			elif iType == OrderTypes.ORDER_CONSTRUCT:
				aRows.append((gc.getBuildingInfo(iData).getDescription(), gc.getBuildingInfo(iData).getButton(), self.getTurnsText(pCity.getBuildingProductionTurnsLeft(iData, i))))
			elif iType == OrderTypes.ORDER_CONVINCE:
				aRows.append((gc.getFatherPointInfo(iData).getDescription(), gc.getFatherPointInfo(iData).getButton(), u""))
		return aRows

	# Menfolk: the gold for which the current project is ready at once; nothing if there is no project or it costs nothing
	def getHurryText( self, pCity ):
		if CyInterface().getNumOrdersQueued() == 0:
			return u""
		iGold = pCity.hurryGold(HurryTypes.HURRY_GOLD)
		if iGold <= 0:
			return u""
		return u"%d%c" % (iGold, CyGame().getSymbolID(FontSymbols.GOLD_CHAR))

	# Menfolk: "2 turns"; nothing if it would never be ready
	def getTurnsText( self, iTurns ):
		if iTurns < 0 or iTurns >= 1000:
			return u""
		return localText.getText("TXT_KEY_INFO_NUM_TURNS", (iTurns, ))

	# Menfolk: width of the columns with the turns and the goods of the construction list
	def getBuildColumns( self, szArea ):
		return (CITY[szArea][2] * 11 / 100, CITY[szArea][2] * 34 / 100)

	# Menfolk: the goods needed besides hammers, red if the city has not enough
	def getBuildCost( self, pCity, aiCost ):
		szCost = u""
		for iYield in range(len(aiCost)):
			if aiCost[iYield] > 0 and iYield != YieldTypes.YIELD_HAMMERS:
				szColor = "200,190,165"
				if gc.getYieldInfo(iYield).isCargo() and pCity.getYieldStored(iYield) < aiCost[iYield]:
					szColor = "240,110,90"
				szCost += u" <color=%s>%d</color>%c" % (szColor, aiCost[iYield], gc.getYieldInfo(iYield).getChar())
		return szCost

	# Will hide and show the selection buttons and their associated buttons
	def updateSelectionButtons( self ):
		global g_pSelectedUnit
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		# Find out our resolution
		pHeadSelectedCity = CyInterface().getHeadSelectedCity()
		pHeadSelectedUnit = CyInterface().getHeadSelectedUnit()
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		# All of the hides...
		screen.hide("AutomateProduction")
		#screen.hide("CityTransportPanel")
		#screen.hide("CityGarrisonPanel")
		screen.hide("TradeRouteText")
		screen.hide("ImportTradeRouteText")
		screen.hide("ExportTradeRouteText")
		screen.hide("CityMarketTable")
		screen.hide("ImportButton")
		screen.hide("ExportButton")
		# teacher list - start - Nightinggale
		screen.hide("TeacherListButton")
		# teacher list - end - Nightinggale
		# R&R, Robert Surcouf, Custom House Popup-Screen START
		screen.hide("CustomHouseButton")
		screen.hide("DomesticMarketButton")
		# R&R, Robert Surcouf, Custom House Popup-Screen END
		screen.hide("ImportLabel")
		screen.hide("ExportLabel")
		screen.hide("CityBuildQueue")
		screen.hide("EmphasizeTable")
		if self.iRightBox != VIEW_BUILD or not CyInterface().isCityScreenUp():
			screen.hide("CityLandBuildList")
			screen.hide("CityLandQueue")
		for szName in CITY_HEADINGS: # (also when the city is left from the construction list)
			screen.hide(szName)

		self.setMinimapButtonVisibility(False)
		self.hideNames(screen, self.dHideNames.get(ACTION_BUTTON_HIDE, []))

		for iYield in range(YieldTypes.NUM_YIELD_TYPES):
			screen.hide("YieldCost" + str(iYield))

		if (not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp() and pHeadSelectedCity):
			for i in EMPHASIZEYIELDS:
				screen.show("MapYieldIcon" + str(i))
				screen.hide("MapYieldEmphasize" + str(i))
				screen.hide("MapYieldDe-Emphasize" + str(i))

				if pHeadSelectedCity.AI_getEmphasizeYieldCount(i) > 0:
					screen.show("MapYieldEmphasize" + str(i))
				elif pHeadSelectedCity.AI_getEmphasizeYieldCount(i) < 0:
					screen.show("MapYieldDe-Emphasize" + str(i))

		if (not CyEngine().isGlobeviewUp() and CyInterface().isCityScreenUp() and pHeadSelectedCity):
			self.setMinimapButtonVisibility(True)

			self.updateGarrisonAndTransports()
			g_pSelectedUnit = 0
			screen.enable("HurryGold", pHeadSelectedCity.canHurry(0, False))

			pPlayer = gc.getPlayer(gc.getGame().getActivePlayer())
			# (the buildings and units that can be made: see updateBuildList)

			if self.iCityView == VIEW_ORDERS:
				self.drawOrderHeadings(screen, pHeadSelectedCity)
			if self.iRightBox == VIEW_BUILD:
				self.drawLandBuildList(screen, pHeadSelectedCity)

		# GOVENOR MANAGMENT PANEL
			if AUTOMATION_MANAGMENT_PANEL_UP:
				screen.hide("InterfaceUnitModel")
				screen.hide("_FXS_Screen_Bogus_Minimap_Name")
				screen.hide("CityList")
				screen.hide("CityBuildList")
#TAC --->
				screen.hide("HurryGold")
#<--- TAC
				screen.hide("MapHighlightButton")
				screen.hide("BuildHighlightButton")
				screen.show("GovernorHighlightButton")

			# EMPHASIZE TABLE
				iRow = 0
				screen.setTableText("EmphasizeTable", 0, iRow, self.setFontSize(localText.getText("TXT_KEY_EMPHASIZE", ()), 1), "", WidgetTypes.WIDGET_EMPHASIZE, -1, -1, CvUtil.FONT_LEFT_JUSTIFY)
				for iYield in EMPHASIZEYIELDS:
					iEmphasize = pHeadSelectedCity.AI_getEmphasizeYieldCount(iYield)
					if iEmphasize == 0:
						szText = localText.getText("TXT_KEY_EMPHASIS_NEUTRAL", (gc.getYieldInfo(iYield).getChar(), ))
					elif iEmphasize > 0:
						szText = localText.getText("TXT_KEY_EMPHASIZED", (gc.getYieldInfo(iYield).getChar(), ))
					else:
						szText = localText.getText("TXT_KEY_DEEMPHASIZED", (gc.getYieldInfo(iYield).getChar(), ))
					iRow += 1
					screen.setTableText("EmphasizeTable", 0, iRow, u"<font=3>%s</font>" % szText, "", WidgetTypes.WIDGET_EMPHASIZE, iYield, -1, CvUtil.FONT_LEFT_JUSTIFY )
				screen.show("EmphasizeTable")

				# R&R, Robert Surcouf, Custom House Popup-Screen START
				iX, iY, iWidth, iHeight = CITY["Trade"]
				iIcon = CITY["Buttons"][2]
				iTable = (iWidth - iIcon - MAP_EDGE_MARGIN_WIDTH * 2) / 2
				iHeader = 3 * STACK_BAR_HEIGHT / 2
				if self.bMarket: # Menfolk: the market takes the place of the imports and exports
					self.drawMarket(screen, pHeadSelectedCity)
				else:
					screen.setButtonGFC("ImportButton", self.setFontSize(localText.getText("TXT_KEY_DEMO_SCREEN_IMPORTS_TEXT", ()), 1), "", iX, iY, iTable, iHeader, WidgetTypes.WIDGET_YIELD_IMPORT_EXPORT, True, -1, ButtonStyles.BUTTON_STYLE_STANDARD)

					# R&R, Robert Surcouf, Custom House Popup-Screen END
					screen.addTableControlGFC("ImportTradeRouteText", 1, iX, iY + iHeader, iTable, iHeight - iHeader, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
					screen.setStyle("ImportTradeRouteText", "Table_EmptyScroll_Style")

					# R&R, Robert Surcouf, Custom House Popup-Screen START
					# R&R mod, vetiarvind, max yield import limit - start
					screen.setButtonGFC("ExportButton", self.setFontSize(localText.getText("TXT_KEY_DEMO_SCREEN_EXPORTS_TEXT", ()), 1), "", iX + iTable + MAP_EDGE_MARGIN_WIDTH, iY, iTable, iHeader, WidgetTypes.WIDGET_CONDENSED_YIELD_IMPORT_EXPORT, False, -1, ButtonStyles.BUTTON_STYLE_STANDARD)
					# R&R mod, vetiarvind, max yield import limit - end
					# R&R, Robert Surcouf, Custom House Popup-Screen END
					screen.addTableControlGFC("ExportTradeRouteText", 1, iX + iTable + MAP_EDGE_MARGIN_WIDTH, iY + iHeader, iTable, iHeight - iHeader, False, False, MEDIUM_BUTTON_SIZE, MEDIUM_BUTTON_SIZE, TableStyles.TABLE_STYLE_STANDARD)
					screen.setStyle("ExportTradeRouteText", "Table_EmptyScroll_Style")

					for iYield in range(YieldTypes.NUM_YIELD_TYPES):
						# transport feeder - start - Nightinggale
						iAutoThreshold = pHeadSelectedCity.getAutoMaintainThreshold(iYield)
						iThreshold     = pHeadSelectedCity.getMaintainLevel(iYield)
						szThreshold = ""
						if (iAutoThreshold > 0):
							szThreshold += " ("
							if (iThreshold < iAutoThreshold):
								szThreshold += unicode(iAutoThreshold) + "/"
							szThreshold += unicode(iThreshold) + ")"
						# transport feeder - end - Nightinggale

						if (pHeadSelectedCity.isExport(iYield)):
							iExportRow = screen.appendTableRow("ExportTradeRouteText")
							szExportText = u"<font=3>%c %s</font>" % (gc.getYieldInfo(iYield).getChar(), gc.getYieldInfo(iYield).getDescription())
							# transport feeder - start - Nightinggale
							#if pHeadSelectedCity.getMaintainLevel(iYield) > 0:
							#	szExportText += " (%s %d)" % (localText.getText("TXT_KEY_TRADE_ROUTE_MAINTAIN", ()), pHeadSelectedCity.getMaintainLevel(iYield))
							szExportText += szThreshold
							# transport feeder - end - Nightinggale
							screen.setTableText("ExportTradeRouteText", 0, iExportRow, u"<font=3>%s</font>" % szExportText, "", WidgetTypes.WIDGET_YIELD_IMPORT_EXPORT, False, -1, CvUtil.FONT_LEFT_JUSTIFY )

						if (pHeadSelectedCity.isImport(iYield)):
							iImportRow = screen.appendTableRow("ImportTradeRouteText")
							szImportText = u"<font=3>%c %s</font>" % (gc.getYieldInfo(iYield).getChar(), gc.getYieldInfo(iYield).getDescription())
							# R&R mod, vetiarvind, max yield import limit - start
							if pHeadSelectedCity.getImportsLimit(iYield) > 0:
								szImportText += " (%s %d)" % (localText.getText("TXT_KEY_TRADE_ROUTE_LIMIT", ()), pHeadSelectedCity.getImportsLimit(iYield))
							# R&R mod, vetiarvind, max yield import limit - end
							# transport feeder - start - Nightinggale
							# turn text green or red for feeder serviced yields
							if (pHeadSelectedCity.isImportFeeder(iYield)):
								if (pHeadSelectedCity.isAutoImportStopped(iYield)):
									szImportText = localText.getText("TXT_KEY_COLOR_NEGATIVE", ()) + szImportText
								else:
									szImportText = localText.getText("TXT_KEY_COLOR_POSITIVE", ()) + szImportText
								szImportText += szThreshold
								szImportText += localText.getText("TXT_KEY_COLOR_REVERT", ())
							# transport feeder - end - Nightinggale
							screen.setTableText("ImportTradeRouteText", 0, iImportRow, szImportText, "", WidgetTypes.WIDGET_YIELD_IMPORT_EXPORT, True, -1, CvUtil.FONT_LEFT_JUSTIFY )

				# teacher list - start - Nightinggale
				screen.setImageButton("TeacherListButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_TEACHER_LIST").getPath(), iX + iWidth - iIcon, iY + 0 * CITY["Buttons"][3], iIcon, iIcon, WidgetTypes.WIDGET_TEACHER_LIST, -1, -1)
				# teacher list - end - Nightinggale
				# R&R, Robert Surcouf, Custom House Popup-Screen START
				screen.setImageButton("CustomHouseButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_CUSTOM_HOUSE").getPath(), iX + iWidth - iIcon, iY + 1 * CITY["Buttons"][3], iIcon, iIcon, WidgetTypes.WIDGET_CUSTOM_HOUSE, -1, -1)
				screen.setImageButton("DomesticMarketButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_DOMESTIC_MARKET").getPath(), iX + iWidth - iIcon, iY + 2 * CITY["Buttons"][3], iIcon, iIcon, WidgetTypes.WIDGET_DOMESTIC_MARKET, -1, -1)
				# R&R, Robert Surcouf, Custom House Popup-Screen END

		# BUILDING MANGMENT PANEL
			elif BUILDING_MANAGMENT_PANEL_UP:
				screen.hide("_FXS_Screen_Bogus_Minimap_Name")
				screen.hide("CityList")
				screen.setState("AutomateProduction", pHeadSelectedCity.isProductionAutomated())

				screen.hide("GovernorHighlightButton")
				screen.hide("MapHighlightButton")
				screen.show("BuildHighlightButton")

				screen.show("AutomateProduction")
				if self.iCityView == VIEW_ORDERS:
					self.updateBuildList(pHeadSelectedCity)
					screen.show("CityBuildList")
#TAC --->
				screen.show("CityProductionBar")
				screen.show("CityProductionBarFrame")
				screen.show("HurryGold")
#<--- TAC
				screen.hide("EmphasizeTable")

				if (CyInterface().shouldDisplayUnitModel() and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL ):
					if (CyInterface().isCitySelection()):
						iOrders = CyInterface().getNumOrdersQueued()
						if (iOrders > 0):
							eOrderNodeType = CyInterface().getOrderNodeType(0)
							if (eOrderNodeType  == OrderTypes.ORDER_TRAIN):
								screen.addUnitGraphicGFC("InterfaceUnitModel", CyInterface().getOrderNodeData1(0), -1, CITY["Picture"][0], CITY["Picture"][1], CITY["Picture"][2], CITY["Picture"][3], WidgetTypes.WIDGET_HELP_SELECTED, -1, -1, -100, 0, 1, False )
							elif (eOrderNodeType == OrderTypes.ORDER_CONSTRUCT):
								screen.addBuildingGraphicGFC("InterfaceUnitModel", CyInterface().getOrderNodeData1(0), CITY["Picture"][0], CITY["Picture"][1], CITY["Picture"][2], CITY["Picture"][3], WidgetTypes.WIDGET_HELP_SELECTED, -1, -1, -20, 30, 0.9, False )
							screen.moveToFront("AutomateProduction")
						else:
							screen.hide("ProductionText")
							screen.hide("AutomateProduction")
						screen.show("CityBuildQueue")

		# MAP MANAGMENT PANEL
			elif MAP_MANAGMENT_PANEL_UP:
				screen.hide("InterfaceUnitModel")
				screen.hide("CityBuildList")
				screen.hide("EmphasizeTable")
#TAC --->
				screen.hide("HurryGold")
#<--- TAC

				iX, iY, iWidth, iHeight = CITY["List"]
				screen.addTableControlGFC("CityList", 2, iX, iY, iWidth, iHeight, False, False, self.SELECTION_PANEL_ROW_HEIGHT, self.SELECTION_PANEL_ROW_HEIGHT, TableStyles.TABLE_STYLE_STANDARD)
				screen.setStyle("CityList", "Table_EmptyScroll_Style")

				screen.setTableColumnHeader("CityList", 0, u"", iWidth - (iWidth * 3 / 10))
				screen.setTableColumnHeader("CityList", 1, u"", iWidth * 3 / 10)
				screen.appendTableRow("CityList")

				pPlayer = gc.getPlayer(gc.getGame().getActivePlayer())
				iRow = 0
				for iCity in range(gc.getActivePlayer().getNumCities()):
					pCity = pPlayer.getCity(iCity)
					if (pCity.getID() != pHeadSelectedCity.getID()):
						screen.appendTableRow("CityList")
						screen.setTableText("CityList", 0, iRow, pCity.getName(), "", WidgetTypes.WIDGET_GOTO_CITY, iCity, -1, CvUtil.FONT_LEFT_JUSTIFY )
						screen.setTableText("CityList", 1, iRow, u" (%d)" %(pCity.getPopulation()), "", WidgetTypes.WIDGET_GOTO_CITY, iCity, -1, CvUtil.FONT_RIGHT_JUSTIFY )
						iRow += 1

				screen.show("CityList")
				screen.show("_FXS_Screen_Bogus_Minimap_Name")

				screen.hide("GovernorHighlightButton")
				screen.hide("BuildHighlightButton")
				screen.show("MapHighlightButton")

		elif (not CyEngine().isGlobeviewUp() and pHeadSelectedUnit and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY):
			if pHeadSelectedCity and not CyInterface().isCityScreenUp():
				self.setMinimapButtonVisibility(False)
			else:
				self.setMinimapButtonVisibility(True)

			if (CyInterface().getInterfaceMode() == InterfaceModeTypes.INTERFACEMODE_SELECTION):
				if (pHeadSelectedUnit.getOwner() == gc.getGame().getActivePlayer() and g_pSelectedUnit != pHeadSelectedUnit):
					g_pSelectedUnit = pHeadSelectedUnit
					iCount = 0
					actions = CyInterface().getActionsToShow()
					self.SADDLE_BUTTON_SIZE = LARGE_BUTTON_SIZE * 2

					iTotalActions = 0
					if CyInterface().canCreateGroup():
						iTotalActions += 1
					if CyInterface().canDeleteGroup():
						iTotalActions += 1
					iTotalActions += len(actions)

					ACTION_BUTTON_X_BEGIN = xResolution - RIGHT_PANEL_WIDTH
					ACTION_BUTTON_X_STEP = LARGE_BUTTON_SIZE * 3 / 2

					iMaxSpace = ACTION_BUTTON_X_BEGIN - SADDLE_HEIGHT
					iSpaceNeeded = len(range(iTotalActions)) * ACTION_BUTTON_X_STEP

					if iSpaceNeeded > iMaxSpace:
						ACTION_BUTTON_X_STEP = ACTION_BUTTON_X_STEP * iMaxSpace / iSpaceNeeded

					ActionButtonList = []
					for i in actions:
						if CyInterface().canHandleAction(i, True):
							Xcord = ACTION_BUTTON_X_BEGIN - iCount * ACTION_BUTTON_X_STEP - LARGE_BUTTON_SIZE
							Ycord = yResolution - SADDLE_HEIGHT / 8
							szName = "ActionButton" + str(iCount)
							szActionArt = gc.getActionInfo(i).getButton()
							if gc.getActionInfo(i).getMissionType() == MissionTypes.MISSION_HEAL and pHeadSelectedUnit.getDomainType() == DomainTypes.DOMAIN_SEA: # Menfolk: a ship is repaired
								szActionArt = "Art/Interface/Game Hud/Actions/Menfolk_repair.dds"
							screen.setImageButton(szName, szActionArt, int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_ACTION, i, -1)
							screen.setImageShape(szName, ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
							screen.setHitMargins(szName, 18, 18)
							if not CyInterface().canHandleAction(i, False):
								screen.overlayButtonGFC(szName, ArtFileMgr.getInterfaceArtInfo("INTERFACE_DISABLED_BUTTON").getPath())
							elif pHeadSelectedUnit.isActionRecommended(i):
								screen.overlayButtonGFC(szName, ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
							ActionButtonList.append(szName)

							# Menfolk: the gold that healing or a promotion costs, on the lower part of the button; red without enough gold
							iGold = pHeadSelectedUnit.getActionGoldCost(i)
							if iGold > 0:
								szGold = str(iGold)
								if not CyInterface().canHandleAction(i, False):
									szGold = localText.changeTextColor(szGold, ColorTypes.COLOR_RED)
								szGold = u"<font=3>" + szGold + (u"%c" % CyGame().getSymbolID(FontSymbols.GOLD_CHAR)) + u"</font>"
								szName = "ActionGold" + str(iCount)
								screen.setLabel(szName, "Background", szGold, CvUtil.FONT_CENTER_JUSTIFY, int(Xcord), int(Ycord) + LARGE_BUTTON_SIZE / 6, -0.5, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
								screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
								ActionButtonList.append(szName)

							iCount += 1

					if (CyInterface().canCreateGroup()):
						Xcord = ACTION_BUTTON_X_BEGIN - iCount * ACTION_BUTTON_X_STEP - LARGE_BUTTON_SIZE
						Ycord = yResolution - SADDLE_HEIGHT / 8
						screen.setImageButton("CreateGroupButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_BUTTONS_CREATEGROUP").getPath(), int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_CREATE_GROUP, -1, -1)
						screen.setImageShape("CreateGroupButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
						screen.setHitMargins("CreateGroupButton", 18, 18)
						ActionButtonList.append("CreateGroupButton")

						iCount += 1

					if (CyInterface().canDeleteGroup()):
						Xcord = ACTION_BUTTON_X_BEGIN - iCount * ACTION_BUTTON_X_STEP - LARGE_BUTTON_SIZE
						Ycord = yResolution - SADDLE_HEIGHT / 8
						screen.setImageButton("DeleteGroupButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_BUTTONS_SPLITGROUP").getPath(), int(Xcord) - LARGE_BUTTON_SIZE, int(Ycord) - LARGE_BUTTON_SIZE, LARGE_BUTTON_SIZE * 2, LARGE_BUTTON_SIZE * 2, WidgetTypes.WIDGET_DELETE_GROUP, -1, -1)
						screen.setImageShape("DeleteGroupButton", ImageShapes.IMAGE_SHAPE_ELLIPSE, -1)
						screen.setHitMargins("DeleteGroupButton", 18, 18)
						ActionButtonList.append("DeleteGroupButton")

						iCount += 1

					self.dHideNames[ACTION_BUTTON_HIDE] = ActionButtonList

		elif (CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY):
			screen.hide("CityBuildList")
			screen.hide("EmphasizeTable")
			self.setMinimapButtonVisibility(True)

		if CyInterface().isCityScreenUp():
			self.applyCityView()

		return 0
	# Will update the citizen buttons
	def updateCitizenButtons( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		self.hideNames(screen, self.dHideNames.get(CITIZEN_HIDE, []))

		if (CyInterface().isCityScreenUp()):
			CitizenHideList = []

		# ON PLOT WORKERS
###=====City Radius 2 (NeverMind)===1/2=====###
			city_radius = self.getShownDiameter()
			pHeadSelectedCity = CyInterface().getHeadSelectedCity()
			iPlotSize = CITY["MapSize"] / city_radius
			if pHeadSelectedCity:
				iPlotSize = self.getCityPlotSize(pHeadSelectedCity)
				self.drawTown(pHeadSelectedCity)
			ButtonSize = min(iPlotSize * 94 / 100, self.getPlotPeople()) # (with few and large plots the colonists do not grow with them)

			self.applyCityView()
			if (pHeadSelectedCity.getPopulation() == 0): # TAC abandon city
				return # TAC abandon city- Required to correct graphical bugginess when viewing a pop 0 city

		# IN CITY WORKERS
			pHeadSelectedCity = CyInterface().getHeadSelectedCity()
			pHeadSelectedUnit = CyInterface().getHeadSelectedUnit()

			if (self.iCityView == VIEW_BUILDINGS and pHeadSelectedCity and CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW):
				CitizenProfessionIndexArray = []
				CitizenSpecialBuildingIndexArray = []
				CitizenBarCount = 0
				for iProfession in range(gc.getNumProfessionInfos()):
					CitizenProfessionIndexArray.append([])

				for iSpecialBuilding in range(gc.getNumSpecialBuildingInfos()):
					CitizenSpecialBuildingIndexArray.append([])

				for j in range(pHeadSelectedCity.getPopulation()):
					# R&R, Robert Surcouf, Rebellion Fix START
					pCitizen = pHeadSelectedCity.getPopulationUnitByIndex(j)
					if pCitizen.getProfession() != ProfessionTypes.NO_PROFESSION:
						CitizenProfessionIndexArray[pCitizen.getProfession()].append(pCitizen)
						CitizenSpecialBuildingIndexArray[gc.getProfessionInfo(pCitizen.getProfession()).getSpecialBuilding()].append(pCitizen)
					CitizenBarCount += 1
					# R&R, Robert Surcouf, Rebellion Fix START
#MultipleYieldsProduced Start
				for iProfession in range(gc.getNumProfessionInfos()):
					if (not gc.getProfessionInfo(iProfession).isWorkPlot() and gc.getProfessionInfo(iProfession).isCitizen()):
						if gc.getCivilizationInfo(pHeadSelectedCity.getCivilizationType()).isValidProfession(iProfession):
							iSpecialBuildingType = gc.getProfessionInfo(iProfession).getSpecialBuilding()
							iYield = gc.getProfessionInfo(iProfession).getYieldsProduced(0)
							CityBuilding = -1
#MultipleYieldsProduced End

				for iBuilding in range(gc.getNumBuildingInfos()):
					if (pHeadSelectedCity.isHasBuilding(iBuilding)):
						iSpecialBuildingType = gc.getBuildingInfo(iBuilding).getSpecialBuildingType()
						CityBuilding = iBuilding

						iProfession = -1
						iSecondYield = -1
						bFirstYield = True
						if (gc.getBuildingInfo(CityBuilding).getMaxWorkers() >= 0):
							for iArrayProfession in range(gc.getNumProfessionInfos()):
								if (gc.getProfessionInfo(iArrayProfession).getSpecialBuilding() == iSpecialBuildingType):
									if (not gc.getProfessionInfo(iArrayProfession).isWorkPlot() and gc.getProfessionInfo(iArrayProfession).isCitizen()):
										if gc.getCivilizationInfo(pHeadSelectedCity.getCivilizationType()).isValidProfession(iArrayProfession):
											if (bFirstYield == True):
												iYield = gc.getProfessionInfo(iArrayProfession).getYieldsProduced(0) #MultipleYieldsProduced Start
												iProfession = iArrayProfession
												bFirstYield = False
											else:
												iSecondYield = gc.getProfessionInfo(iArrayProfession).getYieldsProduced(0) #MultipleYieldsProduced Start

							if (CityBuilding != -1 and iProfession != -1):
								ButtonSize = self.dTownPeople.get(iSpecialBuildingType, BUILDING_GRID[iSpecialBuildingType][3] * 80 / 100)
								iFeet = self.getTownFeet(iSpecialBuildingType, CityBuilding) + ButtonSize * 4 / 100 # (the pictures end a little below the feet)


								bHasYield = (pHeadSelectedCity.getBaseRawYieldProduced(iYield) != 0 or pHeadSelectedCity.getRawYieldConsumed(iYield) != 0)

								if (gc.getBuildingInfo(CityBuilding).getMaxWorkers() > 0):
									CitizenSpacing = BUILDING_GRID[iSpecialBuildingType][3] / gc.getBuildingInfo(iBuilding).getMaxWorkers()
								else:
									CitizenSpacing = ButtonSize / 2

								#RWL for SpecialBuilding Trade
								if (CityBuilding != -1):
									screen.show("ProductionBox" + str(iSpecialBuildingType))
									screen.show("WtpBarClick" + str(iSpecialBuildingType)) # WTP: the click button of the bar
									szName = "YieldOutPutIcon" + str(iYield)
									self.dBarSpecial[szName] = iSpecialBuildingType # WTP: a click on the bar opens the upgrade panel of the building
									# Menfolk: a building that makes goods shows them with their stock; they can be dragged onto a ship or the transport button
									aiGoodsMade = self.dTownGoods.get(iSpecialBuildingType, [])
									if len(aiGoodsMade) > 0:
										# its bar has the icon and, if one good is made, the production; that of several goods stands beside each of them
										aiMadeNow = []
										for iGood in aiGoodsMade:
											if pHeadSelectedCity.getBaseRawYieldProduced(iGood) > 0:
												aiMadeNow.append(iGood)
										iBarX = BUILDING_GRID[iSpecialBuildingType][0] + STACK_BAR_HEIGHT
										iBarY = BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][4]
										iIconSize = STACK_BAR_HEIGHT * 5 / 4
										szArt = gc.getYieldInfo(aiGoodsMade[0]).getIcon()
										iIconGood = aiGoodsMade[0]
										if len(aiMadeNow) == 1:
											iIconGood = aiMadeNow[0]
											szArt = gc.getYieldInfo(iIconGood).getIcon()
										elif len(aiGoodsMade) > 1 and iSecondYield in aiGoodsMade and gc.getYieldInfo(iSecondYield).getCombiIcon():
											szArt = gc.getYieldInfo(iSecondYield).getCombiIcon()
										szName = "BuildingBarIcon" + str(iSpecialBuildingType)
										self.dBarSpecial[szName] = iSpecialBuildingType
										screen.addDDSGFC(szName, szArt, iBarX - STACK_BAR_HEIGHT / 4, iBarY + STACK_BAR_HEIGHT * 3 / 8 - iIconSize / 2, iIconSize, iIconSize, WidgetTypes.WIDGET_HELP_YIELD, iIconGood, -1)
										bBeside = self.drawBuildingGoods(screen, pHeadSelectedCity, iSpecialBuildingType, self.getGoodsAtBuilding(pHeadSelectedCity, iSpecialBuildingType), len(aiMadeNow) > 1, CitizenHideList)
										if len(aiMadeNow) > 0 and not bBeside:
											SzText = u""
											for iGood in aiMadeNow:
												iProduced = pHeadSelectedCity.calculateActualYieldProduced(iGood)
												iMissing = pHeadSelectedCity.getBaseRawYieldProduced(iGood) - iProduced
												if len(aiMadeNow) == 1:
													SzText = u"<color=76,230,153>+%d</color>" % (iProduced + iMissing)
													if iMissing > 0:
														SzText += u"<color=252,145,105> -%d</color>" % iMissing
												else:
													# no room beside the goods: what is really made of each, in the order of the goods
													if SzText != u"":
														SzText += u"<color=255,255,255>/</color>"
													SzText += u"<color=76,230,153>%d</color>" % iProduced
											szAmount = "BuildingBarText" + str(iSpecialBuildingType)
											self.dBarSpecial[szAmount] = iSpecialBuildingType
											screen.setLabelAt(szAmount, "ProductionBox" + str(iSpecialBuildingType), self.setFontSize(SzText, 0), CvUtil.FONT_RIGHT_JUSTIFY, BUILDING_GRID[iSpecialBuildingType][3] - STACK_BAR_HEIGHT / 2, STACK_BAR_HEIGHT * 2 / 5, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_YIELD, iIconGood, -1)
											screen.show(szAmount)
											CitizenHideList.append(szAmount)
										CitizenHideList.append("ProductionBox" + str(iSpecialBuildingType))
										CitizenHideList.append("WtpBarClick" + str(iSpecialBuildingType))
									elif (iSecondYield < 0 or iSecondYield >= YieldTypes.NUM_YIELD_TYPES or iSecondYield == iYield):
										screen.addDDSGFC(szName, gc.getYieldInfo(iYield).getIcon(), BUILDING_GRID[iSpecialBuildingType][0] + (STACK_BAR_HEIGHT / 2), BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][4] - (STACK_BAR_HEIGHT * 3 / 8), STACK_BAR_HEIGHT * 3 / 2, STACK_BAR_HEIGHT * 3 / 2, WidgetTypes.WIDGET_HELP_YIELD, iYield, -1)
									else:
										# R&R, we do not show the first icon any more, if we have MultipleProfessionsPerBuilding
										# screen.addDDSGFC(szName, gc.getYieldInfo(iYield).getIcon(), BUILDING_GRID[iSpecialBuildingType][0] + (STACK_BAR_HEIGHT / 2), BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][2] - (BUILDING_GRID[iSpecialBuildingType][2] / 6) + STACK_BAR_HEIGHT, STACK_BAR_HEIGHT * 3 / 2, STACK_BAR_HEIGHT * 3 / 2, WidgetTypes.WIDGET_HELP_TWO_YIELDS, iYield, iSecondYield)
										szSecondName = "SecondYieldOutPutIcon" + str(iSecondYield) #the second icon must not use "szName", or it replaces the former icon
										screen.addDDSGFC(szSecondName, gc.getYieldInfo(iSecondYield).getCombiIcon(), BUILDING_GRID[iSpecialBuildingType][0] + (STACK_BAR_HEIGHT / 2), BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][4] - (STACK_BAR_HEIGHT * 3 / 8), STACK_BAR_HEIGHT * 3 / 2, STACK_BAR_HEIGHT * 3 / 2, WidgetTypes.WIDGET_HELP_TWO_YIELDS, iYield, iSecondYield)
										self.dBarSpecial[szSecondName] = iSpecialBuildingType
										CitizenHideList.append(szSecondName)
									CitizenHideList.append(szName)

								else:
									screen.hide("ProductionBox" + str(iSpecialBuildingType))
									screen.hide("WtpBarClick" + str(iSpecialBuildingType))

								ProfessionCount = len(CitizenSpecialBuildingIndexArray[iSpecialBuildingType])
								for GroupIndex in range(ProfessionCount):
									pCitizen = CitizenSpecialBuildingIndexArray[iSpecialBuildingType][GroupIndex]

									if (pCitizen.isColonistLocked()):
										szName = "CitizenButtonLock" + str(pCitizen.getID())
										#screen.addDDSGFC(szName, ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_CITIZEN_LOCK").getPath(), BUILDING_GRID[iSpecialBuildingType][0] + (CitizenSpacing * GroupIndex) + (CitizenSpacing / 2) - (STACK_BAR_HEIGHT / 3), BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][2] - (ButtonSize) - (STACK_BAR_HEIGHT * 2 / 3), STACK_BAR_HEIGHT * 4 / 3, STACK_BAR_HEIGHT * 4 / 3, WidgetTypes.WIDGET_GENERAL, -1, -1)
										screen.addDDSGFC(szName, ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_CITIZEN_LOCK_GLOW").getPath(), BUILDING_GRID[iSpecialBuildingType][0] + (CitizenSpacing * GroupIndex) + (CitizenSpacing / 2) + STACK_BAR_HEIGHT - ButtonSize / 4, iFeet - ButtonSize / 4, ButtonSize/2, ButtonSize/4, WidgetTypes.WIDGET_GENERAL, -1, -1)


										CitizenHideList.append(szName)

									szName = "CitizenButton" + str(iProfession) + "-" + str(GroupIndex)
									screen.addDragableButton(szName, pCitizen.getFullLengthIcon(), "", BUILDING_GRID[iSpecialBuildingType][0] + (CitizenSpacing * GroupIndex) + (CitizenSpacing / 2) + STACK_BAR_HEIGHT - ButtonSize / 4, iFeet - ButtonSize, ButtonSize / 2, ButtonSize, WidgetTypes.WIDGET_CITIZEN, pCitizen.getID(), -1, ButtonStyles.BUTTON_STYLE_IMAGE)
									CitizenHideList.append(szName)

								for iSlot in range (gc.getBuildingInfo(CityBuilding).getMaxWorkers() - ProfessionCount):
									szName = "CitizenSlot" + str(iProfession) + "-" + str(iSlot)
									screen.addDDSGFC(szName, "Art/Interface/Screens/City_Management/Menfolk_citizen_slot.dds", BUILDING_GRID[iSpecialBuildingType][0] + (CitizenSpacing * (iSlot + ProfessionCount)) + (CitizenSpacing / 2) + STACK_BAR_HEIGHT - ButtonSize / 4, iFeet - ButtonSize, ButtonSize / 2, ButtonSize, WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING, iSpecialBuildingType, CityBuilding) # (with the kind of building, so that the free place shows the help of the building)
									CitizenHideList.append(szName)

								if len(aiGoodsMade) > 0:
									continue # (drawBuildingGoods has shown the production)
								SzText = ""
								bTwoYields = False
								for iArrayProfession in range(gc.getNumProfessionInfos()):
									if (gc.getProfessionInfo(iArrayProfession).getSpecialBuilding() == iSpecialBuildingType):
										if (not gc.getProfessionInfo(iArrayProfession).isWorkPlot() and gc.getProfessionInfo(iArrayProfession).isCitizen()):
											if gc.getCivilizationInfo(pHeadSelectedCity.getCivilizationType()).isValidProfession(iArrayProfession):
												iAmountYield = gc.getProfessionInfo(iArrayProfession).getYieldsProduced(0) #MultipleYieldsProduced Start
												ProducedYield = pHeadSelectedCity.getBaseRawYieldProduced(iAmountYield)
												UnproducedYield = ProducedYield - pHeadSelectedCity.calculateActualYieldProduced(iAmountYield)
												if (bTwoYields == False):
													if (ProducedYield > 0):
														bTwoYields = True
														SzText += u"<color=76,230,153> +" + str(ProducedYield) + "</color>"
													if (UnproducedYield > 0):
														SzText += u"<color=252,145,105> -" + str(UnproducedYield) + "</color>"
												else:
													if (iAmountYield != iYield):
														if (ProducedYield > 0):
															SzText += u"<color=255,255,255> /" + "</color>"
															SzText += u"<color=76,230,153> +" + str(ProducedYield) + "</color>"
														if (UnproducedYield > 0):
															SzText += u"<color=252,145,105> -" + str(UnproducedYield) + "</color>"

								szName = "WorkerOutputText" + str(iYield)
								self.dBarSpecial[szName] = iSpecialBuildingType
								if (iSecondYield == -1 or iSecondYield == iYield):
									screen.setLabelAt(szName, "ProductionBox" + str(iSpecialBuildingType), self.setFontSize(SzText , 0), CvUtil.FONT_RIGHT_JUSTIFY, (BUILDING_GRID[iSpecialBuildingType][3] + STACK_BAR_HEIGHT) *2 / 3, STACK_BAR_HEIGHT *2 /5, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_YIELD, iYield, -1)
								else:
									screen.setLabelAt(szName, "ProductionBox" + str(iSpecialBuildingType), self.setFontSize(SzText , 0), CvUtil.FONT_RIGHT_JUSTIFY, (BUILDING_GRID[iSpecialBuildingType][3] + STACK_BAR_HEIGHT) *2 / 3, STACK_BAR_HEIGHT *2 /5, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_TWO_YIELDS, iYield, iSecondYield)

								CitizenHideList.append(szName)
								CitizenHideList.append("ProductionBox" + str(iSpecialBuildingType)) # R&R, Robert Surcouf Fix Production box
								CitizenHideList.append("WtpBarClick" + str(iSpecialBuildingType))
							elif iSpecialBuildingType == self.iTownMarket and iSpecialBuildingType in self.dTown:
								# Menfolk: nobody can work in the market (its goods are not in this game): its bar shows what was earned there in the last turn
								szSpecial = str(iSpecialBuildingType)
								iBarX = BUILDING_GRID[iSpecialBuildingType][0] + STACK_BAR_HEIGHT
								iBarY = BUILDING_GRID[iSpecialBuildingType][1] + BUILDING_GRID[iSpecialBuildingType][4]
								iIconSize = STACK_BAR_HEIGHT * 5 / 4
								screen.show("ProductionBox" + szSpecial)
								screen.show("WtpBarClick" + szSpecial)
								self.dBarSpecial["BuildingBarIcon" + szSpecial] = iSpecialBuildingType
								screen.addDDSGFC("BuildingBarIcon" + szSpecial, ArtFileMgr.getInterfaceArtInfo("SCREEN_GOLD_PILE").getPath(), iBarX - STACK_BAR_HEIGHT / 4, iBarY + STACK_BAR_HEIGHT * 3 / 8 - iIconSize / 2, iIconSize, iIconSize, WidgetTypes.WIDGET_GENERAL, -1, -1)
								self.dBarSpecial["BuildingBarText" + szSpecial] = iSpecialBuildingType
								szGold = u"<color=76,230,153>+%d</color>" % pHeadSelectedCity.getMarketGold()
								screen.setLabelAt("BuildingBarText" + szSpecial, "ProductionBox" + szSpecial, self.setFontSize(szGold, 0), CvUtil.FONT_RIGHT_JUSTIFY, (BUILDING_GRID[iSpecialBuildingType][3] + STACK_BAR_HEIGHT) * 2 / 3, STACK_BAR_HEIGHT * 2 / 5, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
								screen.show("BuildingBarText" + szSpecial)
								for szName in ("BuildingBarIcon", "BuildingBarText", "ProductionBox", "WtpBarClick"):
									CitizenHideList.append(szName + szSpecial)
							else:
								screen.hide("ProductionBox" + str(iSpecialBuildingType))
								screen.hide("WtpBarClick" + str(iSpecialBuildingType))
				#Androrc End

			self.drawTiles(screen, pHeadSelectedCity, CitizenHideList)
			self.drawPlaces(screen, pHeadSelectedCity, CitizenHideList)
			self.drawProject(screen, pHeadSelectedCity)
			CitizenHideList.extend(TOWN_PROJECT_PARTS)
			self.dHideNames[CITIZEN_HIDE] = CitizenHideList
			self.updateGarrisonAndTransports()
			self.updateResourceTable()

		return 0

	# Menfolk: the transport view: a card for each ship and wagon, with its picture, its hold and its orders. The cards have the shape
	# (tall: the hold below the picture; wide: beside it) and the number of columns that make pictures and hold the largest
	def drawShips( self, screen, apShips, iNumUnits ):
		szPanel = "CityTransportPanel"
		iGap = max(4, yResolution * 8 / 1000)
		iAreaWidth = CITY["Ships"][2] - SMALL_BUTTON_SIZE
		iAreaHeight = CITY["Ships"][3] - iGap
		iHead = STACK_BAR_HEIGHT * 5 / 4
		if len(apShips) == 0:
			self.addShipLabel(screen, "ShipNone", localText.getText("TXT_KEY_MENFOLK_SHIP_NONE", ()), 0, CvUtil.FONT_CENTER_JUSTIFY, iAreaWidth / 2, iAreaHeight / 2)
			return

		iMostCargo = 2
		for pShip in apShips:
			iMostCargo = max(iMostCargo, pShip.getHoldCells())
		iMostOrders = len(SHIP_ORDERS_LEFT)
		for pShip in apShips:
			iOrders = len(SHIP_ORDERS_LEFT)
			for tOrder in SHIP_ORDERS_RIGHT:
				if pShip.getCityOrderState(tOrder[0]) != 0:
					iOrders += 1
			iMostOrders = max(iMostOrders, iOrders)
		iCount = STACK_BAR_HEIGHT * 3 / 4 # the amounts stand below the goods
		tBest = None
		for iColumns in range(1, min(2, len(apShips)) + 1):
			iRows = (len(apShips) + iColumns - 1) / iColumns
			iHeight = max((iAreaHeight - iGap * (iRows - 1)) / iRows, yResolution * 23 / 100) # (more ships: the list scrolls)
			iInner = iHeight - iHead - iGap * 2
			for bWide, iCellRows in ((False, 1), (False, 2), (False, 3), (True, 1), (True, 2), (True, 3)):
				iMostInRow = (iMostCargo + iCellRows - 1) / iCellRows
				iWidth = (iAreaWidth - iGap * (iColumns - 1)) / iColumns
				if bWide:
					iWidth = min(iWidth, iHeight * 5 / 2)
					iPicture = min(iInner * 85 / 100, iWidth * 42 / 100)
					iHold = iWidth - iPicture - iGap * 2
				else:
					iWidth = min(iWidth, iHeight * 5 / 4)
					iHold = iWidth - iGap * 2
				iButton = min(yResolution * 58 / 1000, iHold * 10 / (iMostOrders * 10 + 3), iInner * 30 / 100)
				iCell = min(iHold / iMostInRow - 2, yResolution * 75 / 1000, (iInner - iButton - iGap - iHead * bWide) / iCellRows - 2 - iCount)
				if not bWide:
					iPicture = min(iWidth - iGap * 2, iInner - iCellRows * (iCell + 2 + iCount) - iButton - iGap)
				if min(iPicture, iCell, iButton) < 8:
					continue
				iValue = min(iPicture, yResolution * 32 / 100) + iCell * 2 + iButton * 2
				if iButton < yResolution * 30 / 1000:
					iValue -= yResolution * 15 / 100 # (hard to hit)
				if iCell < yResolution * 45 / 1000:
					iValue -= (yResolution * 45 / 1000 - iCell) * 8 # (the goods are hard to see)
				if iPicture < yResolution * 85 / 1000:
					iValue -= (yResolution * 85 / 1000 - iPicture) * 4
				if iHeight * iRows + iGap * (iRows - 1) > iAreaHeight:
					iValue -= yResolution * 10 / 100 + yResolution * 15 / 100 * (iHeight * iRows - iAreaHeight) / iAreaHeight # (needs scrolling)
				if tBest is None or iValue > tBest[0]:
					tBest = (iValue, iColumns, iRows, bWide, iWidth, iHeight, iPicture, iHold, iCell, iButton, iMostInRow)
		if tBest is None:
			return
		iValue, iColumns, iRows, bWide, iWidth, iHeight, iPicture, iHold, iCell, iButton, iMostInRow = tBest
		iLeft = max(0, (iAreaWidth - iColumns * iWidth - (iColumns - 1) * iGap) / 2)
		iTop = max(0, (iAreaHeight - iRows * iHeight - (iRows - 1) * iGap) / 2)

		for i in range(len(apShips)):
			pShip = apShips[i]
			iShip = pShip.getID()
			iX = iLeft + (i % iColumns) * (iWidth + iGap)
			iY = iTop + (i / iColumns) * (iHeight + iGap)
			eDrop = WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_TRANSPORT
			szArt = "Art/Interface/Screens/City_Management/Menfolk_"
			# (a drop anywhere on the card goes on board)
			self.addShipPicture(screen, "ShipCard" + str(i), szArt + "edge.dds", iX, iY, iWidth, iHeight, eDrop, iShip)
			self.addShipPicture(screen, "ShipCardInside" + str(i), szArt + "panel.dds", iX + 1, iY + 1, iWidth - 2, iHeight - 2, eDrop, iShip)
			self.addShipPicture(screen, "ShipCardHead" + str(i), szArt + "shade.dds", iX + 2, iY + 2, iWidth - 4, iHead, eDrop, iShip)
			self.addShipLabel(screen, "ShipName" + str(i), self.fitText(pShip.getName(), iWidth - iGap * 2), 0, CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + 2 + iHead / 6)

			# the picture: the ship lies on the water, which goes on below the hold
			iInnerY = iY + iHead + iGap
			iCellRows = (pShip.getHoldCells() + iMostInRow - 1) / iMostInRow
			if bWide:
				iWater = iInnerY + (iHeight - iHead - iGap * 2) * 88 / 100
				iPictureX = iX + iGap / 2
				iHoldX = iX + iPicture + iGap
				iButtonY = iY + iHeight - iGap - iButton
				iCellY = iInnerY + iHead * 3 / 4 + max(0, (iButtonY - iInnerY - iHead * 3 / 4 - iCellRows * (iCell + 2 + iCount)) / 2)
			else:
				iPictureX = iX + (iWidth - iPicture) / 2
				iHoldX = iX + iGap
				iButtonY = iY + iHeight - iGap - iButton
				iCellY = iButtonY - iGap - iCellRows * (iCell + 2 + iCount)
				iWater = iInnerY + iPicture + max(0, iButtonY - iGap - (iMostCargo + iMostInRow - 1) / iMostInRow * (iCell + 2 + iCount) - iInnerY - iPicture) / 2
			if pShip.getDomainType() == DomainTypes.DOMAIN_SEA:
				self.addShipPicture(screen, "ShipPicture" + str(i), pShip.getFullLengthIcon(), iPictureX, iWater - iPicture * 101 / 100, iPicture, iPicture * 7 / 4, None, -1)
			else:
				# (a wagon: the picture is twice as high as wide, the hooves stand at 86 % of its height)
				iSize = min(iPicture, yResolution * 17 / 100)
				self.addShipPicture(screen, "ShipPicture" + str(i), pShip.getFullLengthIcon(), iPictureX + (iPicture - iSize / 2) / 2, iWater - iSize * 86 / 100 - (iPicture - iSize) / 4, iSize / 2, iSize, None, -1)

			# the hold
			iCells = pShip.getHoldCells()
			iInRow = min(iCells, iMostInRow)
			iCellX = iHoldX + (iHold - iInRow * (iCell + 2)) / 2
			for j in range(iCells):
				self.addShipPicture(screen, "CargoCell" + str(i) + "-" + str(j), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_BOX_CARGO").getPath(), iCellX + (j % iInRow) * (iCell + 2), iCellY + (j / iInRow) * (iCell + 2 + iCount), iCell, iCell, eDrop, iShip)
			iLoaded = 0
			for j in range(iNumUnits):
				pCargo = CyInterface().getCachedInterfacePlotUnit(j)
				pTransport = pCargo.getTransportUnit()
				if pTransport.isNone() or pTransport.getID() != iShip:
					continue
				iCargoX = iCellX + (iLoaded % iInRow) * (iCell + 2)
				iCargoY = iCellY + (iLoaded / iInRow) * (iCell + 2 + iCount)
				iLoaded += 1
				szName = "CargoUnit" + str(j)
				screen.addDragableButtonAt(szPanel, szName, pCargo.getButton(), "", iCargoX + 1, iCargoY + 1, iCell - 2, iCell - 2, WidgetTypes.WIDGET_MOVE_CARGO_TO_CITY, iShip, pCargo.getID(), ButtonStyles.BUTTON_STYLE_LABEL)
				screen.show(szName)
				self.aszShipParts.append(szName)
				if pCargo.isGoods():
					self.addShipLabel(screen, "CargoCount" + str(j), u"%d" % pCargo.getYieldStored(), 0, CvUtil.FONT_CENTER_JUSTIFY, iCargoX + iCell / 2, iCargoY + iCell)

			# weight and bulk of the goods, if they are limited: below the hold, or at the top if there is no room
			iWeight = pShip.getLoadPercent(False)
			if iWeight >= 0:
				iBulk = pShip.getLoadPercent(True)
				iLine = STACK_BAR_HEIGHT * 3 / 4
				iLoadY = iCellY + iCellRows * (iCell + 2 + iCount) + 3
				if iLoadY + iLine > iButtonY:
					iLoadY = iInnerY - iGap / 2 + iLine
				self.addShipLabel(screen, "ShipLoad" + str(i), self.getLoadColor(max(iWeight, iBulk)) + localText.getText("TXT_KEY_MENFOLK_LOAD_BOX", (iWeight, iBulk)) + u"</color>", -1, CvUtil.FONT_CENTER_JUSTIFY, iHoldX + iHold / 2, iLoadY)

			# the orders: in the harbour on the left; those that send the ship overseas apart from them on the right
			aOrders = []
			for k in range(len(SHIP_ORDERS_LEFT)):
				aOrders.append((SHIP_ORDERS_LEFT[k], iHoldX + k * iButton))
			aRight = []
			for tOrder in SHIP_ORDERS_RIGHT:
				if pShip.getCityOrderState(tOrder[0]) != 0:
					aRight.append(tOrder)
			for k in range(len(aRight)):
				aOrders.append((aRight[k], iHoldX + iHold - (len(aRight) - k) * iButton))
			szStatus = u""
			for tOrder, iButtonX in aOrders:
				iState = pShip.getCityOrderState(tOrder[0])
				if iState == 0:
					continue
				szName = "ShipOrder" + str(i) + "-" + str(tOrder[0])
				iMargin = iButton * SHIP_ORDER_MARGIN / 100
				screen.setImageButtonAt(szName, szPanel, "Art/Interface/Game Hud/Actions/" + tOrder[1], iButtonX - iMargin, iButtonY - iMargin, iButton + iMargin * 2, iButton + iMargin * 2, WidgetTypes.WIDGET_CITY_VIEW, SHIP_ORDER_FIRST + tOrder[0], iShip)
				screen.show(szName)
				self.aszShipParts.append(szName)
				if iState == 2:
					self.addShipPicture(screen, szName + "On", szArt + "place_lit.dds", iButtonX, iButtonY, iButton, iButton, None, -1)
					szStatus = localText.getText("TXT_KEY_MENFOLK_SHIP_LEAVING", ())
					if tOrder[0] == 2:
						szStatus = localText.getText("TXT_KEY_MENFOLK_SHIP_AUTOMATED", ())
				elif iState == 3 and tOrder[0] != 0: # (an empty hold needs no shade on "unload all")
					self.addShipPicture(screen, szName + "Off", szArt + "shade.dds", iButtonX + iButton / 8, iButtonY + iButton / 8, iButton * 3 / 4, iButton * 3 / 4, None, -1)
			if szStatus != u"":
				self.addShipLabel(screen, "ShipStatus" + str(i), u"<color=255,215,90>" + szStatus + u"</color>", -1, CvUtil.FONT_CENTER_JUSTIFY, iHoldX + iHold / 2, iInnerY - iGap / 2)

	# Menfolk: parts of the cards; a picture without a widget lets the mouse through to what is below it
	def addShipPicture( self, screen, szName, szArt, iX, iY, iWidth, iHeight, eWidget, iShip ):
		if eWidget is None:
			screen.addDDSGFCAt(szName, "CityTransportPanel", szArt, iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1, False)
			screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
		else:
			screen.addDDSGFCAt(szName, "CityTransportPanel", szArt, iX, iY, iWidth, iHeight, eWidget, iShip, -1, False)
		screen.show(szName)
		self.aszShipParts.append(szName)

	# Menfolk: the color of a limit of a ship: nearly full, full
	def getLoadColor( self, iPercent ):
		if iPercent >= 98:
			return u"<color=255,110,90>"
		if iPercent >= 80:
			return u"<color=255,215,90>"
		return u"<color=235,222,190>"

	def addShipLabel( self, screen, szName, szText, iSize, iJustify, iX, iY ):
		screen.setLabelAt(szName, "CityTransportPanel", self.setFontSize(szText, iSize), iJustify, iX, iY, -0.1, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
		screen.show(szName)
		self.aszShipParts.append(szName)

	# Will update the Garrison and Transport Panels
	def updateGarrisonAndTransports( self ):

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		pHeadSelectedCity = CyInterface().getHeadSelectedCity()

#TAC --->
	# TRANSPORT MANAGMENT
		# Menfolk: the ships and wagons in the box on the right, as large as the space allows
		CyInterface().cacheInterfacePlotUnits(pHeadSelectedCity.plot())
		iNumUnits = CyInterface().getNumCachedInterfacePlotUnits()

		for szName in self.aszShipParts:
			screen.hide(szName)
		self.aszShipParts = []

		if self.iRightBox == VIEW_SHIPS:
			apShips = []
			for i in range(iNumUnits):
				pLoopUnit = CyInterface().getCachedInterfacePlotUnit(i)
				if (pLoopUnit and pLoopUnit.getOwner() == pHeadSelectedCity.getOwner() and pLoopUnit.cargoSpace() > 0 and not pLoopUnit.isCargo()):
					apShips.append(pLoopUnit)
			apShips = self.dockedLast(apShips)
			self.drawShips(screen, apShips, iNumUnits)

	# GARISSON MANAGMENT PANEL
		szPanel = "CityGarrisonPanel"
		# Menfolk: in the column: first the citizens without work, then the units in the city
		self.PLOT_LIST_ICON_SIZE = 12
		self.PLOT_LIST_HEALTH_BAR_HEIGHT = 11
		self.PLOT_LIST_HEALTH_BAR_SHORTENING_CORRECTION = 6

		global LAST_CACHED_GARRISON_UNITS_COUNT
		for i in range(LAST_CACHED_GARRISON_UNITS_COUNT):
			screen.hide("GarrisonUnit" + str(i))
			screen.hide("GarrisonHealth" + str(i))
			screen.hide("GarrisonMoveIcon" + str(i))
		for i in range(self.iWaitingShown):
			screen.hide("WaitingCitizen" + str(i))
		LAST_CACHED_GARRISON_UNITS_COUNT = iNumUnits

		apWaiting = []
		for i in range(pHeadSelectedCity.getPopulation()):
			pCitizen = pHeadSelectedCity.getPopulationUnitByIndex(i)
			if pCitizen.getProfession() == ProfessionTypes.NO_PROFESSION:
				apWaiting.append(pCitizen)
		self.iWaitingShown = len(apWaiting)

		aiGarrison = []
		for i in range(iNumUnits):
			pLoopUnit = CyInterface().getCachedInterfacePlotUnit(i)
			if (pLoopUnit and pLoopUnit.getOwner() == pHeadSelectedCity.getOwner() and pLoopUnit.cargoSpace() == 0 and pLoopUnit.getYield() == YieldTypes.NO_YIELD and pLoopUnit.getTransportUnit().isNone()):
				aiGarrison.append(i)

		# they stand side by side like the people at the dock in Europe: whole figures, closer together the more there are. A large
		# garrison stands in two rows, the one behind is a little higher
		iWidth = CITY["Garrison"][2] - 4
		iHeight = CITY["Garrison"][3] - 6
		iAll = len(apWaiting) + len(aiGarrison)
		iRows = 1
		iSizeY = iHeight
		if iAll > 1 and (iWidth - iSizeY / 2) / (iAll - 1) < iSizeY / 7:
			iRows = 2
			iSizeY = iHeight * 72 / 100
		iSizeX = min(iSizeY / 2, iWidth / 2)
		iSizeY = iSizeX * 2
		iInRow = (iAll + iRows - 1) / iRows

		for iPosition in range(iAll):
			iRow = iPosition / iInRow
			iCount = min(iInRow, iAll - iRow * iInRow)
			iPlace = iPosition - iRow * iInRow
			iRoom = min(iWidth - iSizeX, (iCount - 1) * iSizeX) # (few of them stand in the middle)
			cityGarrisonX = 2 + (iWidth - iSizeX - iRoom) / 2 + iRoom * iPlace / max(1, iCount - 1)
			cityGarrisonY = 1 + iHeight - iSizeY
			if iRow < iRows - 1:
				cityGarrisonY = 1
			if iPosition < len(apWaiting):
				pCitizen = apWaiting[iPosition]
				screen.addDragableButtonAt(szPanel, "WaitingCitizen" + str(iPosition), pCitizen.getFullLengthIcon(), "", cityGarrisonX, cityGarrisonY, iSizeX, iSizeY, WidgetTypes.WIDGET_CITIZEN, pCitizen.getID(), -1, ButtonStyles.BUTTON_STYLE_IMAGE)
				continue

			i = aiGarrison[iPosition - len(apWaiting)]
			pLoopUnit = CyInterface().getCachedInterfacePlotUnit(i)
			szArt = pLoopUnit.getFullLengthIcon()
			iArtY = iSizeY
			if not szArt:
				szArt = pLoopUnit.getButton() # (square)
				iArtY = iSizeX
			screen.addDragableButtonAt(szPanel, "GarrisonUnit" + str(i), szArt, "", cityGarrisonX, cityGarrisonY + iSizeY - iArtY, iSizeX, iArtY, WidgetTypes.WIDGET_EJECT_CITIZEN, pLoopUnit.getID(), -1, ButtonStyles.BUTTON_STYLE_IMAGE)

		# HEALTH BAR (only of wounded units)
			if pLoopUnit.getDamage() > 0:
				HealthBar = "GarrisonHealth" + str(i)
				screen.addStackedBarGFCAt( HealthBar, szPanel, cityGarrisonX, cityGarrisonY + iSizeY - self.PLOT_LIST_HEALTH_BAR_HEIGHT, iSizeX, self.PLOT_LIST_HEALTH_BAR_HEIGHT, InfoBarTypes.NUM_INFOBAR_TYPES, WidgetTypes.WIDGET_EJECT_CITIZEN, pLoopUnit.getID(), -1 )
				screen.setBarPercentage( HealthBar, InfoBarTypes.INFOBAR_STORED, float( pLoopUnit.currHitPoints() ) / float( pLoopUnit.maxHitPoints() ) )
				if (pLoopUnit.getDamage() >= ((pLoopUnit.maxHitPoints() * 2) / 3)):
					screen.setStackedBarColors(HealthBar, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_RED)
				elif (pLoopUnit.getDamage() >= (pLoopUnit.maxHitPoints() / 3)):
					screen.setStackedBarColors(HealthBar, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_YELLOW)
				else:
					screen.setStackedBarColors(HealthBar, InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREEN)

		# MOVE ICON (not where they stand so close that the icons would cover each other)
			if iCount > 1 and iRoom / (iCount - 1) < self.PLOT_LIST_ICON_SIZE * 3 / 4:
				continue
			if pLoopUnit.isWaiting():
				szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_FORTIFY").getPath()
			elif (pLoopUnit.canMove()):
				if (pLoopUnit.hasMoved()):
					szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_HASMOVED").getPath()
				else:
					szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_MOVE").getPath()
			else:
				szFileName = ArtFileMgr.getInterfaceArtInfo("OVERLAY_NOMOVE").getPath()
			screen.addDDSGFCAt( "GarrisonMoveIcon" + str(i), szPanel, szFileName, cityGarrisonX, cityGarrisonY, self.PLOT_LIST_ICON_SIZE, self.PLOT_LIST_ICON_SIZE, WidgetTypes.WIDGET_EJECT_CITIZEN, -1, -1, False )

		return 0

	# Will update the game data strings
	def updateGameDataStrings( self ):

		screen = CyGInterfaceScreen( "MainInterface", CvScreenEnums.MAIN_INTERFACE )
		screen.hide("ClockText")
		bShift = CyInterface().shiftKey()

		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()
		pHeadSelectedCity = CyInterface().getHeadSelectedCity()

		if (pHeadSelectedCity):
			ePlayer = pHeadSelectedCity.getOwner()
		else:
			ePlayer = gc.getGame().getActivePlayer()

		if ( ePlayer < 0 or ePlayer >= gc.getMAX_PLAYERS() ):
			return 0

		if ( CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY  and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_ADVANCED_START):
			szTimeText = unicode(CyGameTextMgr().getInterfaceTimeStr(gc.getGame().getActivePlayer()))
			screen.setLabel("TimeText", "Background", self.setFontSize(szTimeText, 1), CvUtil.FONT_RIGHT_JUSTIFY, xResolution - 17, 17, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, TIMETEXT_ID, -1 )
			if (CyUserProfile().isClockOn()):
				screen.setLabel("ClockText", "Background", self.setFontSize(getClockText(), 0), CvUtil.FONT_RIGHT_JUSTIFY, xResolution - 24, 42, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
				screen.show("ClockText")

			if (gc.getPlayer(ePlayer).isAlive()):
				szText = CyGameTextMgr().getGoldStr(ePlayer)
				screen.setLabel("GoldText", "Background", self.setFontSize(szText, 1), CvUtil.FONT_LEFT_JUSTIFY, 17, 17, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, TIMETEXT_ID, -1 )
		self.updateSoldierPay()
		self.updatePortGlow()

		return 0


	# Menfolk: what the soldiers are owed, below the gold; a click pays them
	def updateSoldierPay(self):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE)
		pPlayer = gc.getActivePlayer()
		iOwed = 0
		if CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp() and gc.getGame().getActivePlayer() >= 0:
			iOwed = pPlayer.getSoldierPayInfo(6)
		# what was promised to the king, below that
		iCrown = 0
		if CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp() and gc.getGame().getActivePlayer() >= 0:
			iCrown = pPlayer.getCrownDebtInfo(0)
		if iCrown > 0:
			iTurns = pPlayer.getCrownDebtInfo(1)
			szText = localText.getText("TXT_KEY_MENFOLK_CROWN_BUTTON", (iCrown, iTurns))
			if iTurns <= 3 and pPlayer.getGold() < iCrown:
				szText = u"<color=255,110,90>" + szText + u"</color>"
			elif iTurns <= 3:
				szText = u"<color=255,220,90>" + szText + u"</color>"
			iY = 42
			if iOwed > 0:
				iY = 62
			screen.setText("CrownDebtText", "Background", self.setFontSize(szText, -1), CvUtil.FONT_LEFT_JUSTIFY, 17, iY, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, CROWN_DEBT, -1)
			screen.show("CrownDebtText")
		else:
			screen.hide("CrownDebtText")
		if iOwed <= 0:
			screen.hide("SoldierPayText")
			return
		szText = localText.getText("TXT_KEY_MENFOLK_PAY_BUTTON", (iOwed, ))
		iWait = pPlayer.getSoldierPayInfo(3)
		if iWait >= pPlayer.getSoldierPayInfo(4):
			szText = u"<color=255,110,90>" + szText + u"</color>"
		elif iWait >= pPlayer.getSoldierPayInfo(4) - 3:
			szText = u"<color=255,220,90>" + szText + u"</color>"
		screen.setText("SoldierPayText", "Background", self.setFontSize(szText, -1), CvUtil.FONT_LEFT_JUSTIFY, 17, 42, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, SOLDIER_PAY, -1)
		screen.show("SoldierPayText")

	# Will update the selection Data Strings
	def updateCityScreen( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		pHeadSelectedCity = CyInterface().getHeadSelectedCity()
		# WTP: the switch for the job automation shows the colony's state
		if pHeadSelectedCity:
			self.drawAutoAssignTarget(pHeadSelectedCity.isAutoAssignTarget())

		# Find out our resolution
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()
		bShift = CyInterface().shiftKey()

	# INITILIZE CITY VIEW CAMERA
		# Menfolk: the middle of the colony map (y from the bottom, a little above the middle as before)
		iX, iY, iWidth, iHeight = self.getMapArea()
		x = (iX + iWidth / 2.0) / xResolution
		y = 1.0 - (iY + iHeight / 2.0) / yResolution
		if not self.isLandMap():
			y += 0.015
		self.setCityZoom()
		CyCamera().SetCityViewPortCenter(x, y)

		screen.hide("ClockText")
		screen.hide("DefenseText")
		screen.hide("LibertyText")
		screen.hide("HammerText")
		screen.hide("CrossesText")
		screen.hide("HealthText")
		screen.hide("TotalHappinessText") # CITY HAPPINESS vs UNHAPPINESS
		screen.hide("HappinessText") # CITY HAPPINESS vs UNHAPPINESS
		screen.hide("UnhappinessText") # CITY HAPPINESS vs UNHAPPINESS
		screen.hide("TotalLawText") # CITY LAW vs CRIME
		screen.hide("LawText") # CITY LAW vs CRIME
		screen.hide("CrimeText") # CITY LAW vs CRIME
		screen.hide("EducationText")
		screen.hide("CultureText")
		screen.hide("HarbourText")
		screen.hide("BarracksText")
		screen.hide("CityNameText")
		screen.hide("PopulationText")
		screen.hide("PromiseText")
		screen.hide("ProductionInputText")

		for iProfession in range(gc.getNumProfessionInfos()):
			if( not gc.getProfessionInfo(iProfession).isCitizen()):
				screen.hide("EjectProfession" + str(iProfession))

	# CITY SCREEN UP
		if (CyInterface().isCityScreenUp()):

			for iYield in EMPHASIZEYIELDS:
				screen.hide("MapYieldBox" + str(iYield))
				screen.hide("MapYieldIcon" + str(iYield))
				screen.hide("MapYieldEmphasize" + str(iYield))
				screen.hide("MapYieldDe-Emphasize" + str(iYield))

			iX, iY, iWidth, iHeight = CITY["Work"]
			minimapWidth = min(iWidth, iHeight)
			xCenter = iX + iWidth / 2
			yCenter = iY + iHeight / 2
			screen.placeMinimap(xCenter - minimapWidth / 2, xCenter + minimapWidth / 2, yCenter - minimapWidth / 2, yCenter + minimapWidth / 2)
			if (pHeadSelectedCity):

				self.updateSelectionButtons()

				for j in range(gc.getMAX_PLOT_LIST_ROWS()):
					for i in range(self.numPlotListButtons()):
						szString = "PlotListButtonMulti" + str(j * self.numPlotListButtons() + i)
						screen.hide( szString )
						screen.hide( szString + "Health")
						screen.hide( szString + "Icon")

				screen.show("ResourceTable")
				#for iYield in range(YieldTypes.NUM_YIELD_TYPES):
				#	screen.show("YieldIcon" + str(iYield))

			# CITY SCROLL BUTTONS
				if (pHeadSelectedCity.getTeam() == gc.getGame().getActiveTeam()):
					if (gc.getActivePlayer().getNumCities() < 2):
						screen.hide("CityScrollMinus")
						screen.hide("CityScrollPlus")

			# CITY NAME HEADER
				szBuffer = u"<font=4>"
				if (pHeadSelectedCity.isCapital()):
					szBuffer += u"%c" %(CyGame().getSymbolID(FontSymbols.STAR_CHAR))
				szBuffer += u"%s: %d" %(pHeadSelectedCity.getName(), pHeadSelectedCity.getPopulation())
				if (pHeadSelectedCity.isOccupation()):
					szBuffer += u" (%c:%d)" %(CyGame().getSymbolID(FontSymbols.OCCUPATION_CHAR), pHeadSelectedCity.getOccupationTimer())
				# Robert Surcouf, moved VET NewCapacity

				szBuffer += u"</font>"
				szHeritage = pHeadSelectedCity.getHeritageMajorityName() # Menfolk
				if szHeritage:
					szBuffer += u"<font=2>  " + szHeritage + u"</font>"

				localText.changeTextColor(szBuffer, ColorTypes.COLOR_FONT_CREAM)
				screen.setText("CityNameText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution / 2 , CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_NAME, -1, -1 )

			# POPULATION GROWTH/STARVATION TEXT
				iFoodStored = pHeadSelectedCity.getFood()
				iFoodDifference = pHeadSelectedCity.foodDifference()
				iHeartsDifference = pHeadSelectedCity.heartsDifference()
				iProductionDiffNoFood = pHeadSelectedCity.getCurrentProductionDifference(True)
				iProductionDiffJustFood = 0
				szBuffer = u"<font=2>"
				if (iHeartsDifference > 0):
					szBuffer = localText.getText("INTERFACE_CITY_GROWING", (pHeadSelectedCity.getHeartsTurnsLeft(), ))
				elif (iFoodDifference < 0 and iFoodStored < 20):
					szBuffer = localText.getText("INTERFACE_CITY_STARVING", ())
				else:
					szBuffer = localText.getText("INTERFACE_CITY_STAGNANT", ())
				szBuffer += u"</font>"
				screen.setText("PopulationText", "Background", szBuffer, CvUtil.FONT_LEFT_JUSTIFY, xResolution * 7 / 100, CITY_TITLE_BAR_HEIGHT / 8, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_POPULATION, -1, -1 )
				screen.setStyle("PopulationText", "Button_Stone_Style")

			# CURRENT PRODUCTION BAR FILL
				fProductionNeeded = float(pHeadSelectedCity.getProductionNeeded(YieldTypes.YIELD_HAMMERS))
				if (fProductionNeeded > 0):
					iFirst = ((float(pHeadSelectedCity.getProduction())) / fProductionNeeded)
					screen.setBarPercentage("CityProductionBar", InfoBarTypes.INFOBAR_STORED, iFirst )
					if ( iFirst == 1 ):
						iSecond = (((float(iProductionDiffNoFood)) / fProductionNeeded) )
					else:
						iSecond = (((float(iProductionDiffNoFood)) / fProductionNeeded) ) / ( 1 - iFirst )
					screen.setBarPercentage("CityProductionBar", InfoBarTypes.INFOBAR_RATE, iSecond )
					if ( iFirst + iSecond == 1 ):
						screen.setBarPercentage("CityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, (((float(iProductionDiffJustFood)) / fProductionNeeded) ) )
					else:
						screen.setBarPercentage("CityProductionBar", InfoBarTypes.INFOBAR_RATE_EXTRA, (( ((float(iProductionDiffJustFood)) / fProductionNeeded) ) ) / ( 1 - ( iFirst + iSecond ) ) )

			# CURRENT PRODUCTION BAR TEXT
				if (pHeadSelectedCity.isProductionBuilding() or pHeadSelectedCity.isProductionUnit()):
					szBuffer = localText.getText("INTERFACE_CITY_PRODUCTION", (pHeadSelectedCity.getProductionNameKey(), pHeadSelectedCity.getProductionTurnsLeft()))
				elif pHeadSelectedCity.isProduction():
					szBuffer = pHeadSelectedCity.getProductionName()
				else:
					szBuffer = u""

			# YIELD REQUIREMENT INFO
				szYieldSymbols = u""
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					if iYield != YieldTypes.YIELD_HAMMERS:
						if (CyInterface().getOrderNodeType(0) == OrderTypes.ORDER_TRAIN ):
							iYieldRequired = gc.getPlayer(pHeadSelectedCity.getOwner()).getUnitYieldProductionNeeded(CyInterface().getOrderNodeData1(0), iYield)
						elif (CyInterface().getOrderNodeType(0) == OrderTypes.ORDER_CONSTRUCT):
							iYieldRequired = gc.getPlayer(pHeadSelectedCity.getOwner()).getBuildingYieldProductionNeeded(CyInterface().getOrderNodeData1(0), iYield)
						else:
							iYieldRequired = 0

						iYieldStored = pHeadSelectedCity.getYieldStored(iYield) + pHeadSelectedCity.getYieldRushed(iYield)
						if (iYieldRequired > iYieldStored):
							if (len(szYieldSymbols) > 0):
								szYieldSymbols += u","
							szYieldSymbols += u"% i%c" % (iYieldRequired - iYieldStored, gc.getYieldInfo(iYield).getChar())

				if len(szYieldSymbols) > 0:
					screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_RED)
					screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_WARNING_RATE)
					szBuffer += u" " + localText.getText("TXT_KEY_PEDIA_REQUIRES", ()) + szYieldSymbols
				else:
					screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREAT_PEOPLE_STORED)
					screen.setStackedBarColors("CityProductionBar", InfoBarTypes.INFOBAR_RATE, ColorTypes.COLOR_GREAT_PEOPLE_RATE)
#TAC --->
				xPostionProductionBar = CITY["Production"][2] / 2
				screen.setLabelAt("ProductionText", "CityProductionBar", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xPostionProductionBar, STACK_BAR_HEIGHT / 2, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1 )
#<--- TAC
			# 3 D BUILDINGS
				self.drawTown(pHeadSelectedCity)
				self.drawProject(screen, pHeadSelectedCity)
				# More or less: 1024 -> 5% 1280 -> 4% / 1600 -> 2% / 1980 -> 0%
				iXmodifier = max(xResolution * 5 / 100 - (xResolution - 1000)/200 , 0)

			# CITIY DEFENSE MODIFIER
				iDefenseModifier = pHeadSelectedCity.getDefenseModifier()
				if (iDefenseModifier != 0):
					szBuffer = u"+%s%%%c" % (str(iDefenseModifier), CyGame().getSymbolID(FontSymbols.DEFENSE_CHAR))  #localText.getText("TXT_KEY_MAIN_CITY_DEFENSE", (CyGame().getSymbolID(FontSymbols.DEFENSE_CHAR), iDefenseModifier))
					if (pHeadSelectedCity.getDefenseDamage() > 0):
						szTempBuffer = u" (%d%%)" %(( ( gc.getMAX_CITY_DEFENSE_DAMAGE() - pHeadSelectedCity.getDefenseDamage() ) * 100 ) / gc.getMAX_CITY_DEFENSE_DAMAGE() )
						szBuffer = szBuffer + szTempBuffer
					szBuffer = "<font=3>" + szBuffer + "</font>"
					screen.setLabel("DefenseText", "Background", szBuffer, CvUtil.FONT_RIGHT_JUSTIFY, xResolution * 89 / 100 -iXmodifier , CITY_TITLE_BAR_HEIGHT / 8, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_DEFENSE, -1, -1 )
					screen.show("DefenseText")

			# CITY HAMMER PRODUCTION
				iHammers = pHeadSelectedCity.getCurrentProductionDifference(True)
				szBuffer = u"<font=3>" + u"%i%c" % (iHammers, gc.getYieldInfo(YieldTypes.YIELD_HAMMERS).getChar()) + u"</font>"
				screen.setLabel("HammerText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 11 / 100 +iXmodifier , CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_PRODUCTION_MOD_HELP, -1, -1 )

			# CITY LIBERTYBELL PRODUCTION
				iLiberty = pHeadSelectedCity.calculateNetYield(YieldTypes.YIELD_BELLS)
				szBuffer = u"<font=3>" + u"%i%c" % (iLiberty, gc.getYieldInfo(YieldTypes.YIELD_BELLS).getChar()) + u"</font>"
				screen.setLabel("LibertyText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 14 / 100 +iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_BELLS, -1 )

			# CITY CROSS PRODUCTION
				iCrosses = pHeadSelectedCity.calculateNetYield(YieldTypes.YIELD_CROSSES)
				szBuffer = u"<font=3>" + u"%i%c" % (iCrosses, gc.getYieldInfo(YieldTypes.YIELD_CROSSES).getChar()) + u"</font>"
				screen.setLabel("CrossesText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 17 / 100 +iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_CROSSES, -1 )

			# CITY EDUCATION PRODUCTION
				iBooks = pHeadSelectedCity.calculateNetYield(YieldTypes.YIELD_EDUCATION)
				szBuffer = u"<font=3>" + u"%i%c" % (iBooks, gc.getYieldInfo(YieldTypes.YIELD_EDUCATION).getChar()) + u"</font>"
				screen.setLabel("EducationText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 20 / 100 +iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_EDUCATION, -1 )

			# CITY Culture PRODUCTION
				iCulture = pHeadSelectedCity.getCultureRate() # RaR, ray, small correction
				szBuffer = u"<font=3>" + u"%i%c" % (iCulture, gc.getYieldInfo(YieldTypes.YIELD_CULTURE).getChar()) + u"</font>"
				screen.setLabel("CultureText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 23 / 100 +iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_CULTURE, -1 )

			# CITY HEALTH PRODUCTION
				#get the coloured string for current City Health
				iHealth = pHeadSelectedCity.getCityHealth()
				szBufferCurrentHealth = u"<font=3>" + u"<color="
				if iHealth > 0: # Green
					szBufferCurrentHealth += u"0,255,0" + u">" +str(iHealth) + u"</color>" + u"</font>"
				elif iHealth < 0: # Red
					szBufferCurrentHealth += u"255,0,0" + u">" + str(iHealth) + u"</color>" + u"</font>"
				else: # Yellow
					szBufferCurrentHealth += u"255,255,0" + u">" + str(iHealth) + u"</color>" + u"</font>"

				#get the coloured string for change of City Health
				iHealthChange = pHeadSelectedCity.getCityHealthChange()
				szBufferHealthChange = u"<font=3>" + u"<color="
				if iHealthChange > 0: # Green
					#not enough space for a + sign
					#szBufferHealthChange += u"0,255,0" + u">(+"+str(iHealthChange)+u")" + u"</color>" + u"</font>"
					szBufferHealthChange += u"0,255,0" + u">("+str(iHealthChange)+u")" + u"</color>" + u"</font>"
				elif iHealthChange < 0: # Red
					szBufferHealthChange += u"255,0,0" + u">("+str(iHealthChange)+u")" + u"</color>" + u"</font>"
				else: # Yellow
					szBufferHealthChange += u"255,255,0" + u">("+str(iHealthChange)+u")" + u"</color>" + u"</font>"

				#get the Health Icon String
				szBufferHealthIcon = u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_HEALTH).getChar()) + u"</font>"

				#now add them all together and display on top of the Screen
				szBuffer = szBufferCurrentHealth + szBufferHealthChange +szBufferHealthIcon
				screen.setLabel("HealthText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 68 / 100 +iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_HEALTH, -1 )

			# CITY HAPPINESS vs UNHAPPINESS
				pHeadSelectedCity.updateCityHappiness()
				pHeadSelectedCity.updateCityUnHappiness()
				iHappiness = pHeadSelectedCity.getCityHappiness()
				iUnhappiness = pHeadSelectedCity.getCityUnHappiness()

				if iHappiness > iUnhappiness: # Green and we use Icon Happiness
					iTotalHap = iHappiness - iUnhappiness
					szBufferTotal = u"<font=3>" + u"<color="u"0,255,0" + u">"+str(iTotalHap) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_HAPPINESS).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalHappinessText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 69 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_HAPPINESS_POSITIVE, -1 )
				elif iUnhappiness > iHappiness: # Red and we use Icon Unhappiness
					iTotalUnhap = iUnhappiness - iHappiness
					szBufferTotal = u"<font=3>" + u"<color="u"255,0,0" + u">"+str(iTotalUnhap) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_UNHAPPINESS).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalHappinessText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 69 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_HAPPINESS_NEGATIVE, -1 )
				else: # Yellow and we use Icon Happiness
					iTotalZeroHap = 0
					szBufferTotal = u"<font=3>" + u"<color="u"255,255,0" + u">" + str(iTotalZeroHap) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_HAPPINESS).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalHappinessText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 69 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_HAPPINESS_ZERO, -1 )

				szBufferHappiness = u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_HAPPINESS).getChar()) + u"</font>"
				szBufferHappiness += u"<font=3>" + u"-" + u"</font>"
				screen.setLabel("HappinessText", "Background", szBufferHappiness, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 72 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_HAPPINESS, -1 )

				szBufferUnHappiness = u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_UNHAPPINESS).getChar()) + u" </font>"
				screen.setLabel("UnhappinessText", "Background", szBufferUnHappiness, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 74 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_UNHAPPINESS, -1 )

			# CITY LAW vs CRIME
				pHeadSelectedCity.updateCityLaw()
				pHeadSelectedCity.updateCityCrime()
				iLaw = pHeadSelectedCity.getCityLaw()
				iCrime = pHeadSelectedCity.getCityCrime()

				if iLaw > iCrime: # Green and we use LAW Icon
					iTotalLaw = iLaw - iCrime
					szBufferTotal = u"<font=3>" + u"<color="u"0,255,0" + u">"+str(iTotalLaw) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_LAW).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalLawText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 37 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_LAW_POSITIVE, -1 )
				elif iCrime > iLaw: # Red and we use CRIME Icon
					iTotalCrime = iCrime - iLaw
					szBufferTotal = u"<font=3>" + u"<color="u"255,0,0" + u">"+str(iTotalCrime) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_CRIME).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalLawText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 37 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_LAW_NEGATIVE, -1 )
				else: # Yellow and we use LAW Icon
					iTotalZeroLaw = 0
					szBufferTotal = u"<font=3>" + u"<color="u"255,255,0" + u">" + str(iTotalZeroLaw) + u"</color>" + u"</font>"
					szBufferTotal += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_LAW).getChar()) + u"</font>"
					szBufferTotal += u"<font=3>" + u"=" + u"</font>"
					screen.setLabel("TotalLawText", "Background", szBufferTotal, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 37 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, HELP_TOTAL_LAW_ZERO, -1 )

				szBufferLaw = u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_LAW).getChar()) + u"</font>"
				szBufferLaw += u"<font=3>" + u"-" + u"</font>"
				screen.setLabel("LawText", "Background", szBufferLaw, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 40 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_LAW, -1 )

				szBufferCrime = u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_CRIME).getChar()) + u" </font>"
				screen.setLabel("CrimeText", "Background", szBufferCrime, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 42 / 100-iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_YIELD, YieldTypes.YIELD_CRIME, -1 )

			# WTP, ray, new Harbour System - START
				if (pHeadSelectedCity.bShouldShowCityHarbourSystem()):

					iMaxHarbourSpace = pHeadSelectedCity.getCityHarbourSpace()
					iUsedHarbourSpace = pHeadSelectedCity.getCityHarbourSpaceUsed()
					iHalfMaxHarbourSpace = (iMaxHarbourSpace / 2)

					#green: less than 50 percent of the harbour space is full
					# we remove the numbers and put them in Mouse over to save space
					# careful, 2nd line of buffer now "=" instead "+="
					if (iUsedHarbourSpace <= iHalfMaxHarbourSpace):
						#szBuffer = u"<font=3>" + u" <color="u"0,255,0" + u">"+ str(iUsedHarbourSpace) + u"(" + str(iMaxHarbourSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.ANCHOR_CHAR)) + "</font>"
						screen.setLabel("HarbourText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 81 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_HARBOUR_SYSTEM, NEW_HARBOUR_SYSTEM, -1 )

					# red: the harbour is completely full
					elif (iUsedHarbourSpace >= iMaxHarbourSpace):
						#szBuffer = u"<font=3>" + u" <color="u"255,0,0" + u">"+ str(iUsedHarbourSpace) + u"(" + str(iMaxHarbourSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.NO_ANCHOR_CHAR)) + "</font>"
						screen.setLabel("HarbourText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 81 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_HARBOUR_SYSTEM, NEW_HARBOUR_SYSTEM, -1 )

					# yellow: more than half is full, but not completely
					else:
						#szBuffer = u"<font=3>" + u" <color="u"255,255,0" + u">" + str(iUsedHarbourSpace) + u"(" + str(iMaxHarbourSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.ANCHOR_CHAR)) + "</font>"
						screen.setLabel("HarbourText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 81 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_HARBOUR_SYSTEM, NEW_HARBOUR_SYSTEM, -1 )

			# WTP, ray, new Barracks System - START
				if (pHeadSelectedCity.bShouldShowCityBarracksSystem()):

					iMaxBarracksSpace = pHeadSelectedCity.getCityBarracksSpace()
					iUsedBarracksSpace = pHeadSelectedCity.getCityBarracksSpaceUsed()
					iHalfMaxBarracksSpace = (iMaxBarracksSpace / 2)

					#green: less than 50 percent of the barracks space is full
					# we remove the numbers and put them in Mouse over to save space
					# careful, 2nd line of buffer now "=" instead "+="
					if (iUsedBarracksSpace <= iHalfMaxBarracksSpace):
						#szBuffer = u"<font=3>" + u" <color="u"0,255,0" + u">"+ str(iUsedBarracksSpace) + u"(" + str(iMaxBarracksSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.BARRACKS_CHAR)) + "</font>"
						screen.setLabel("BarracksText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 83 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_BARRACKS_SYSTEM, NEW_BARRACKS_SYSTEM, -1 )

					# red: the barracks are completely full
					elif (iUsedBarracksSpace >= iMaxBarracksSpace):
						#szBuffer = u"<font=3>" + u" <color="u"255,0,0" + u">"+ str(iUsedBarracksSpace) + u"(" + str(iMaxBarracksSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.NO_BARRACKS_CHAR)) + "</font>"
						screen.setLabel("BarracksText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 83 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_BARRACKS_SYSTEM, NEW_BARRACKS_SYSTEM, -1 )

					# yellow: more than half is full, but not completely
					else:
						#szBuffer = u"<font=3>" + u" <color="u"255,255,0" + u">" + str(iUsedBarracksSpace) + u"(" + str(iMaxBarracksSpace) + u")" + u"</color>" + u"</font>"
						szBuffer = u"<font=3>" + (u" %c" % CyGame().getSymbolID(FontSymbols.BARRACKS_CHAR)) + "</font>"
						screen.setLabel("BarracksText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 83 / 100 -iXmodifier, CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HELP_BARRACKS_SYSTEM, NEW_BARRACKS_SYSTEM, -1 )

			# REBEL BAR FILL PERCENTAGE
				self.drawPromise(screen, pHeadSelectedCity) # Menfolk
				fPercentage = float(pHeadSelectedCity.getRebelPercent() / 100.0)
				screen.setBarPercentage("RebelBar", InfoBarTypes.INFOBAR_STORED, fPercentage)

			# REBEL BAR TEXT
				iRebel = pHeadSelectedCity.getRebelPercent()
				szBuffer = localText.getText("TXT_KEY_MISC_REBEL", (iRebel, ))
				screen.setLabelAt("RebelText", "RebelBar", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, self.iRebelWidth / 2, STACK_BAR_HEIGHT / 2, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
				screen.setHitTest("RebelText", HitTestTypes.HITTEST_NOHIT)
				screen.show("RebelText")

			# PRODUCTION
				szBuffer = u"<font=3>"
				aiProducedYields = [[]] * YieldTypes.NUM_YIELD_TYPES
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					aiProducedYields[iYield] = 0

				#iTotalYield = 0
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					iUnproducedYield = pHeadSelectedCity.calculateActualYieldProduced(iYield) - pHeadSelectedCity.getBaseRawYieldProduced(iYield)
					if iUnproducedYield < 0:
						for iProfession in range(gc.getNumProfessionInfos()):
							if gc.getProfessionInfo(iProfession).getYieldsProduced(0) == iYield: #MultipleYieldsProduced Start
								iNeedYield = gc.getProfessionInfo(iProfession).getYieldsConsumed(0) #MultipleYieldsProduced Start
								aiProducedYields[iNeedYield] += iUnproducedYield
					iProducedYield = pHeadSelectedCity.calculateNetYield(iYield)
					aiProducedYields[iYield] += iProducedYield

				iProdusedYield = 0
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					if (not gc.getYieldInfo(iYield).isIgnoredForStorageCapacity() and gc.getYieldInfo(iYield).isCargo()):
						iProdusedYield += aiProducedYields[iYield]

				szBuffer += u" <color="
				iMaxYield = pHeadSelectedCity.getMaxYieldCapacity()
				iMaxFood = pHeadSelectedCity.getMaxFoodCapacity()

				iTotalYield = pHeadSelectedCity.getTotalYieldStored()
				if iTotalYield + iProdusedYield > iMaxYield:
					szBuffer += u"255,0,0"
				elif iTotalYield + (2 * iProdusedYield) > iMaxYield:
					szBuffer += u"255,255,0"
				else:
					szBuffer += u"0,255,0"
				szBuffer +=  u">("
				szBuffer += str(iTotalYield)
				if iProdusedYield > 0:
					szBuffer += u"+" + str(iProdusedYield)
				elif iProdusedYield < 0:
					szBuffer += str(iProdusedYield)
				szBuffer += u"/" + str(iMaxYield) + u")"
				szBuffer += u"</font>"

				# WTP, ray, adding the Yield Icon for Trade Goods to Storage Capacity
				szBuffer += u"<font=3>" + u"%c" % (gc.getYieldInfo(YieldTypes.YIELD_TRADE_GOODS).getChar()) + u"</font>"
				screen.setLabel("StorageCapacityText", "Background", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 90 / 100 , CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, VET_NEW_CAPACITY, -1 )
			# PTSD Food Storage

				iFoodProduced = pHeadSelectedCity.calculateNetYield(YieldTypes.YIELD_FOOD)
				iFoodStored = pHeadSelectedCity.getFood()
				szFoodBuffer = u"<font=3>"
				szFoodBuffer += u" <color="

				if iFoodStored + iFoodProduced > iMaxFood:
					szFoodBuffer += u"255,0,0"
				elif iFoodStored + (2 * iFoodProduced) > iMaxFood:
					szFoodBuffer += u"255,255,0"
				else:
					szFoodBuffer += u"255,155,0"
				szFoodBuffer +=  u">"
				szFoodBuffer +=  str(iFoodStored)
				szFoodBuffer += u"/" + str(iMaxFood) + localText.getText("[ICON_FOOD]", ())
				screen.setLabel("FoodStorageCapacityText", "Background", szFoodBuffer, CvUtil.FONT_CENTER_JUSTIFY, xResolution * 3 / 100 , CITY_TITLE_BAR_HEIGHT / 12, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, FOOD_STORAGE, -1 )
			screen.hide("TimeText")
			screen.hide("GoldText")
			self.updateSoldierPay() # Menfolk

		else: # CITY SCREEN IS DOWN
			self.MINIMAP_SIDE_MARGIN = MINIMAP_HEIGHT * 13 / 100
			screen.placeMinimap(self.MINIMAP_SIDE_MARGIN, MINIMAP_HEIGHT - self.MINIMAP_SIDE_MARGIN, yResolution - MINIMAP_HEIGHT + self.MINIMAP_SIDE_MARGIN * 2, yResolution)
			screen.setHelpTextArea( HELPTEXT_AREA_MAX_WIDTH, FontTypes.SMALL_FONT, HELTTEXT_AREA_X_MARGIN, yResolution - SADDLE_HEIGHT+HELPTEXT_AREA_Y_MARGIN, -0.1, False, "", True, False, CvUtil.FONT_LEFT_JUSTIFY, HELPTEXT_AREA_MIN_WIDTH )
			if self.bHoverTip:
				self.setGameHelpArea(screen, yResolution - SADDLE_HEIGHT)

			if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW ):
				self.setMinimapButtonVisibility(True)
				pPlayer = gc.getPlayer(gc.getGame().getActivePlayer())

				screen.hide("ResourceTable")
				for iYield in range(YieldTypes.NUM_YIELD_TYPES):
					screen.hide("YieldIcon" + str(iYield))
					screen.hide("YieldStoredlabel" + str(iYield))
					screen.hide("YieldNetlabel" + str(iYield))

				screen.hide("LibertyText")
				screen.hide("CrossesText")
				screen.hide("HealthText")
				screen.hide("TotalHappinessText") # CITY HAPPINESS vs UNHAPPINESS
				screen.hide("HappinessText") # CITY HAPPINESS vs UNHAPPINESS
				screen.hide("UnhappinessText") # CITY HAPPINESS vs UNHAPPINESS
				screen.hide("TotalLawText") # CITY LAW vs CRIME
				screen.hide("LawText") # CITY LAW vs CRIME
				screen.hide("CrimeText") # CITY LAW vs CRIME
				screen.hide("HammerText")
				screen.hide("EducationText")
				screen.hide("CultureText")
				screen.hide("HarbourText")
				screen.hide("BarracksText")
				screen.hide("StorageCapacityText")
				screen.hide("FoodStorageCapacityText")

			for iSpecial in range(gc.getNumSpecialBuildingInfos()):
				screen.hide("CityBuildingGraphic" + str(iSpecial))
				screen.hide("ProductionBox" + str(iSpecial))
				screen.hide("WtpBarClick" + str(iSpecial))

			self.hideNames(screen, self.dHideNames.get(RESOURCE_TABLE_HIDE, []))
			screen.hide("CityList")

		if CyInterface().isCityScreenUp():
			self.applyCityView()

		return 0

	# Will set the table to display the out put of a city or the players whole empire
	def updateResourceTable( self ):

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		ResourceHideList = []

		if not CyInterface().isCityScreenUp():
			self.hideNames(screen, self.dHideNames.get(RESOURCE_TABLE_HIDE, []))
			return

		pCity = CyInterface().getHeadSelectedCity()
		if pCity != None:
			self.drawGoods(screen, pCity)
			# REBEL BAR FILL PERCENTAGE
			fPercentage = float(pCity.getRebelPercent() / 100.0)
			screen.setBarPercentage("RebelBar", InfoBarTypes.INFOBAR_STORED, fPercentage)

			# REBEL BAR TEXT
			iRebel = pCity.getRebelPercent()
			szBuffer = localText.getText("TXT_KEY_MISC_REBEL", (iRebel, ))
			screen.setLabelAt("RebelText", "RebelBar", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, self.iRebelWidth / 2, STACK_BAR_HEIGHT / 2, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
			screen.setHitTest("RebelText", HitTestTypes.HITTEST_NOHIT)
			screen.show("RebelText")

			# GOLD
			screen.hide("TimeText")
			screen.hide("GoldText")
			self.updateSoldierPay() # Menfolk

			#if pCity.AI_isEmphasize(AVOID_GROWTH):
			#screen.overlayButtonGFC("AvoidGrowth", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			#else:
			#screen.overlayButtonGFC("AvoidGrowth", None)
			self.applyCityView()

	# Menfolk: what Europe pays for a good
	def getGoodsPrice( self, iYield ):
		iParent = gc.getPlayer(gc.getGame().getActivePlayer()).getParent()
		if iParent == PlayerTypes.NO_PLAYER:
			return 0
		return gc.getPlayer(iParent).getYieldBuyPrice(iYield)

	# Menfolk: the goods of the city: those in stock or changing (or all of them), the fewer the larger. The icons are only moved
	# when other goods are shown, else a good could get lost while it is dragged.
	def drawGoods( self, screen, pCity ):
		self.updateTableYields()
		aiNet = pCity.calculateNetYieldList() # (all at once: each single question counts the whole city again)
		dSold = {} # what the town itself will buy this turn
		for tMarket in pCity.getDomesticMarketList():
			if tMarket[2] > 0:
				dSold[tMarket[0]] = tMarket[2]
		aiGoods = []
		aiEmphasize = []
		aiAtBuildings = [] # these are shown at the buildings that make them
		if self.iCityView == VIEW_BUILDINGS and not SHOW_ALL_YIELDS:
			for iSpecial in self.dTownGoods.keys():
				aiAtBuildings.extend(self.getGoodsAtBuilding(pCity, iSpecial))
		for iYield in self.TableYields:
			if iYield in aiAtBuildings:
				continue
			if SHOW_ALL_YIELDS or pCity.getYieldStored(iYield) != 0 or aiNet[iYield] != 0:
				aiGoods.append(iYield)
		aiGoods = CvGoodsSort.sortGoods(aiGoods, pCity.getYieldStored, self.getGoodsPrice, aiNet.__getitem__)
		for iYield in aiGoods:
			aiEmphasize.append(pCity.AI_getEmphasizeYieldCount(iYield))

		iCount = max(1, len(aiGoods))
		iLine = STACK_BAR_HEIGHT * 3 / 4
		iAreaX, iAreaY, iAreaWidth, iAreaHeight = CITY["Goods"]
		iFont = 0
		# one size of the icons for all goods and for those in use: the largest that has room for all of them
		iAll = max(1, len(self.TableYields))
		iIcon = 0
		iBestValue = 0
		for iTry in range(2, 5):
			iTryColumns = max(8, (iAll + iTry - 1) / iTry)
			iSize = max(8, min(iAreaWidth / iTryColumns - 1, iAreaHeight / iTry - 1, yResolution * 48 / 1000))
			iValue = iSize * 100
			if iAll % iTry == 0:
				iValue = iSize * 110 # rows of the same length look better
			if iValue > iBestValue:
				iBestValue = iValue
				iIcon = iSize
				iRows = iTry
		iMostRows = iRows
		# the numbers stand on the right of the icons if there is room for that, else on their right edge
		bOver = True
		for iTry in range(2, iMostRows + 1):
			iTryColumns = max(8, (iCount + iTry - 1) / iTry)
			iTryWidth = min(iAreaWidth / iTryColumns, yResolution * 14 / 100)
			if iTryWidth >= iIcon + STACK_BAR_HEIGHT * 17 / 10:
				bOver = False
				iRows = iTry
				break
		iColumns = max(8, (iCount + iRows - 1) / iRows)
		iCellWidth = min(iAreaWidth / iColumns, yResolution * 14 / 100)
		iCellHeight = iAreaHeight / iRows
		iIconX = 0
		iIconY = (iCellHeight - iIcon) / 2
		iTextX = iIcon + min(iCellWidth - iIcon, iIcon * 3 / 2) / 2
		iJustify = CvUtil.FONT_CENTER_JUSTIFY
		eHitTest = HitTestTypes.HITTEST_DEFAULT
		if bOver:
			iTextX = min(iCellWidth - 3, iIcon + STACK_BAR_HEIGHT)
			iJustify = CvUtil.FONT_RIGHT_JUSTIFY
			eHitTest = HitTestTypes.HITTEST_NOHIT # the icon below the number can be dragged there too
		aiTextY = (max(0, iCellHeight / 2 - iLine - 1), iCellHeight / 2 - 1)
		if bOver:
			aiTextY = (max(0, iCellHeight - iLine * 2 - 2), max(iLine, iCellHeight - iLine - 2))
		iAreaX += max(0, (iAreaWidth - iColumns * iCellWidth) / 2)

		tKey = (tuple(aiGoods), tuple(aiEmphasize), CvGoodsSort.getOrder(), SHOW_ALL_YIELDS)
		bMoved = (tKey != self.tGoodsKey)
		self.tGoodsKey = tKey
		if bMoved:
			for szBack in self.dGoodsBack.keys():
				screen.hide(szBack)
			self.dGoodsBack = {}
			for iYield in self.TableYields:
				screen.hide("YieldIcon" + str(iYield))
				screen.hide("BonusPanePos" + str(iYield))
				screen.hide("BonusPaneNeg" + str(iYield))

			for i in range(len(self.TableYields)):
				screen.hide("GoodsKindLine" + str(i))
			iX, iY, iWidth, iHeight = CITY["GoodsHead"]
			self.aszGoodsHead, iEnd = CvGoodsSort.drawSortButtons(screen, iX + STACK_BAR_HEIGHT / 2, iY + 2, iHeight - 4, True)
			szText = localText.getText("TXT_KEY_GOODS_SORT_ALL", ())
			aszNew, iEnd = CvGoodsSort.drawWordButton(screen, "ShowOrHideYields", szText, SHOW_ALL_YIELDS, iEnd + STACK_BAR_HEIGHT, iY + 2, iHeight - 4, WidgetTypes.WIDGET_HELP_SHOW_OR_HIDE_YIELDS, -1)
			self.aszGoodsHead.extend(aszNew)

		ResourceHideList = []
		for szName in self.aszGoodsHead:
			screen.show(szName)
			ResourceHideList.append(szName)
		for i in range(len(aiGoods)):
			iYield = aiGoods[i]
			iX = iAreaX + (i % iColumns) * iCellWidth
			iY = iAreaY + (i / iColumns) * iCellHeight

			szBox = ""
			if aiEmphasize[i] > 0:
				szBox = "BonusPanePos" + str(iYield)
				szBoxArt = "Art/Interface/Game Hud/box_green.dds"
			elif aiEmphasize[i] < 0:
				szBox = "BonusPaneNeg" + str(iYield)
				szBoxArt = "Art/Interface/Game Hud/box_red.dds"
			if szBox != "":
				if bMoved:
					screen.addDDSGFC(szBox, szBoxArt, iX + iIconX - 2, iY + iIconY - 2, iIcon + 4, iIcon + 4, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
				screen.show(szBox)
				ResourceHideList.append(szBox)

			szIcon = "YieldIcon" + str(iYield)
			if bMoved:
				screen.addDragableButton(szIcon, gc.getYieldInfo(iYield).getIcon(), "", iX + iIconX, iY + iIconY, iIcon, iIcon, WidgetTypes.WIDGET_MOVE_CARGO_TO_TRANSPORT, iYield, -1, ButtonStyles.BUTTON_STYLE_IMAGE )
			screen.show(szIcon)
			ResourceHideList.append(szIcon)

			iStored = pCity.getYieldStored(iYield)
			iRate = aiNet[iYield]
			szStored = u""
			if iStored > pCity.getMaxYieldCapacity() and not gc.getYieldInfo(iYield).isIgnoredForStorageCapacity():
				szStored = u"<color=240,110,90>%d</color>" %(iStored)
				if bOver:
					szStored = u"<color=255,150,130>%d</color>" %(iStored) # (brighter on the pictures)
			elif iStored != 0:
				szStored = u"<color=119,255,255>%d</color>" %(iStored) # the stock has the colour of the Europe screen
			szRate = u""
			if iRate > 0:
				szRate = u"<color=150,205,130>+%d</color>" %(iRate)
			elif iRate < 0:
				szRate = u"<color=235,185,95>%d</color>" %(iRate)
			# what the town buys, on the upper left of the picture, with a coin
			szSold = u""
			if iYield in dSold:
				szSold = u"<color=255,215,105>-%d%c</color>" %(dSold[iYield], CyGame().getSymbolID(FontSymbols.GOLD_CHAR))
			iSoldY = iY + max(0, iIconY - 2)
			# a shadow behind the numbers, as in the Europe screen; on two sides where they lie on the picture
			for szPart, szText, iTextJustify, iLabelX, iLabelY in (("S", szStored, iJustify, iX + iTextX, iY + aiTextY[0]), ("R", szRate, iJustify, iX + iTextX, iY + aiTextY[1]), ("M", szSold, CvUtil.FONT_LEFT_JUSTIFY, iX + 1, iSoldY)):
				for iShift in (1, -1):
					szBack = "GoodsShadow" + szPart + str(iShift) + "-" + str(iYield)
					if szText == u"" or (iShift < 0 and not bOver and szPart != "M"):
						if self.dGoodsBack.get(szBack, None) is not None:
							screen.hide(szBack)
						continue
					szPlain = u"<color=8,8,8>" + szText[szText.find(u">") + 1:]
					if self.dGoodsBack.get(szBack, None) != szPlain:
						screen.setLabel(szBack, "", self.setFontSize(szPlain, iFont), iTextJustify, iLabelX + iShift, iLabelY + iShift, -0.2, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
						screen.setHitTest(szBack, HitTestTypes.HITTEST_NOHIT)
						self.dGoodsBack[szBack] = szPlain
					screen.show(szBack)
					ResourceHideList.append(szBack)
			for szLabel, szText, iTextJustify, iLabelX, iLabelY, eHit in (("YieldStoredlabel" + str(iYield), szStored, iJustify, iX + iTextX, iY + aiTextY[0], eHitTest), ("YieldNetlabel" + str(iYield), szRate, iJustify, iX + iTextX, iY + aiTextY[1], eHitTest), ("YieldSoldlabel" + str(iYield), szSold, CvUtil.FONT_LEFT_JUSTIFY, iX + 1, iSoldY, HitTestTypes.HITTEST_NOHIT)):
				screen.setLabel(szLabel, "", self.setFontSize(szText, iFont), iTextJustify, iLabelX, iLabelY, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_RECEIVE_MOVE_CARGO_TO_CITY, -1, -1 )
				screen.setHitTest(szLabel, eHit)
				ResourceHideList.append(szLabel)

		# labels of goods that are no longer shown
		for iYield in self.TableYields:
			if iYield not in aiGoods:
				screen.hide("YieldSoldlabel" + str(iYield))
				screen.hide("YieldStoredlabel" + str(iYield))
				screen.hide("YieldNetlabel" + str(iYield))
		self.dHideNames[RESOURCE_TABLE_HIDE] = ResourceHideList

	# Menfolk: how many plots of the city are shown side by side. With a radius of 2 the outer ring is left out as long as the nation
	# owns nothing of it, so that the plots in use are larger
	def getShownDiameter( self ):
		iDiameter = gc.getCityDiameter()
		pCity = CyInterface().getHeadSelectedCity()
		if iDiameter <= 3 or pCity is None or pCity.isNone():
			return iDiameter
		for iPlotIndex in range(gc.getNUM_CITY_PLOTS()):
			pPlot = pCity.getCityIndexPlot(iPlotIndex)
			if not pPlot.isNone() and pPlot.getOwner() == pCity.getOwner() and plotDistance(pPlot.getX(), pPlot.getY(), pCity.getX(), pCity.getY()) > 1:
				return iDiameter
		return 3

	def isPlotShown( self, pCity, pPlot ):
		return plotDistance(pPlot.getX(), pPlot.getY(), pCity.getX(), pCity.getY()) <= 1 or self.getShownDiameter() > 3

	# Menfolk: how many plots the map is wide on the screen. Never less than five: with only the inner plots in use the view stands as
	# far away as with all of them, or they would be too large
	def getZoomDiameter( self ):
		return max(5, gc.getCityDiameter())

	# Menfolk: the camera distance depends on the space for the map and on the number of plots in it
	def getZoomKey( self ):
		return (self.getMapSize(), self.getShownDiameter())

	# Menfolk: the size of a plot of the colony map on the screen, measured between the plots east and west of the city
	def getCityPlotSize( self, pCity ):
		iDefault = self.getMapSize() / self.getZoomDiameter()
		pEast = plotDirection(pCity.getX(), pCity.getY(), DirectionTypes.DIRECTION_EAST)
		pWest = plotDirection(pCity.getX(), pCity.getY(), DirectionTypes.DIRECTION_WEST)
		if pEast.isNone() or pWest.isNone():
			return iDefault
		iSize = int(CyEngine().worldPointToScreenPoint(pEast.getPoint()).x - CyEngine().worldPointToScreenPoint(pWest.getPoint()).x) / 2
		if iSize < iDefault / 3 or iSize > iDefault * 2:
			return iDefault
		return iSize

	# Menfolk: the buildings of the town. Buildings with work for colonists stand side by side, as large as the space allows; the
	# others are a row of small buildings behind them. Slots without a building are not shown.
	def drawTown( self, pCity ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		dBuildings = {}
		for iBuilding in range(gc.getNumBuildingInfos()):
			if pCity.isHasBuilding(iBuilding):
				iSpecial = gc.getBuildingInfo(iBuilding).getSpecialBuildingType()
				if iSpecial >= 0 and iSpecial not in dBuildings:
					dBuildings[iSpecial] = iBuilding
		self.dTown = dBuildings
		aiWork = []
		aiOther = []
		aiKey = [pCity.getID()]
		for iSpecial in self.aiTownOrder:
			if iSpecial in dBuildings:
				aiKey.append(dBuildings[iSpecial])
				if self.abTownWork[iSpecial]:
					aiWork.append(iSpecial)
				else:
					aiOther.append(iSpecial)

		tKey = tuple(aiKey)
		if tKey == self.tTownKey:
			for iSpecial in aiWork + aiOther:
				screen.show("CityBuildingGraphic" + str(iSpecial))
			return
		self.tTownKey = tKey
		self.dTownGoods = {}
		for iSpecial in aiWork:
			self.dTownGoods[iSpecial] = self.getGoodsMade(pCity, iSpecial)

		self.setTownPlaces(pCity)

		for iSpecial in range(gc.getNumSpecialBuildingInfos()):
			szSpecial = str(iSpecial)
			if iSpecial not in dBuildings:
				screen.hide("CityBuildingGraphic" + szSpecial)
				screen.hide("ProductionBox" + szSpecial)
				screen.hide("WtpBarClick" + szSpecial)
				continue
			iX = BUILDING_GRID[iSpecial][0] + STACK_BAR_HEIGHT
			iSize = BUILDING_GRID[iSpecial][3]
			iBarY = BUILDING_GRID[iSpecial][1] + BUILDING_GRID[iSpecial][4]
			iBarWidth = (iSize + STACK_BAR_HEIGHT) * 3 / 4
			if len(self.dTownGoods.get(iSpecial, [])) > 0:
				iBarWidth = iSize # (up to the goods beside it)
			screen.setImageButton("CityBuildingGraphic" + szSpecial, gc.getBuildingInfo(dBuildings[iSpecial]).getArtInfo().getCityTexture(), iX, BUILDING_GRID[iSpecial][1] + CITY_TITLE_BAR_HEIGHT, iSize, iSize, WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING, iSpecial, self.aiTownTarget[iSpecial])
			screen.show("CityBuildingGraphic" + szSpecial)
			screen.addDDSGFC("ProductionBox" + szSpecial, ArtFileMgr.getInterfaceArtInfo("INTERFACE_PRODUCTION_BOX").getPath(), iX, iBarY, iBarWidth, STACK_BAR_HEIGHT * 3 / 4, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.hide("ProductionBox" + szSpecial)
			# WTP: a real (transparent) button over the production bar: the bar itself, its icon and its text are no buttons and get no clicks. The button is created before the
			# icon and the text of the bar, so they lie on top of it and keep their tooltips; a left click on the rest of the bar opens the upgrade panel (see handleInput)
			screen.setImageButton("WtpBarClick" + szSpecial, "", iX, iBarY, iBarWidth, STACK_BAR_HEIGHT * 3 / 4, WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING, iSpecial, self.aiTownTarget[iSpecial])
			screen.hide("WtpBarClick" + szSpecial)
		# the colonists follow their buildings
		CyInterface().setDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT, True)

	# Menfolk: the building under construction stands faintly in its future place, with the turns it still takes below it. If a building
	# is there that will be replaced, that one stays as it is and only the turns are added
	def drawProject( self, screen, pCity ):
		for szName in TOWN_PROJECT_PARTS:
			screen.hide(szName)
		if self.iCityView != VIEW_BUILDINGS or not pCity.isProductionBuilding():
			return
		iBuilding = pCity.getProductionBuilding()
		if iBuilding < 0:
			return
		iSpecial = gc.getBuildingInfo(iBuilding).getSpecialBuildingType()
		if iSpecial < 0 or iSpecial not in self.dTownPeople:
			return
		iX = BUILDING_GRID[iSpecial][0] + STACK_BAR_HEIGHT
		iY = BUILDING_GRID[iSpecial][1] + CITY_TITLE_BAR_HEIGHT
		iSize = BUILDING_GRID[iSpecial][3]
		iTextY = BUILDING_GRID[iSpecial][1] + BUILDING_GRID[iSpecial][4]
		if iSpecial in self.dTown:
			if self.abTownWork[iSpecial]:
				iTextY -= STACK_BAR_HEIGHT * 3 / 4 # (on the building, just above its bar: below the bar it seems to belong to the next building)
		else:
			szArt = gc.getBuildingInfo(iBuilding).getArtInfo().getCityTexture().replace("\\", "/")
			iName = szArt.rfind("/") + 1
			if szArt[iName:].split(",")[0].lower() in TOWN_FAINT:
				szArt = szArt[:iName] + "Faint/" + szArt[iName:]
			screen.addDDSGFC("TownProject", szArt, iX, iY, iSize, iSize, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1)
			screen.show("TownProject")
			if self.abTownWork[iSpecial]:
				screen.addDDSGFC("TownProjectBar", ArtFileMgr.getInterfaceArtInfo("INTERFACE_PRODUCTION_BOX").getPath(), iX, iTextY, iSize, STACK_BAR_HEIGHT * 3 / 4, WidgetTypes.WIDGET_HELP_SELECTED, 0, -1)
				screen.show("TownProjectBar")
		szTurns = self.getTurnsText(pCity.getProductionTurnsLeft())
		if szTurns == u"":
			return
		iTextX = iX + iSize / 2
		if iSpecial in self.dTown: # an upgrade: an arrow after the turns
			iArrow = STACK_BAR_HEIGHT * 3 / 4
			iTextWidth = CyInterface().determineWidth(self.setFontSize(szTurns, -1))
			iTextX -= iArrow / 2
			screen.addDDSGFC("TownProjectUp", "Art/Interface/Screens/City_Management/Menfolk_upgrade.dds", iTextX + iTextWidth / 2 + 2, iTextY, iArrow, iArrow, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setHitTest("TownProjectUp", HitTestTypes.HITTEST_NOHIT)
			screen.show("TownProjectUp")
		for iShift, szColor in ((1, "8,8,8"), (-1, "8,8,8"), (0, "255,225,140")):
			szName = "TownProjectText" + str(iShift)
			screen.setLabel(szName, "Background", self.setFontSize(u"<color=" + szColor + u">" + szTurns + u"</color>", -1), CvUtil.FONT_CENTER_JUSTIFY, iTextX + iShift, iTextY + iShift, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
			screen.show(szName)

	# Menfolk: every kind of building this nation can have has its own fixed place, the same in every city and always of the same size.
	# In the top row the buildings nobody works in, below them the others
	def setTownPlaces( self, pCity ):
		kCivilization = gc.getCivilizationInfo(pCity.getCivilizationType())
		aiPossible = self.dTown.keys()
		for iBuildingClass in range(gc.getNumBuildingClassInfos()):
			iBuilding = kCivilization.getCivilizationBuildings(iBuildingClass)
			if iBuilding >= 0:
				iSpecial = gc.getBuildingInfo(iBuilding).getSpecialBuildingType()
				if iSpecial >= 0 and iSpecial not in aiPossible:
					aiPossible.append(iSpecial)
		aiWork = []
		aiOther = []
		for iSpecial in self.aiTownOrder:
			if iSpecial in aiPossible:
				if self.abTownWork[iSpecial]:
					aiWork.append(iSpecial)
				else:
					aiOther.append(iSpecial)

		iAreaX, iAreaY, iAreaWidth, iAreaHeight = CITY["Town"]
		if len(aiOther) > 0:
			iStep = iAreaWidth / len(aiOther)
			iSize = min(iStep, yResolution * 52 / 1000)
			for i in range(len(aiOther)):
				self.placeTownBuilding(aiOther[i], iAreaX + i * iStep + (iStep - iSize) / 2, iAreaY, iSize)
			iAreaY += iSize * 8 / 10
			iAreaHeight -= iSize * 8 / 10

		# first the buildings with a bar below them (bells, hammers ...), then those with a column of goods on their right side:
		# as many of them in a row as make the pictures largest
		aiBar = []
		aiGoods = []
		for iSpecial in aiWork:
			if len(self.getGoodsMade(pCity, iSpecial)) > 0:
				aiGoods.append(iSpecial)
			else:
				aiBar.append(iSpecial)
		self.dTownAbove = {} # (goods building -> the one behind it)
		iBar = STACK_BAR_HEIGHT * 5 / 4 + 2 # (the bar lies in front of the buildings)
		iSide = self.getGoodsColumn()
		iBest = 0
		for iMoved in range(min(4, len(aiGoods) + 1)): # so many buildings with goods stand at the end of the row at the back, if that saves a row
			for iBarRows in range(1, 4):
				if iMoved > 0 and iBarRows > 1:
					continue
				for iGoodsRows in range(1, 9):
					iBarColumns = max(1, (len(aiBar) + iMoved + iBarRows - 1) / iBarRows)
					iGoodsColumns = max(1, (len(aiGoods) - iMoved + iGoodsRows - 1) / iGoodsRows)
					# the rows at the back are smaller (90 %), as if they were farther away
					iPitch = (iAreaHeight - iBarRows * iBar) * 100 / (iBarRows * 90 + iGoodsRows * 100 + 33) # (33: the feet of the last row)
					# (82: the pictures have empty edges, so the buildings of two rows hardly touch)
					iSize = min(((iAreaWidth - iMoved * (iSide + 4)) / iBarColumns - 2) * 100 / 90, iAreaWidth / iGoodsColumns - iSide - 4, iPitch * 100 / 82)
					if iSize > iBest:
						iBest = iSize
						tBest = (iMoved, iBarRows, iBarColumns, iGoodsRows, iGoodsColumns, iPitch)
		if iBest > 0:
			iMoved, iBarRows, iBarColumns, iGoodsRows, iGoodsColumns, iPitch = tBest
			iBack = iBest * 87 / 100
			iBest = iBest * 955 / 1000 # air between the rows
			iBackPitch = iPitch * 90 / 100
			# the production bars of all rows at the same distance; the buildings small enough for some air between the rows, the people
			# as large as they would be without that
			iFirstBar = iAreaY + iBackPitch + iBack * 15 / 100 - yResolution * 11 / 1000 # (a little up, close to the top row)
			iLastBar = iAreaY + iBarRows * (iBackPitch + iBar) + iGoodsRows * iPitch + iBest * 15 / 100
			iPeopleBack = iBack * 89 / 100
			iPeople = iBest * 89 / 100
			iRowStep = (iLastBar - iFirstBar) / max(1, iBarRows + iGoodsRows - 1)
			iBest = min(iBest, iRowStep * 94 / 100)
			iBack = min(iBack, iBest * 94 / 100)
			iStep = (iAreaWidth - iMoved * (iSide + 4)) / iBarColumns
			aiBack = aiBar + aiGoods[:iMoved]
			aiGoods = aiGoods[iMoved:]
			for i in range(len(aiBack)):
				iX = iAreaX + (i % iBarColumns) * iStep + (iStep - iBack) / 2
				if i > len(aiBar):
					iX += (i - len(aiBar)) * (iSide + 4)
				self.placeTownBuilding(aiBack[i], iX, iFirstBar + (i / iBarColumns) * iRowStep - iBack * 87 / 100, iBack, iPeopleBack)
			for i in range(len(aiGoods)):
				iStep = iAreaWidth / iGoodsColumns
				self.placeTownBuilding(aiGoods[i], iAreaX + (i % iGoodsColumns) * iStep + (iStep - iBest - iSide) / 2, iFirstBar + (iBarRows + i / iGoodsColumns) * iRowStep - iBest * 87 / 100, iBest, iPeople)
				if i >= iGoodsColumns:
					self.dTownAbove[aiGoods[i]] = aiGoods[i - iGoodsColumns]

	# Menfolk: the largest height of the colonists on the plots, a little more than that of the people in front of the buildings
	def getPlotPeople( self ):
		iPeople = 0
		for iSpecial in self.dTownPeople.keys():
			if self.abTownWork[iSpecial]:
				iPeople = max(iPeople, self.dTownPeople[iSpecial])
		if iPeople == 0:
			return yResolution
		return iPeople * 120 / 100

	# Menfolk: width of the column with the goods beside a building
	def getGoodsColumn( self ):
		return STACK_BAR_HEIGHT * 2

	# Menfolk: the goods made in the buildings of a slot
	def getGoodsMade( self, pCity, iSpecial ):
		aiGoods = []
		kCivilization = gc.getCivilizationInfo(pCity.getCivilizationType())
		for iProfession in range(gc.getNumProfessionInfos()):
			kProfession = gc.getProfessionInfo(iProfession)
			if kProfession.getSpecialBuilding() == iSpecial and kProfession.isCitizen() and not kProfession.isWorkPlot() and kCivilization.isValidProfession(iProfession):
				for iIndex in range(kProfession.getNumYieldsProduced()):
					iGood = kProfession.getYieldsProduced(iIndex)
					if iGood == YieldTypes.YIELD_FOOD:
						continue # most of it comes from the land and the number is that of the whole city: it stays in the goods bar
					if iGood >= 0 and gc.getYieldInfo(iGood).isCargo() and iGood not in aiGoods:
						aiGoods.append(iGood)
		return aiGoods

	# Menfolk: the goods shown at a building: those being produced now, or with "Show all" everything it can make. The others are in
	# the goods bar if there is a stock
	def getGoodsAtBuilding( self, pCity, iSpecial ):
		aiGoods = []
		for iGood in self.dTownGoods.get(iSpecial, []):
			if SHOW_ALL_YIELDS or pCity.getBaseRawYieldProduced(iGood) > 0 or pCity.calculateActualYieldProduced(iGood) > 0:
				aiGoods.append(iGood)
		return aiGoods

	# Menfolk: a small framed box for every good a building makes: icon (to drag), stock and production (orange: less than the
	# colonists could make, because something is missing)
	def drawBuildingGoods( self, screen, pCity, iSpecial, aiGoods, bAmounts, HideList ):
		if len(aiGoods) == 0:
			return False
		# a column on the right side of the building, standing on the ground like the people
		iWidth = self.getGoodsColumn()
		iX = BUILDING_GRID[iSpecial][0] + STACK_BAR_HEIGHT + BUILDING_GRID[iSpecial][3] + 1
		iBottom = self.getGoodsBase(iSpecial)
		iAreaHeight = BUILDING_GRID[iSpecial][3] * 79 / 100
		iAbove = self.dTownAbove.get(iSpecial, -1)
		if iAbove in self.dTown:
			iAreaHeight = min(iAreaHeight, iBottom - self.getGoodsBase(iAbove) - 1) # (not into the goods of the building behind it)
		bTwoLines = (bAmounts and len(aiGoods) * STACK_BAR_HEIGHT * 3 / 2 <= iAreaHeight) # the production below the stock
		iHeight = STACK_BAR_HEIGHT * 3 / 2
		if not bTwoLines:
			iHeight = min(STACK_BAR_HEIGHT, iAreaHeight / len(aiGoods))
		iAreaY = iBottom - iHeight * len(aiGoods)
		iIcon = min(iHeight - 3, iWidth * 42 / 100)
		iFigures = (iWidth - iIcon - 4) * 100 / (STACK_BAR_HEIGHT * 27) # how many fit beside the icon
		iLine = STACK_BAR_HEIGHT * 3 / 4
		for i in range(len(aiGoods)):
			iGood = aiGoods[i]
			szGood = str(iSpecial) + "-" + str(iGood)
			iY = iAreaY + i * iHeight
			screen.addDDSGFC("BuildingGoodBox" + szGood, ArtFileMgr.getInterfaceArtInfo("INTERFACE_WIDE_BOX").getPath(), iX, iY, iWidth - 1, iHeight - 1, WidgetTypes.WIDGET_HELP_YIELD, iGood, -1)
			screen.addDragableButton("BuildingGood" + szGood, gc.getYieldInfo(iGood).getIcon(), "", iX + 2, iY + (iHeight - 1 - iIcon) / 2, iIcon, iIcon, WidgetTypes.WIDGET_MOVE_CARGO_TO_TRANSPORT, iGood, -1, ButtonStyles.BUTTON_STYLE_IMAGE)
			iStored = pCity.getYieldStored(iGood)
			szColor = "119,255,255"
			if iStored > pCity.getMaxYieldCapacity() and not gc.getYieldInfo(iGood).isIgnoredForStorageCapacity():
				szColor = "240,110,90"
			szStored = str(iStored)
			if iStored >= 1000 and len(szStored) > iFigures:
				szStored = str(iStored / 1000) + "k"
			szText = u"<color=%s>%s</color>" % (szColor, szStored)
			iProduced = pCity.calculateActualYieldProduced(iGood)
			szColor = "150,205,130"
			if pCity.getBaseRawYieldProduced(iGood) > iProduced:
				szColor = "240,150,90" # something is missing, more could be made here
			szProduced = u""
			if bTwoLines and (iProduced > 0 or szColor[0] == "2"):
				szProduced = u"<color=" + szColor + u">+%d</color>" % iProduced
			iTextX = iX + iIcon + 3 + (iWidth - iIcon - 4) / 2
			iTextY = iY + (iHeight - iLine) / 2
			if szProduced != u"":
				iTextY = iY + iHeight / 2 - iLine
			screen.setLabel("BuildingGoodText" + szGood, "Background", self.setFontSize(szText, -1), CvUtil.FONT_CENTER_JUSTIFY, iTextX, iTextY, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_YIELD, iGood, -1)
			screen.show("BuildingGoodText" + szGood)
			if szProduced != u"":
				screen.setLabel("BuildingGoodMade" + szGood, "Background", self.setFontSize(szProduced, -1), CvUtil.FONT_CENTER_JUSTIFY, iTextX, iTextY + iLine, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_YIELD, iGood, -1)
				screen.show("BuildingGoodMade" + szGood)
				self.dBarSpecial["BuildingGoodMade" + szGood] = iSpecial
				HideList.append("BuildingGoodMade" + szGood)
			for szName in ("BuildingGoodBox", "BuildingGood", "BuildingGoodText"):
				self.dBarSpecial[szName + szGood] = iSpecial # a click opens the panel to upgrade the building
				HideList.append(szName + szGood)
		return bTwoLines # (the production stands beside the goods)

	# Menfolk: the box on the right, its tabs, and the transport button with the first ship that has room
	def drawTiles( self, screen, pCity, HideList ):
		iX, iY, iWidth, iHeight = CITY["TileR"]
		self.aiLandCells = []
		if self.iRightBox == VIEW_LAND:
			self.drawLandTile(screen, pCity, iX, iY, iWidth, iHeight, HideList)
		else:
			self.tShownCenter = None
		if self.iRightBox == VIEW_SHIPS: # (the ships: see drawShips)
			screen.setText("CityViewText1", "Background", self.setFontSize(u"<color=235,222,190>" + localText.getText("TXT_KEY_CITY_VIEW_SHIPS", ()) + u"</color>", 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, -1)
			screen.show("CityViewText1")
			HideList.append("CityViewText1")
		if self.iCityView != VIEW_ORDERS:
			self.drawViewSwitch(screen, HideList)
		self.drawTransportTile(screen, pCity, HideList)

	# Menfolk: the button of a tile with its name; returns the area below the name
	# Menfolk: a name for a place of this width: in smaller letters if it is too long, and shortened if that is not enough
	def fitText( self, szName, iWidth ):
		for iSize in (0, -1):
			szText = self.setFontSize(u"<color=235,222,190>" + szName + u"</color>", iSize)
			if CyInterface().determineWidth(szText) <= iWidth:
				return szText
		iLength = len(szName)
		while iLength > 3 and CyInterface().determineWidth(szText) > iWidth:
			iLength -= 1
			szText = self.setFontSize(u"<color=235,222,190>" + szName[:iLength].rstrip() + u"...</color>", -1)
		return szText

	def addTile( self, screen, iView, szKey, iX, iY, iWidth, iHeight, HideList ):
		szName = "CityViewTile" + str(iView)
		screen.setImageButton(szName, "", iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_CITY_VIEW, iView, self.iShownShip)
		HideList.append(szName)
		szName = "CityViewText" + str(iView)
		screen.setText(szName, "Background", self.setFontSize(u"<color=235,222,190>" + localText.getText(szKey, ()) + u"</color>", 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, iView, self.iShownShip)
		screen.show(szName)
		HideList.append(szName)
		iText = STACK_BAR_HEIGHT * 9 / 10 + 2
		return (iX + 6, iY + iText, iWidth - 12, iHeight - iText - 6)

	# Menfolk: the land around the city as a board of plots. A colonist can be dropped on every plot and dragged away from it; a plot in
	# use shows what is harvested there. A colonist dropped on the city in the middle gets the most suitable plot
	def drawLandTile( self, screen, pCity, iX, iY, iWidth, iHeight, HideList ):
		screen.setText("CityViewText1", "Background", self.setFontSize(u"<color=235,222,190>" + localText.getText("TXT_KEY_CITY_VIEW_LAND", ()) + u"</color>", 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_LAND, -1)
		screen.show("CityViewText1")
		HideList.append("CityViewText1")
		iText = STACK_BAR_HEIGHT * 9 / 10
		iDiameter = self.getShownDiameter()
		iBoxX, iBoxY = iX, iY
		iCell = CITY["LandMapSize"] / self.getZoomDiameter()
		iX += (iWidth - iCell * iDiameter) / 2
		iY += iText + (iHeight - iText - iCell * iDiameter) / 2
		bMap = self.isLandMapFitting(pCity)
		# either the icons of the game on the map or the boxes, not both
		bBoxes = not (bMap and self.bPlotIcons)
		pCity.setYieldIconsShown(not bBoxes)
		if self.isLandMap():
			aszParts, iNext = CvGoodsSort.drawWordButton(screen, "CityLandIconsToggle", localText.getText("TXT_KEY_CITY_PLOT_ICONS", ()), self.bPlotIcons, iBoxX + 4, iBoxY + 3, iText - 4, WidgetTypes.WIDGET_GENERAL, PLOT_ICONS_TOGGLE)
			HideList.extend(aszParts)
		if self.isLandMap():
			self.tMapDrawn = self.getMapPosition(pCity)
			if bMap:
				iCell = self.tMapDrawn[2]
			elif self.iZoomWait > 0 or self.bLookAgain or self.iZoomMeasured != self.tMapDrawn:
				return # (the camera still moves; if the map does not come to fit, pictures of the terrain take its place)
		iMapWidth = CyMap().getGridWidth()
		szShade = "Art/Interface/Screens/City_Management/Menfolk_shade.dds"
		aiLandGoods = self.getLandGoods(pCity)
		for iPlotIndex in range(gc.getNUM_CITY_PLOTS()):
			pPlot = pCity.getCityIndexPlot(iPlotIndex)
			if pPlot.isNone() or not self.isPlotShown(pCity, pPlot):
				continue
			iDX = pPlot.getX() - pCity.getX()
			if iDX > iDiameter:
				iDX -= iMapWidth
			elif iDX < -iDiameter:
				iDX += iMapWidth
			iCellX = iX + (iDiameter / 2 + iDX) * iCell
			iCellY = iY + (iDiameter / 2 - pPlot.getY() + pCity.getY()) * iCell
			szPlot = str(iPlotIndex)

			szArt = ""
			if bMap: # the button lies unseen on the plot of the map
				pPoint = CyEngine().worldPointToScreenPoint(pPlot.getPoint())
				iCellX = int(pPoint.x) - iCell / 2
				iCellY = int(pPoint.y) - iCell / 2
			elif pPlot.getFeatureType() >= 0:
				szArt = gc.getFeatureInfo(pPlot.getFeatureType()).getButton()
			if szArt == "" and not bMap:
				szArt = gc.getTerrainInfo(pPlot.getTerrainType()).getButton()

			if iPlotIndex == gc.getCITY_HOME_PLOT():
				screen.setImageButton("CityLandHome", szArt, iCellX, iCellY, iCell - 2, iCell - 2, WidgetTypes.WIDGET_CITY_VIEW, VIEW_LAND, -1)
				# on the left the choice of what the city harvests here, on the right what it harvests
				iHalf = (iCell - 6) / 2 - 1
				screen.setImageButton("CityLandChange", "Art/Interface/Game Hud/Actions/Change_profession.dds", iCellX + 2, iCellY + (iCell - iHalf) / 2, iHalf, iHalf, WidgetTypes.WIDGET_CITY_CENTER_PLOT, -1, -1)
				HideList.append("CityLandHome")
				HideList.append("CityLandChange")
				self.tShownCenter = self.getCenterHarvest(pCity)
				if bBoxes:
					self.drawPlotGoods(screen, pPlot, szPlot, [iGood for iGood, iAmount in self.tShownCenter][:2], iCellX, iCellY, iCell, HideList)
				continue

			# (a click works as on the frames around the places: the colonist being placed goes there)
			szName = "CityPlaceLitSmall" + szPlot
			screen.setImageButton(szName, szArt, iCellX, iCellY, iCell - 2, iCell - 2, WidgetTypes.WIDGET_CITY_PLOT_INFO, iPlotIndex, -1) # (with the help of the plot)
			HideList.append(szName)
			pUnit = pCity.getUnitWorkingPlot(iPlotIndex)
			iWorker = -1
			if not pUnit.isNone():
				iWorker = pUnit.getID()
			self.aiLandCells.append((iPlotIndex, iCellX, iCellY, iCell, iWorker))
			if pUnit.isNone():
				if not pCity.canWork(pPlot):
					self.addLandPicture(screen, "CityLandShut" + szPlot, szShade, iCellX, iCellY, iCell - 2, iCell - 2, HideList)
				elif pPlot.getBonusType() >= 0 and bBoxes: # (as large as the goods of a plot in use, and in the same corner)
					iIcon = min(iCell * 54 / 100 - 5, (iCell - 6) / 2 - 1)
					self.addLandPicture(screen, "CityLandBonus" + szPlot, gc.getBonusInfo(pPlot.getBonusType()).getButton(), iCellX + iCell - iIcon - 3, iCellY + 2, iIcon, iIcon, HideList)
				if bBoxes and pCity.canWork(pPlot):
					self.drawFreePlotGoods(screen, pPlot, szPlot, aiLandGoods, iCellX, iCellY, iCell, HideList)
				continue

			iFigureHeight = min(iCell - 6, self.getPlotPeople() * 88 / 100) # (standing at the lower edge)
			iFigure = min(iCell * 46 / 100, iFigureHeight / 2)
			iFigureX = iCellX + 2 + (iCell * 46 / 100 - iFigure) / 2
			iFigureY = iCellY + iCell - 4 - iFigureHeight
			if pUnit.isColonistLocked():
				screen.addDDSGFC("CityLandLock" + szPlot, ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_CITIZEN_LOCK_GLOW").getPath(), iFigureX, iFigureY + iFigureHeight * 2 / 3, iFigure, iFigureHeight / 3, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest("CityLandLock" + szPlot, HitTestTypes.HITTEST_NOHIT)
				HideList.append("CityLandLock" + szPlot)
			szName = "CityLandWorker" + szPlot
			screen.addDragableButton(szName, pUnit.getFullLengthIcon(), "", iFigureX, iFigureY, iFigure, iFigureHeight, WidgetTypes.WIDGET_CITIZEN, pUnit.getID(), -1, ButtonStyles.BUTTON_STYLE_IMAGE)
			HideList.append(szName)
			if not bBoxes:
				continue

			# what is harvested: icon and amount
			aiGoods = []
			if pUnit.getProfession() != ProfessionTypes.NO_PROFESSION:
				kProfession = gc.getProfessionInfo(pUnit.getProfession())
				for iIndex in range(kProfession.getNumYieldsProduced()):
					iGood = kProfession.getYieldsProduced(iIndex)
					if iGood >= 0 and iGood not in aiGoods and len(aiGoods) < 2 and (iIndex == 0 or pPlot.getYield(YieldTypes(iGood)) > 0):
						aiGoods.append(iGood)
			iGoodX = iCellX + iFigure + 2
			iGoodWidth = iCell - iFigure - 5
			iBoxHeight = (iCell - 6) / 2 - 1
			self.drawPlotGoods(screen, pPlot, szPlot, aiGoods, iCellX, iCellY, iCell, HideList)

			# the improvement in the lower corner, with its own help (-2: see CvDLLWidgetData::parseCityPlotHelp)
			if len(aiGoods) < 2 and pPlot.getImprovementType() >= 0:
				szArt = gc.getImprovementInfo(pPlot.getImprovementType()).getButton()
				if szArt != "":
					iBoxY = iCellY + 2 + iBoxHeight + 2
					iIcon = min(iGoodWidth, iBoxHeight) - 2
					self.addLandPicture(screen, "CityLandImprovementBox" + szPlot, szShade, iGoodX, iBoxY, iGoodWidth, iBoxHeight, HideList)
					szName = "CityPlaceLitImprovement" + szPlot
					screen.setImageButton(szName, szArt, iGoodX + (iGoodWidth - iIcon) / 2, iBoxY + (iBoxHeight - iIcon) / 2, iIcon, iIcon, WidgetTypes.WIDGET_CITY_PLOT_INFO, iPlotIndex, -2)
					HideList.append(szName)

	# Menfolk: the right half of a plot button: a good in the upper corner, a second one below it, both large with the amount on the lower edge
	def drawPlotGoods( self, screen, pPlot, szPlot, aiGoods, iCellX, iCellY, iCell, HideList ):
		szShade = "Art/Interface/Screens/City_Management/Menfolk_shade.dds"
		iFigure = iCell * 46 / 100
		iGoodX = iCellX + iFigure + 2
		iGoodWidth = iCell - iFigure - 5
		iBoxHeight = (iCell - 6) / 2 - 1
		iIcon = min(iGoodWidth, iBoxHeight) - 2
		iIconX = iGoodX + (iGoodWidth - iIcon) / 2
		iLine = STACK_BAR_HEIGHT * 3 / 4
		iFont = 0
		if iCell < STACK_BAR_HEIGHT * 3:
			iFont = -1
		for i in range(len(aiGoods)):
			szGood = szPlot + "-" + str(i)
			iBoxY = iCellY + 2 + i * (iBoxHeight + 2)
			iAmount = pPlot.getYield(YieldTypes(aiGoods[i]))
			iTextY = iBoxY + iBoxHeight - iLine - 1
			self.addLandPicture(screen, "CityLandGoodBox" + szGood, szShade, iGoodX, iBoxY, iGoodWidth, iBoxHeight, HideList)
			self.addLandPicture(screen, "CityLandGood" + szGood, gc.getYieldInfo(aiGoods[i]).getIcon(), iIconX, iBoxY + (iBoxHeight - iIcon) / 2, iIcon, iIcon, HideList)
			for iShift, szColor in ((1, "8,8,8"), (-1, "8,8,8"), (0, "130,240,110")): # (green as all production, with a shadow on two sides)
				szName = "CityLandAmount" + str(iShift) + "-" + szGood
				screen.setLabel(szName, "Background", self.setFontSize(u"<color=%s>+%d</color>" % (szColor, iAmount), iFont), CvUtil.FONT_RIGHT_JUSTIFY, iGoodX + iGoodWidth - 2 + iShift, iTextY + iShift, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
				screen.show(szName)
				HideList.append(szName)

	# Menfolk: the goods colonists can harvest on plots
	def getLandGoods( self, pCity ):
		kCivilization = gc.getCivilizationInfo(pCity.getCivilizationType())
		aiGoods = []
		for iProfession in range(gc.getNumProfessionInfos()):
			kProfession = gc.getProfessionInfo(iProfession)
			if kProfession.isWorkPlot() and kCivilization.isValidProfession(iProfession) and kProfession.getNumYieldsProduced() > 0:
				iGood = kProfession.getYieldsProduced(0)
				if iGood >= 0 and iGood not in aiGoods:
					aiGoods.append(iGood)
		return aiGoods

	# Menfolk: what a free plot would give: small icons at the lower edge, first the food, then the other good of which it gives most
	# (several if they give the same amount); from the left, a second row above the first
	def drawFreePlotGoods( self, screen, pPlot, szPlot, aiLandGoods, iCellX, iCellY, iCell, HideList ):
		aShown = []
		iMost = 0
		aBest = []
		for iGood in aiLandGoods:
			iAmount = pPlot.getFreeYield(iGood)
			if iAmount <= 0:
				continue
			if iGood == YieldTypes.YIELD_FOOD:
				aShown.append((iGood, iAmount))
			elif iAmount > iMost:
				iMost = iAmount
				aBest = [(iGood, iAmount)]
			elif iAmount == iMost:
				aBest.append((iGood, iAmount))
		# not more than there is room for (the most valuable ones then): one row only, the plots are small
		aPrices = [(-self.getGoodsPrice(iGood), iGood, iAmount) for iGood, iAmount in aBest]
		aPrices.sort()
		iRoom = 3
		aShown = (aShown + [(iGood, iAmount) for iPrice, iGood, iAmount in aPrices])[:iRoom]
		iIcon = (iCell - 12) / 3
		iLine = STACK_BAR_HEIGHT * 3 / 4
		for i in range(len(aShown)):
			iGood, iAmount = aShown[i]
			szGood = szPlot + "-" + str(i)
			iX = iCellX + 3 + (i % 3) * (iIcon + (iCell - 8 - iIcon * 3) / 2)
			iY = iCellY + iCell - 5 - iIcon - (i / 3) * (iIcon + 2)
			self.addLandPicture(screen, "CityLandFreeBox" + szGood, "Art/Interface/Screens/City_Management/Menfolk_shade.dds", iX - 1, iY - 1, iIcon + 2, iIcon + 2, HideList)
			self.addLandPicture(screen, "CityLandFree" + szGood, gc.getYieldInfo(iGood).getIcon(), iX, iY, iIcon, iIcon, HideList)
			for iShift, szColor in ((1, "8,8,8"), (-1, "8,8,8"), (0, "130,240,110")): # (as the amounts of the plots in use)
				szName = "CityLandFreeAmount" + str(iShift) + "-" + szGood
				screen.setLabel(szName, "Background", self.setFontSize(u"<color=%s>%d</color>" % (szColor, iAmount), -1), CvUtil.FONT_RIGHT_JUSTIFY, iX + iIcon + iShift, iY + iIcon - iLine + iShift, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
				screen.show(szName)
				HideList.append(szName)

	# Menfolk: what the city harvests on its own plot: (good, amount)
	def getCenterHarvest( self, pCity ):
		aHarvest = []
		for iGood in range(YieldTypes.NUM_YIELD_TYPES):
			iAmount = pCity.plot().getYield(YieldTypes(iGood))
			if iAmount > 0:
				aHarvest.append((iGood, iAmount))
		return tuple(aHarvest)

	# Menfolk: a picture on a plot that lets the mouse through to the plot
	def addLandPicture( self, screen, szName, szArt, iX, iY, iWidth, iHeight, HideList ):
		screen.addDDSGFC(szName, szArt, iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
		HideList.append(szName)

	# Menfolk: the tabs beside the box on the right: the plots, what can be built, the ships. The one that is open has a light frame. A
	# colonist can be dropped on the first, goods on the last
	def drawViewSwitch( self, screen, HideList ):
		iX, iY, iWidth, iHeight, iStep = CITY["Switch"]
		iIcon = iWidth - 4
		for szTab, iView, eWidget, iData, szArt in (
				("CitySwitch", VIEW_LAND, WidgetTypes.WIDGET_CITY_VIEW, VIEW_LAND, ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_MAP_BUTTON").getPath()),
				("CityBuildSwitch", VIEW_BUILD, WidgetTypes.WIDGET_GENERAL, BUILDING_MANAGMENT_TOGGLE, ArtFileMgr.getInterfaceArtInfo("INTERFACE_CITY_BUILD_BUTTON").getPath()),
				("CityShipSwitch", VIEW_SHIPS, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, "Art/Interface/Game Hud/Actions/" + SHIP_ORDERS_RIGHT[0][1])):
			screen.addDDSGFC(szTab + "Edge", "Art/Interface/Screens/City_Management/Menfolk_edge.dds", iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setImageButton(szTab, "Art/Interface/Screens/City_Management/Menfolk_panel.dds", iX + 1, iY + 1, iWidth - 2, iHeight - 2, eWidget, iData, -1)
			iMargin = 0
			if iView == VIEW_SHIPS:
				iMargin = iIcon * SHIP_ORDER_MARGIN / 100 # (this picture has an empty edge)
			screen.setImageButton(szTab + "Icon", szArt, iX + 2 - iMargin, iY + (iHeight - iIcon) / 2 - iMargin, iIcon + iMargin * 2, iIcon + iMargin * 2, eWidget, iData, -1)
			aszParts = [szTab + "Edge", szTab, szTab + "Icon"]
			if self.iRightBox == iView:
				screen.addDDSGFC(szTab + "Open", "Art/Interface/Screens/City_Management/Menfolk_place_lit.dds", iX, iY, iWidth, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szTab + "Open", HitTestTypes.HITTEST_NOHIT)
				aszParts.append(szTab + "Open")
			for szPart in aszParts:
				screen.show(szPart)
				HideList.append(szPart)
			iY += iStep

	# Menfolk: the ships in the dock (overhaul) come after those that can sail
	def dockedLast( self, apShips ):
		return [pShip for pShip in apShips if pShip.getImmobileTimer() <= 0] + [pShip for pShip in apShips if pShip.getImmobileTimer() > 0]

	def drawTransportTile( self, screen, pCity, HideList ):
		pShown = None
		apShips = []
		CyInterface().cacheInterfacePlotUnits(pCity.plot())
		for i in range(CyInterface().getNumCachedInterfacePlotUnits()):
			pUnit = CyInterface().getCachedInterfacePlotUnit(i)
			if pUnit and pUnit.getOwner() == pCity.getOwner() and pUnit.cargoSpace() > 0 and not pUnit.isCargo():
				apShips.append(pUnit)
		apShips = self.dockedLast(apShips)
		iShips = len(apShips)
		# it stays with its ship, so that the orders below always go to the one the player has seen there (the arrow shows the next one)
		iPosition = 0
		for i in range(iShips):
			if apShips[i].getID() == self.iShownShip:
				pShown = apShips[i]
				iPosition = i
		if pShown is None:
			for i in range(iShips):
				if pShown is None or (pShown.isFull() and not apShips[i].isFull()):
					pShown = apShips[i]
					iPosition = i
		self.iNextShip = -1
		if iShips > 1:
			self.iNextShip = apShips[(iPosition + 1) % iShips].getID()
		self.iShownShip = -1
		self.tShownHold = ()
		if pShown is not None:
			self.iShownShip = pShown.getID()
			self.iShownCargo = pShown.getCargo()
		iX, iY, iWidth, iHeight = CITY["Transport"]
		iX, iY, iWidth, iHeight = self.addTile(screen, VIEW_SHIPS, "TXT_KEY_CITY_VIEW_SHIPS", iX, iY, iWidth, iHeight, HideList)
		if pShown is None:
			return
		iText = STACK_BAR_HEIGHT
		szCount = u"<color=235,222,190>%d / %d</color>" % (iPosition + 1, iShips)
		iNameX = iX + iWidth / 2
		iNameWidth = iWidth
		iJustify = CvUtil.FONT_CENTER_JUSTIFY
		if iShips > 1: # the name on the left, up to the number of the ship and the arrow
			iNameX = iX
			iNameWidth = iWidth - iText * 12 / 10 - CyInterface().determineWidth(self.setFontSize(szCount, -1)) - 8
			iJustify = CvUtil.FONT_LEFT_JUSTIFY
		screen.setText("CityViewText" + str(VIEW_SHIPS), "Background", self.fitText(pShown.getName(), iNameWidth), iJustify, iNameX, CITY["Transport"][1] + 4, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, self.iShownShip)

		# the orders at the bottom, as many as there is room for, the way to Europe first
		aOrders = []
		for iOrder in (3, 6, 1, 2, 0, 4, 5):
			if pShown.getCityOrderState(iOrder) != 0:
				aOrders.append(iOrder)
		# in a wide box the hold has the whole width, below it a small picture of the ship and the orders; in a narrow one ship and hold
		# lie side by side above the orders
		bWide = (iWidth > iHeight * 3 / 2)
		iOrderX = iX
		iOrderWidth = iWidth
		if bWide:
			iIcon = min(yResolution * 58 / 1000, iHeight * 46 / 100)
			iOrderX += iIcon + 8
			iOrderWidth -= iIcon + 8
		iButton = min(iOrderWidth / 3, yResolution * 58 / 1000, iHeight * 46 / 100)
		aOrders = aOrders[:max(3, iOrderWidth / iButton)]
		iHeight -= iButton
		dArt = {}
		for tOrder in SHIP_ORDERS_LEFT + SHIP_ORDERS_RIGHT:
			dArt[tOrder[0]] = tOrder[1]
		iMargin = iButton * SHIP_ORDER_MARGIN / 100
		aOrderButtons = []
		for i in range(len(aOrders)):
			iButtonX = iOrderX + (iOrderWidth - len(aOrders) * iButton) / 2 + i * iButton
			aOrderButtons.append((aOrders[i], "CityTransportOrder" + str(i), "Art/Interface/Game Hud/Actions/" + dArt[aOrders[i]], iButtonX, iY + iHeight))
		if not bWide:
			iIcon = min(iHeight, iWidth * 45 / 100, yResolution * 8 / 100)

		# the hold of the ship
		apCargo = []
		for i in range(CyInterface().getNumCachedInterfacePlotUnits()):
			pUnit = CyInterface().getCachedInterfacePlotUnit(i)
			pTransport = pUnit.getTransportUnit()
			if not pTransport.isNone() and pTransport.getID() == self.iShownShip:
				apCargo.append(pUnit)
		self.tShownHold = tuple([(pUnit.getID(), pUnit.getYieldStored()) for pUnit in apCargo])
		iSpace = max(1, pShown.getHoldCells())
		iHoldX = iX + iIcon + 12
		iHoldWidth = iWidth - iIcon - 14
		iHoldHeight = iHeight
		iWeight = pShown.getLoadPercent(False) # (-1: no limits)
		if iWeight >= 0 and not bWide:
			iHoldHeight -= STACK_BAR_HEIGHT
			szLoad = localText.getText("TXT_KEY_MENFOLK_LOAD_BOX", (iWeight, pShown.getLoadPercent(True)))
			screen.setText("CityTransportWeight", "Background", self.fitText(szLoad, iWidth), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + iHoldHeight, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, self.iShownShip)
			screen.show("CityTransportWeight")
			HideList.append("CityTransportWeight")
		if bWide:
			iHoldX = iX
			iHoldWidth = iWidth
			iHoldHeight -= 4
		if not bWide:
			iIcon = min(iIcon, iHoldHeight)
		iLargest = iIcon * 6 / 10
		if bWide:
			iLargest = iHoldHeight
		iCount = STACK_BAR_HEIGHT * 4 / 10 # the amounts stand at the lower edge of the goods, half below it
		iCell = 0
		for iTry in range(1, 5):
			iSize = min(iHoldWidth / ((iSpace + iTry - 1) / iTry), iHoldHeight / iTry - iCount, iLargest)
			if iSize > iCell:
				iCell = iSize
				iColumns = (iSpace + iTry - 1) / iTry
		iRows = (iSpace + iColumns - 1) / iColumns
		iHoldY = iY + (iHoldHeight - iRows * (iCell + iCount)) / 2
		iMove = (iHoldWidth - iColumns * iCell) / 2 # ship and hold in the middle of the box
		iHoldX += iMove
		iHoldWidth = iColumns * iCell
		iShipX, iShipY = iX + iMove, iY + (iHoldHeight - iIcon) / 2
		if bWide:
			iShipX, iShipY = iX, iY + iHeight + (iButton - iIcon) / 2
		aPictures = [("CityTransportShip", pShown.getButton(), iShipX, iShipY, iIcon)]
		for i in range(iSpace):
			iCellX = iHoldX + (i % iColumns) * iCell
			iCellY = iHoldY + (i / iColumns) * (iCell + iCount)
			aPictures.append(("CityTransportCell" + str(i), ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_BOX_CARGO").getPath(), iCellX, iCellY, iCell - 1))
		for szName, szArt, iPictureX, iPictureY, iSize in aPictures:
			screen.setImageButton(szName, szArt, iPictureX, iPictureY, iSize, iSize, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, self.iShownShip)
			HideList.append(szName)
		if bWide and iWeight >= 0: # on the lower edge of the picture the limit that is reached first
			iPercent = max(iWeight, pShown.getLoadPercent(True))
			iLine = STACK_BAR_HEIGHT * 9 / 10
			screen.addDDSGFC("CityTransportLimitBack", "Art/Interface/Screens/City_Management/Menfolk_shade.dds", iShipX, iShipY + iIcon - iLine, iIcon, iLine, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setHitTest("CityTransportLimitBack", HitTestTypes.HITTEST_NOHIT)
			HideList.append("CityTransportLimitBack")
			screen.setText("CityTransportLimit", "Background", self.setFontSize(self.getLoadColor(iPercent) + u"%d%%</color>" % iPercent, -1), CvUtil.FONT_CENTER_JUSTIFY, iShipX + iIcon / 2, iShipY + iIcon - iLine, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_SHIPS, self.iShownShip)
			screen.show("CityTransportLimit")
			HideList.append("CityTransportLimit")
		# what is on board can be dragged ashore, as on the cards of the transport view
		for i in range(min(iSpace, len(apCargo))):
			pCargo = apCargo[i]
			iCellX = iHoldX + (i % iColumns) * iCell
			iCellY = iHoldY + (i / iColumns) * (iCell + iCount)
			szName = "CityTransportLoad" + str(i)
			screen.addDragableButton(szName, pCargo.getButton(), "", iCellX + 2, iCellY + 2, iCell - 5, iCell - 5, WidgetTypes.WIDGET_MOVE_CARGO_TO_CITY, self.iShownShip, pCargo.getID(), ButtonStyles.BUTTON_STYLE_IMAGE)
			screen.show(szName)
			HideList.append(szName)
			if pCargo.isGoods():
				szText = "CityTransportCount" + str(i)
				screen.setLabel(szText, "Background", self.setFontSize(u"%d" % pCargo.getYieldStored(), 0), CvUtil.FONT_CENTER_JUSTIFY, iCellX + iCell / 2, iCellY + iCell - STACK_BAR_HEIGHT * 35 / 100, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szText, HitTestTypes.HITTEST_NOHIT)
				screen.show(szText)
				HideList.append(szText)
		if iShips > 1:
			iTextY = CITY["Transport"][1] + 4 # beside the name
			iTextX = iX + iWidth - iText * 2
			screen.setText("CityTransportMore", "Background", self.setFontSize(szCount, -1), CvUtil.FONT_RIGHT_JUSTIFY, iTextX + iText * 8 / 10, iTextY, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, SHIP_NEXT, -1)
			screen.show("CityTransportMore")
			HideList.append("CityTransportMore")
			screen.setImageButton("CityTransportNext", "Art/Interface/Screens/City_Management/ArrowRIGHT.dds", iTextX + iText, iTextY - 2, iText, iText, WidgetTypes.WIDGET_GENERAL, SHIP_NEXT, -1)
			HideList.append("CityTransportNext")
		for iOrder, szName, szArt, iButtonX, iButtonY in aOrderButtons:
			screen.setImageButton(szName, szArt, iButtonX - iMargin, iButtonY - iMargin, iButton + iMargin * 2, iButton + iMargin * 2, WidgetTypes.WIDGET_CITY_VIEW, SHIP_ORDER_FIRST + iOrder, self.iShownShip)
			HideList.append(szName)
			iState = pShown.getCityOrderState(iOrder)
			if iState == 2:
				screen.addDDSGFC(szName + "On", "Art/Interface/Screens/City_Management/Menfolk_place_lit.dds", iButtonX, iButtonY, iButton, iButton, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szName + "On", HitTestTypes.HITTEST_NOHIT)
				HideList.append(szName + "On")
			elif iState == 3 and iOrder != 0: # (an empty hold needs no shade on "unload all")
				screen.addDDSGFC(szName + "Off", "Art/Interface/Screens/City_Management/Menfolk_shade.dds", iButtonX + iButton / 8, iButtonY + iButton / 8, iButton * 3 / 4, iButton * 3 / 4, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szName + "Off", HitTestTypes.HITTEST_NOHIT)
				HideList.append(szName + "Off")

	# Menfolk: x, y without the title bar, distance of the lower edge of the goods including the title bar, size, distance of the production bar
	# including the title bar (the other functions count this way)
	def placeTownBuilding( self, iSpecial, iX, iY, iSize, iPeople = 0 ):
		self.dTownPeople[iSpecial] = iPeople or iSize * 80 / 100
		BUILDING_GRID[iSpecial] = [iX - STACK_BAR_HEIGHT, iY - CITY_TITLE_BAR_HEIGHT, CITY_TITLE_BAR_HEIGHT + iSize * 72 / 100, iSize, CITY_TITLE_BAR_HEIGHT + iSize * 87 / 100]

	# Menfolk: the lower end of the goods beside a building: the ground, but not much higher than in the other pictures of the row
	def getGoodsBase( self, iSpecial ):
		return max(self.getTownFeet(iSpecial, self.dTown[iSpecial]), BUILDING_GRID[iSpecial][1] + CITY_TITLE_BAR_HEIGHT + BUILDING_GRID[iSpecial][3] * 85 / 100)

	# Menfolk: where the ground is in the picture of a building
	def getTownFeet( self, iSpecial, iBuilding ):
		szArt = gc.getBuildingInfo(iBuilding).getArtInfo().getCityTexture()
		szArt = szArt.replace("\\", "/").lower()
		iFeet = TOWN_FEET.get(szArt[szArt.rfind("/") + 1:], 92)
		return BUILDING_GRID[iSpecial][1] + CITY_TITLE_BAR_HEIGHT + BUILDING_GRID[iSpecial][3] * iFeet / 100

	# Menfolk: the text in lines no wider than iWidth. A tag stays whole, and a colour goes on in the next line
	def wrapNotice(self, szText, iWidth):
		aszWords = []
		szWord = u""
		bTag = False
		for szChar in szText.replace(u"\n", u" "):
			if szChar == u"<":
				bTag = True
			elif szChar == u">":
				bTag = False
			if szChar == u" " and not bTag:
				aszWords.append(szWord)
				szWord = u""
			else:
				szWord += szChar
		aszWords.append(szWord)

		aszLines = []
		szLine = u""
		for szWord in aszWords:
			szNew = szWord
			if szLine:
				szNew = szLine + u" " + szWord
			if szLine and CyInterface().determineWidth(u"<font=2>" + szNew + u"</font>") > iWidth:
				iOpen = szLine.rfind(u"<color=")
				if iOpen > szLine.rfind(u"</color>"):
					aszLines.append(szLine + u"</color>")
					szLine = szLine[iOpen:szLine.find(u">", iOpen) + 1] + szWord
				else:
					aszLines.append(szLine)
					szLine = szWord
			else:
				szLine = szNew
		aszLines.append(szLine)
		return aszLines

	# Menfolk: the messages of weight, on the left of the map. A click on one puts it away, the picture before it shows the place
	def updateNotices(self):
		game = gc.getGame()
		if game.getActivePlayer() < 0:
			return
		bShow = CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp()
		tKey = (game.getNoticeState(), game.getActivePlayer(), bShow)
		if tKey == self.tNoticesKey:
			return
		self.tNoticesKey = tKey

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE)
		for szName in self.aszNotices:
			screen.hide(szName)
		self.aszNotices = []
		iNum = game.getNumNotices()
		if not bShow or iNum <= 0:
			return

		iX = 8
		iY = 96
		iWidth = max(340, min(500, screen.getXResolution() / 4))
		iLine = 18
		iText = iX + 42
		aRows = []
		iHeight = 30
		for i in range(min(iNum, NOTICES_SHOWN)):
			aszLines = self.wrapNotice(game.getNoticeText(i), iWidth - 56)
			iRow = max(30, len(aszLines) * iLine + 6)
			if aRows and iHeight + iRow > screen.getYResolution() / 2:
				break
			aRows.append((i, aszLines, iRow))
			iHeight += iRow
		iMore = iNum - len(aRows)
		if iMore > 0:
			iHeight += iLine + 2

		screen.addPanel("NoticePanel", u"", u"", True, False, iX, iY, iWidth, iHeight + 8, PanelStyles.PANEL_STYLE_HUD_HELP, WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.aszNotices.append("NoticePanel")
		screen.setText("NoticeTitle", "Background", u"<font=2b><color=255,230,160>" + localText.getText("TXT_KEY_MENFOLK_NOTICES", (iNum,)) + u"</color></font>", CvUtil.FONT_LEFT_JUSTIFY, iX + 10, iY + 7, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
		self.aszNotices.append("NoticeTitle")
		screen.setText("NoticeAll", "Background", u"<font=2><color=215,180,110>" + localText.getText("TXT_KEY_MENFOLK_NOTICES_DISMISS", ()) + u"</color></font>", CvUtil.FONT_RIGHT_JUSTIFY, iX + iWidth - 12, iY + 7, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, NOTICE_ALL, -1)
		self.aszNotices.append("NoticeAll")

		iRowY = iY + 30
		for (i, aszLines, iRow) in aRows:
			szIcon = game.getNoticeIcon(i)
			iPlace = NOTICE_LINE
			if game.isNoticePlace(i):
				iPlace = NOTICE_PLACE
				if not szIcon:
					szIcon = "Art/Interface/Screens/City_Management/ArrowRIGHT.dds"
			if szIcon:
				szName = "NoticePlace" + str(i)
				screen.setImageButton(szName, szIcon, iX + 10, iRowY + 2, 24, 24, WidgetTypes.WIDGET_GENERAL, iPlace, i)
				self.aszNotices.append(szName)
			iLineY = iRowY + max(2, (28 - len(aszLines) * iLine) / 2)
			for j in range(len(aszLines)):
				szName = "NoticeLine" + str(i * 100 + j)
				screen.setText(szName, "Background", u"<font=2><color=" + game.getNoticeColor(i) + u">" + aszLines[j] + u"</color></font>", CvUtil.FONT_LEFT_JUSTIFY, iText, iLineY + j * iLine, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, NOTICE_LINE, i)
				self.aszNotices.append(szName)
			iRowY += iRow
		if iMore > 0:
			screen.setText("NoticeMore", "Background", u"<font=2><color=200,190,165>" + localText.getText("TXT_KEY_MENFOLK_NOTICES_MORE", (iMore,)) + u"</color></font>", CvUtil.FONT_LEFT_JUSTIFY, iText, iRowY, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
			self.aszNotices.append("NoticeMore")
		for szName in self.aszNotices:
			screen.show(szName)

	# Menfolk: the tactic of the selected units and its phase, in a box of its own above the strength bar
	def updateTacticPane(self):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE)
		for szName in ("TacticPane", "TacticPaneIcon", "TacticPaneName", "TacticPanePhase"):
			screen.hide(szName)
		pUnit = CyInterface().getHeadSelectedUnit()
		if not pUnit or CyInterface().getHeadSelectedCity() or CyInterface().isCityScreenUp() or CyEngine().isGlobeviewUp() or CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_SHOW:
			return

		# (picture, name of the phase, phase, number of phases) of each unit
		lTactics = []
		for i in range(max(1, CyInterface().getLengthSelectionList())):
			pLoopUnit = CyInterface().getSelectionUnit(i)
			if not pLoopUnit:
				pLoopUnit = pUnit
			tTactic = self.readTactic(pLoopUnit)
			if not tTactic in lTactics:
				lTactics.append(tTactic)

		szButton, szPhase, iPhase, iPhases = lTactics[0]
		iCommand = -1
		bCanChoose = False
		for i in range(gc.getNumCommandInfos()):
			if gc.getCommandInfo(i).getType().startswith("COMMAND_TACTIC_"):
				if szButton and gc.getCommandInfo(i).getButton() == szButton:
					iCommand = i
				elif not szButton and not bCanChoose:
					bCanChoose = pUnit.canDoCommand(CommandTypes(i), -1, -1, False)

		if len(lTactics) > 1:
			szButton = ""
			szTitle = localText.getText("TXT_KEY_MENFOLK_TACTIC_SEVERAL", ())
			szText = localText.getText("TXT_KEY_MENFOLK_TACTIC_SEVERAL_HELP", ())
		elif szButton:
			szTitle = szPhase
			if iCommand >= 0:
				szTitle = gc.getCommandInfo(iCommand).getDescription()
			if iPhase > 0:
				szText = localText.getText("TXT_KEY_MENFOLK_TACTIC_STEP", (iPhase, iPhases, szPhase))
			else:
				szText = localText.getText("TXT_KEY_MENFOLK_TACTIC_REST", ())
		elif bCanChoose:
			szTitle = localText.getText("TXT_KEY_MENFOLK_TACTIC_NONE", ())
			szText = localText.getText("TXT_KEY_MENFOLK_TACTIC_NONE_HELP", ())
		else:
			return

		iWidth = UNIT_HEALTH_BAR_WIDTH + 6
		iHeight = 48
		iX = screen.getXResolution() - iWidth - 7
		iY = screen.getYResolution() - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT - STACK_BAR_HEIGHT - iHeight - 4
		iText = iX + 10
		screen.addPanel("TacticPane", u"", u"", True, False, iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_HUD_HELP, WidgetTypes.WIDGET_HELP_SELECTED, -2, -1)
		if szButton:
			screen.addDDSGFC("TacticPaneIcon", szButton, iX + 7, iY + 6, 36, 36, WidgetTypes.WIDGET_HELP_SELECTED, -2, -1)
			screen.show("TacticPaneIcon")
			iText = iX + 50
		screen.setText("TacticPaneName", "Background", u"<font=2b><color=255,230,160>" + szTitle + u"</color></font>", CvUtil.FONT_LEFT_JUSTIFY, iText, iY + 6, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_SELECTED, -2, -1)
		screen.setText("TacticPanePhase", "Background", u"<font=2>" + szText + u"</font>", CvUtil.FONT_LEFT_JUSTIFY, iText, iY + 24, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_HELP_SELECTED, -2, -1)
		screen.show("TacticPane")
		screen.show("TacticPaneName")
		screen.show("TacticPanePhase")

	# "<img=picture size=16></img> Form up (1/5)", as the DLL writes it; without the numbers in times of peace
	def readTactic(self, pUnit):
		szText = pUnit.getTacticText()
		iStart = szText.find(u"<img=")
		iEnd = szText.find(u" size=")
		iClose = szText.find(u"</img>")
		if iStart < 0 or iEnd < 0 or iClose < 0:
			return ("", u"", 0, 0)
		szButton = str(szText[iStart + 5:iEnd])
		szPhase = szText[iClose + 6:].strip()
		iOpen = szPhase.rfind(u"(")
		if iOpen > 0 and szPhase.endswith(u")"):
			lNumbers = szPhase[iOpen + 1:-1].split(u"/")
			if len(lNumbers) == 2 and lNumbers[0].isdigit() and lNumbers[1].isdigit():
				return (szButton, szPhase[:iOpen].strip(), int(lNumbers[0]), int(lNumbers[1]))
		return (szButton, szPhase, 0, 0)

	# Will update the info pane strings
	def updateInfoPaneStrings( self ):

		self.updateTacticPane() # Menfolk

		iRow = 0
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		pHeadSelectedCity = CyInterface().getHeadSelectedCity()
		pHeadSelectedUnit = CyInterface().getHeadSelectedUnit()

		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		bShift = CyInterface().shiftKey()

		self.SELECTION_PALEL_HEIGHT = LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT - (LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT / 10)
		self.SELECTION_PANEL_ROW_HEIGHT = self.SELECTION_PALEL_HEIGHT / 3
		self.SELECTION_PALEL_LEFT_COLUMN_WIDTH = 60

		screen.addPanel("SelectedUnitPanel", u"", u"", True, False, xResolution - LOWER_RIGHT_CORNER_BACKGROUND_WIDTH, yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT, LOWER_RIGHT_CORNER_BACKGROUND_WIDTH, LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT - (LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT / 10), PanelStyles.PANEL_STYLE_EMPTY, WidgetTypes.WIDGET_GENERAL, -1, -1)
		screen.hide("SelectedUnitPanel")

		bUnitHasPromotions = False

		if pHeadSelectedUnit != None:
			if pHeadSelectedUnit.getProfession() != ProfessionTypes.NO_PROFESSION:
				for i in range(gc.getNumPromotionInfos()):
					if (pHeadSelectedUnit.isHasPromotion(i) and not gc.getPromotionInfo(i).isGraphicalOnly()):
						bUnitHasPromotions = True
						break

		if bUnitHasPromotions:
			iHeight = (yResolution / 45)
		else:
			iHeight = (yResolution / 33) - 1

		screen.addTableControlGFC("SelectedUnitName", 1, xResolution - LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100, yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT, LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100 + 5, iHeight, False, False, self.SELECTION_PANEL_ROW_HEIGHT, self.SELECTION_PANEL_ROW_HEIGHT, TableStyles.TABLE_STYLE_STANDARD)
		screen.setStyle("SelectedUnitName", "Table_EmptyScroll_Style")
		screen.hide("SelectedUnitName")

		screen.addTableControlGFC("SelectedUnitText", 3, xResolution - LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100, yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT + iHeight, LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100 + 5, LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT - (LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT / 10), False, False, self.SELECTION_PANEL_ROW_HEIGHT, self.SELECTION_PANEL_ROW_HEIGHT, TableStyles.TABLE_STYLE_STANDARD)
		screen.setStyle("SelectedUnitText", "Table_EmptyScroll_Style")
		screen.hide("SelectedUnitText")
		screen.hide("SelectedUnitLabel")

		QueueWidth = CITY["Queue"][2]
		screen.addTableControlGFC("CityBuildQueue", 2, CITY["Queue"][0], CITY["Queue"][1], QueueWidth, CITY["Queue"][3], False, False, self.SELECTION_PANEL_ROW_HEIGHT, self.SELECTION_PANEL_ROW_HEIGHT, TableStyles.TABLE_STYLE_STANDARD)
		screen.setStyle("CityBuildQueue", "Table_EmptyScroll_Style")
		screen.hide("CityBuildQueue")

	# UNIT HEALTH BAR
		if (pHeadSelectedUnit and pHeadSelectedUnit.getUnitTravelState() == UnitTravelStates.NO_UNIT_TRAVEL_STATE and not pHeadSelectedCity and CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not CyEngine().isGlobeviewUp()):
			fPercentage = 1 - float(pHeadSelectedUnit.getDamage() / 100.0)
			screen.setBarPercentage("UnitHealthBar", InfoBarTypes.INFOBAR_STORED, fPercentage)
			if (fPercentage >= .666):
				screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_GREEN)
			elif (fPercentage >= .333):
				screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_YELLOW)
			else:
				screen.setStackedBarColors("UnitHealthBar", InfoBarTypes.INFOBAR_STORED, ColorTypes.COLOR_RED)
			screen.show("UnitHealthBar")
		else:
			screen.hide("UnitHealthBar")

		if (CyEngine().isGlobeviewUp() or CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_HIDE_ALL):
			screen.hide("TimeText")
			screen.hide("GoldText")
			self.updateSoldierPay() # Menfolk
			for iYield in EMPHASIZEYIELDS:
				screen.hide("MapYieldBox" + str(iYield))
				screen.hide("MapYieldIcon" + str(iYield))
				screen.hide("MapYieldEmphasize" + str(iYield))
				screen.hide("MapYieldDe-Emphasize" + str(iYield))

			screen.hide("MapBuildingSelectionMultiList")
			screen.hide("MapCityProductionBar")
			screen.hide("MapCityBuildQueue")
			screen.hide("MapCityLeftPanelShadow")
			screen.hide("MapCityRightPanelShadow")

			return
		else:
			screen.show("TimeText")
			screen.show("GoldText")
			self.updateSoldierPay() # Menfolk
			screen.setTableColumnHeader("CityBuildQueue", 0, u"", QueueWidth - (QueueWidth * 3 / 10))
			screen.setTableColumnHeader("CityBuildQueue", 1, u"", QueueWidth * 3 / 10)

		if (pHeadSelectedCity):
			iOrders = CyInterface().getNumOrdersQueued()
			for i in range(iOrders):
				if (not i == 0):

					szLeftBuffer = u""
					szRightBuffer = u""

					if ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_TRAIN ):
						szLeftBuffer = gc.getUnitInfo(CyInterface().getOrderNodeData1(i)).getDescription()
						szRightBuffer = self.getTurnsText(pHeadSelectedCity.getUnitProductionTurnsLeft(CyInterface().getOrderNodeData1(i), i))

						if (CyInterface().getOrderNodeSave(i)):
							szLeftBuffer = u"*" + szLeftBuffer

					elif ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_CONSTRUCT ):
						szLeftBuffer = gc.getBuildingInfo(CyInterface().getOrderNodeData1(i)).getDescription()
						szRightBuffer = self.getTurnsText(pHeadSelectedCity.getBuildingProductionTurnsLeft(CyInterface().getOrderNodeData1(i), i))

					elif ( CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_CONVINCE ):
						szLeftBuffer = gc.getFatherPointInfo(CyInterface().getOrderNodeData1(i)).getDescription()

					screen.appendTableRow("CityBuildQueue")
					screen.setTableText("CityBuildQueue", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_LEFT_JUSTIFY )
					screen.setTableText("CityBuildQueue", 1, iRow, szRightBuffer + "  ", "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_RIGHT_JUSTIFY )

					iRow += 1

		elif (pHeadSelectedUnit and CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW and not pHeadSelectedCity):
			screen.setTableColumnHeader("SelectedUnitName", 0, u"", LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100 + 5)
			screen.setTableColumnHeader("SelectedUnitText", 0, u"", LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100 - self.SELECTION_PALEL_LEFT_COLUMN_WIDTH)
			screen.setTableColumnHeader("SelectedUnitText", 1, u"", self.SELECTION_PALEL_LEFT_COLUMN_WIDTH)

			if (CyInterface().mirrorsSelectionGroup()):
				pSelectedGroup = pHeadSelectedUnit.getGroup()
			else:
				pSelectedGroup = 0

			if (CyInterface().getLengthSelectionList() > 1):
				screen.setText("SelectedUnitLabel", "Background", localText.getText("TXT_KEY_UNIT_STACK", (CyInterface().getLengthSelectionList(), )), CvUtil.FONT_LEFT_JUSTIFY, xResolution - LOWER_RIGHT_CORNER_BACKGROUND_WIDTH, yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT , -0.1, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_UNIT_NAME, -1, -1 )
				screen.hide("UnitHealthBar")

				iRow += 1

				if ((pSelectedGroup == 0) or (pSelectedGroup.getLengthMissionQueue() <= 1)):
					if (pHeadSelectedUnit):
						for i in range(gc.getNumUnitInfos()):
							iCount = CyInterface().countEntities(i)

							if (iCount > 0):
								szRightBuffer = u""
								szLeftBuffer = gc.getUnitInfo(i).getDescription()

								if (iCount > 1):
									szRightBuffer = u"(" + str(iCount) + u")"

								szBuffer = szLeftBuffer + u"  " + szRightBuffer
								iRow = screen.appendTableRow("SelectedUnitText")
								screen.show("SelectedUnitText")
								screen.show("SelectedUnitPanel")

			else:
				if (pHeadSelectedUnit.getHotKeyNumber() == -1):
					szBuffer = localText.getText("INTERFACE_PANE_UNIT_NAME", (pHeadSelectedUnit.getName(), ))
				else:
					szBuffer = localText.getText("INTERFACE_PANE_UNIT_NAME_HOT_KEY", (pHeadSelectedUnit.getHotKeyNumber(), pHeadSelectedUnit.getName()))
				szBuffer = "<font=2b>" + szBuffer + "</font>"

				iRow = screen.appendTableRow("SelectedUnitName")

				screen.setTableRowHeight("SelectedUnitText", iRow, iHeight)
				screen.setTableRowHeight("SelectedUnitName", iRow, iHeight)

				screen.setTableText("SelectedUnitName", 0, iRow, szBuffer, "", WidgetTypes.WIDGET_UNIT_NAME, -1, -1, CvUtil.FONT_LEFT_JUSTIFY )
				screen.show("SelectedUnitName")
				screen.show("SelectedUnitText")

				if (pHeadSelectedUnit.getProfession() != -1):
					szBuffer = localText.getText("INTERFACE_PANE_UNIT_NAME", (gc.getProfessionInfo(pHeadSelectedUnit.getProfession()).getDescription(), ))
					szBuffer = "<font=2b>" + szBuffer + "</font>"

					iRow = screen.appendTableRow("SelectedUnitText")
					screen.setTableText("SelectedUnitText", 0, iRow, szBuffer, "", WidgetTypes.WIDGET_UNIT_NAME, -1, -1, CvUtil.FONT_LEFT_JUSTIFY )
					screen.show("SelectedUnitText")

				if ((pSelectedGroup == 0) or (pSelectedGroup.getLengthMissionQueue() <= 1)):
					screen.show("SelectedUnitText")
					screen.show("SelectedUnitPanel")

					szBuffer, szLeftBuffer, szRightBuffer = u"", u"", u""

					if (pHeadSelectedUnit.canFight()):
						szLeftBuffer = localText.getText("INTERFACE_PANE_STRENGTH", ())
						if (pHeadSelectedUnit.isFighting()):
							szRightBuffer = u"?/%d%c" %(pHeadSelectedUnit.baseCombatStr(), CyGame().getSymbolID(FontSymbols.STRENGTH_CHAR))
						elif (pHeadSelectedUnit.isHurt()):
							szRightBuffer = u"%.1f/%d%c" %(((float(pHeadSelectedUnit.baseCombatStr() * pHeadSelectedUnit.currHitPoints())) / (float(pHeadSelectedUnit.maxHitPoints()))), pHeadSelectedUnit.baseCombatStr(), CyGame().getSymbolID(FontSymbols.STRENGTH_CHAR))
						else:
							szRightBuffer = u"%d%c" %(pHeadSelectedUnit.baseCombatStr(), CyGame().getSymbolID(FontSymbols.STRENGTH_CHAR))

					if pHeadSelectedUnit.baseCombatStr() > 0:
						szBuffer = szLeftBuffer + szRightBuffer
						screen.setLabelAt("StrengthText", "UnitHealthBar", szBuffer, CvUtil.FONT_CENTER_JUSTIFY, UNIT_HEALTH_BAR_WIDTH / 2, STACK_BAR_HEIGHT / 2, -1.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1 )
					else:
						screen.hide("UnitHealthBar")

					szLeftBuffer = u""
					szRightBuffer = u""

					if ((pHeadSelectedUnit.movesLeft() % gc.getMOVE_DENOMINATOR()) > 0 ):
						iDenom = 1
					else:
						iDenom = 0
					iCurrMoves = ((pHeadSelectedUnit.movesLeft() / gc.getMOVE_DENOMINATOR()) + iDenom )
					szLeftBuffer = localText.getText("INTERFACE_PANE_MOVEMENT", ())
					if (pHeadSelectedUnit.baseMoves() == iCurrMoves):
						szRightBuffer = u"%d%c" %(pHeadSelectedUnit.baseMoves(), CyGame().getSymbolID(FontSymbols.MOVES_CHAR) )
					else:
						szRightBuffer = u"%d/%d%c" %(iCurrMoves, pHeadSelectedUnit.baseMoves(), CyGame().getSymbolID(FontSymbols.MOVES_CHAR) )

					iRow = screen.appendTableRow("SelectedUnitText")
					screen.setTableText("SelectedUnitText", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, -1, -1, CvUtil.FONT_LEFT_JUSTIFY )
					screen.setTableText("SelectedUnitText", 1, iRow, szRightBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, -1, -1, CvUtil.FONT_RIGHT_JUSTIFY )
					screen.show("SelectedUnitText")
					screen.show("SelectedUnitPanel")

					szLeftBuffer = ""
					iMaxWidthPromotions = LOWER_RIGHT_CORNER_BACKGROUND_WIDTH * 105 / 100 - self.SELECTION_PALEL_LEFT_COLUMN_WIDTH
					iCurrentWidthPromotions = 0
					for i in range(gc.getNumPromotionInfos()):
						if (pHeadSelectedUnit.isHasPromotion(i) and not gc.getPromotionInfo(i).isGraphicalOnly()):
							if iCurrentWidthPromotions + 18 > iMaxWidthPromotions:
								iRow = screen.appendTableRow("SelectedUnitText")
								screen.setTableText("SelectedUnitText", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_UNIT_PROMOTION, pHeadSelectedUnit.getOwner(), pHeadSelectedUnit.getID(), CvUtil.FONT_LEFT_JUSTIFY )
								iCurrentWidthPromotions = 0
								szLeftBuffer = ""
							iCurrentWidthPromotions += 18
							szLeftBuffer += "<img=%s size=16></img>" % (gc.getPromotionInfo(i).getButton(), )

					if len(szLeftBuffer) > 0:
						iRow = screen.appendTableRow("SelectedUnitText")
						screen.setTableText("SelectedUnitText", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_UNIT_PROMOTION, pHeadSelectedUnit.getOwner(), pHeadSelectedUnit.getID(), CvUtil.FONT_LEFT_JUSTIFY )

			if (pSelectedGroup):
				iNodeCount = pSelectedGroup.getLengthMissionQueue()
				if (iNodeCount > 1):
					for i in range( iNodeCount ):
						szLeftBuffer = u""
						szRightBuffer = u""

						if (gc.getMissionInfo(pSelectedGroup.getMissionType(i)).isBuild()):
							if (i == 0):
								szLeftBuffer = gc.getBuildInfo(pSelectedGroup.getMissionData1(i)).getDescription()
								szRightBuffer = localText.getText("INTERFACE_CITY_TURNS", (pSelectedGroup.plot().getBuildTurnsLeft(pSelectedGroup.getMissionData1(i), 0, 0), ))
							else:
								szLeftBuffer = u"%s..." %(gc.getBuildInfo(pSelectedGroup.getMissionData1(i)).getDescription())
						else:
							szLeftBuffer = u"%s..." %(gc.getMissionInfo(pSelectedGroup.getMissionType(i)).getDescription())

						szBuffer = szLeftBuffer + "  " + szRightBuffer
						screen.appendTableRow("SelectedUnitText")
						screen.setTableText("SelectedUnitText", 0, iRow, szLeftBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_LEFT_JUSTIFY )
						screen.setTableText("SelectedUnitText", 1, iRow, szRightBuffer, "", WidgetTypes.WIDGET_HELP_SELECTED, i, -1, CvUtil.FONT_RIGHT_JUSTIFY )
						screen.show("SelectedUnitText")
						screen.show("SelectedUnitPanel")
						iRow += 1

	# Will update the scores
	def updateScoreStrings( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		screen.hide("ScoreBackground")

		for i in range( gc.getMAX_PLAYERS() ):
			szName = "ScoreText" + str(i)
			screen.hide( szName )

		self.SCORE_BACKGROUND_SIDE_MARGIN = 21
		self.SCORE_BACKGROUND_BOTTOM_MARGIN_LARGE = 18
		self.SCORE_BACKGROUND_BOTTOM_MARGIN_SMALL = -100
		self.SCORE_TEXT_BOTTOM_MARGIN_LARGE = 38
		self.SCORE_TEXT_BOTTOM_MARGIN_SMALL = -80

		pHeadSelectedCity = CyInterface().getHeadSelectedCity()

		if ((CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_MINIMAP_ONLY)):
			if (CyInterface().isScoresVisible() and not CyInterface().isCityScreenUp() and not CyEngine().isGlobeviewUp() ):

				iCount = 8
				iBtnHeight = 22
				iWidth = int((25 * xResolution) / 100)
				yCoord = yResolution - SADDLE_HEIGHT * 14/16 - self.SCORE_TEXT_BOTTOM_MARGIN_SMALL

				# Scrollable Scoreboard
				if (not pHeadSelectedCity):
					screen.addTableControlGFC("ScoreBackground", 1, xResolution - self.SCORE_BACKGROUND_SIDE_MARGIN/2 - iWidth, yCoord - (iBtnHeight * (iCount - 1)), iWidth, (iBtnHeight * (iCount - 1)), False, False, 0, 0, TableStyles.TABLE_STYLE_STANDARD)
					screen.enableSelect("ScoreBackground", False)
					screen.setTableColumnHeader("ScoreBackground", 0, "", iWidth - 10)

				i = 0
				while (i < gc.getMAX_CIV_TEAMS()):
					eTeam = gc.getGame().getRankTeam(i)
					if (gc.getTeam(gc.getGame().getActiveTeam()).isHasMet(eTeam) or gc.getTeam(eTeam).isHuman() or gc.getGame().isDebugMode()):
						#j = gc.getMAX_CIV_PLAYERS() - 1
						#while (j > -1):
						j = 0
						while (j < gc.getMAX_CIV_PLAYERS()):
							ePlayer = gc.getGame().getRankPlayer(j)
							if (gc.getPlayer(ePlayer).isAlive()):
								# < JAnimals Mod Start 1/1 > AND # R&R, ray, Church
								if (gc.getGame().isBarbarianPlayer(ePlayer) or gc.getGame().isChurchPlayer(ePlayer)):
									#j = j - 1
									j = j + 1
									continue
								# < JAnimals Mod End 1/1 >
								if (gc.getPlayer(ePlayer).getTeam() == eTeam):
									szBuffer = u"<font=2>"

									if (gc.getGame().isGameMultiPlayer()):
										if (not (gc.getPlayer(ePlayer).isTurnActive())):
											szBuffer = szBuffer + "*"

									if gc.getGame().getPlayerScore(ePlayer) > 0:
										szBuffer += u"%d: " % gc.getGame().getPlayerScore(ePlayer)

									if (gc.getTeam(eTeam).isParentOf(gc.getGame().getActiveTeam())):
											szTempBuffer = u"%c" %(CyGame().getSymbolID(FontSymbols.ANCHOR_EUROPE_CHAR))
											szBuffer = szBuffer +  szTempBuffer  + " "

									if (not CyInterface().isFlashingPlayer(ePlayer) or CyInterface().shouldFlash(ePlayer)):
										if (ePlayer == gc.getGame().getActivePlayer()):
											szTempBuffer = u"[<color=%d,%d,%d,%d>%s</color>]" %(gc.getPlayer(ePlayer).getPlayerTextColorR(), gc.getPlayer(ePlayer).getPlayerTextColorG(), gc.getPlayer(ePlayer).getPlayerTextColorB(), gc.getPlayer(ePlayer).getPlayerTextColorA(), gc.getPlayer(ePlayer).getName())
										else:
											szTempBuffer = u"<color=%d,%d,%d,%d>%s</color>" %(gc.getPlayer(ePlayer).getPlayerTextColorR(), gc.getPlayer(ePlayer).getPlayerTextColorG(), gc.getPlayer(ePlayer).getPlayerTextColorB(), gc.getPlayer(ePlayer).getPlayerTextColorA(), gc.getPlayer(ePlayer).getName())
									else:
										szTempBuffer = u"%s" %(gc.getPlayer(ePlayer).getName())
									szBuffer = szBuffer + szTempBuffer

									if (gc.getTeam(eTeam).isAlive()):
										if ( not (gc.getTeam(gc.getGame().getActiveTeam()).isHasMet(eTeam)) ):
											szBuffer = szBuffer + (" ?")
										if (gc.getTeam(eTeam).isAtWar(gc.getGame().getActiveTeam())):
											szBuffer = szBuffer + "("  + localText.getColorText("TXT_KEY_WAR", (), ColorTypes.COLOR_RED).upper() + ")"
										if (not gc.getPlayer(ePlayer).isHuman() and ePlayer != gc.getGame().getActivePlayer()):
											iAtt = gc.getPlayer(ePlayer).AI_getAttitude(gc.getGame().getActivePlayer())
											cAtt = unichr(CyGame().getSymbolID(FontSymbols.ATTITUDE_FURIOUS_CHAR) + iAtt)
											szBuffer += " " +cAtt #+ " (" +u"%d" %iGold  + localText.getText("[ICON_GOLD]", ()) + ")"
										else:
											szBuffer += "    "
										if (gc.getTeam(eTeam).isOpenBorders(gc.getGame().getActiveTeam())):
											szTempBuffer = u"%c" %(CyGame().getSymbolID(FontSymbols.OPEN_BORDERS_CHAR))
											szBuffer = szBuffer + szTempBuffer
										if (gc.getTeam(eTeam).isDefensivePact(gc.getGame().getActiveTeam())):
											szTempBuffer = u"%c" %(CyGame().getSymbolID(FontSymbols.DEFENSIVE_PACT_CHAR))
											szBuffer = szBuffer + szTempBuffer
										# Alignement
										elif (not gc.getTeam(eTeam).isOpenBorders(gc.getGame().getActiveTeam())):
											szBuffer = szBuffer + "    "
										if (not gc.getPlayer(ePlayer).isHuman() and ePlayer != gc.getGame().getActivePlayer() and not gc.getPlayer(ePlayer).isEurope() and (not gc.getPlayer(ePlayer).isNative() or gc.getGame().isOption(GameOptionTypes.GAMEOPTION_NO_MORE_VARIABLES_HIDDEN))):
											iGold = gc.getPlayer(ePlayer).getGold()
											# Alignement issues
											if iGold<10:
												szBuffer += "        (" +u"%d" %iGold  + localText.getText("[ICON_GOLD]", ()) + ")"
											elif iGold<100:
												szBuffer += "     (" +u"%d" %iGold  + localText.getText("[ICON_GOLD]", ()) + ")"
											elif iGold<1000:
												szBuffer += "   (" +u"%d" %iGold  + localText.getText("[ICON_GOLD]", ()) + ")"
											else:
												szBuffer += " (" +u"%d" %iGold  + localText.getText("[ICON_GOLD]", ()) + ")"
										else:
											szBuffer += "               "
									if (CyGame().isNetworkMultiPlayer()):
										szBuffer = szBuffer + CyGameTextMgr().getNetStats(ePlayer)

									if (gc.getPlayer(ePlayer).isHuman() and CyInterface().isOOSVisible()):
										szTempBuffer = u" <color=252,145,105>* %s *</color>" %(CyGameTextMgr().getOOSSeeds(ePlayer))
										szBuffer = szBuffer + szTempBuffer

									szBuffer = szBuffer + "</font>"

									if ( CyInterface().determineWidth( szBuffer ) > iWidth ):
										iWidth = CyInterface().determineWidth( szBuffer )

									szName = "ScoreText" + str(ePlayer)
									if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW or CyInterface().isInAdvancedStart() or pHeadSelectedCity != None):
										yCoord = yResolution - SADDLE_HEIGHT * 38 / 100 - 20
									else:
										yCoord = yResolution - SADDLE_HEIGHT - self.SCORE_TEXT_BOTTOM_MARGIN_SMALL

									if not pHeadSelectedCity:
										iRow = screen.appendTableRow("ScoreBackground")
										screen.setTableText("ScoreBackground", 0, iRow, szBuffer, "", WidgetTypes.WIDGET_CONTACT_CIV, ePlayer, -1, CvUtil.FONT_RIGHT_JUSTIFY)

									CyInterface().checkFlashReset(ePlayer)

									iCount += 1
							#j = j - 1
							j = j + 1
					#i = i - 1
					i = i + 1

				if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW or CyInterface().isInAdvancedStart() or pHeadSelectedCity != None):
					yCoord = yResolution - SADDLE_HEIGHT * 38 / 100
				else:
					yCoord = yResolution - SADDLE_HEIGHT - self.SCORE_BACKGROUND_BOTTOM_MARGIN_SMALL

				if not pHeadSelectedCity:
					screen.show("ScoreBackground")

	# Will update the help Strings
	def updateHelpStrings( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_HIDE_ALL ):
			screen.setHelpTextString("")
			if self.bHoverTip:
				self.hideCursorTooltip(screen)
		elif self.bHoverTip:
			self.sendHideGameHelp()
			szHelp = CyInterface().getHelpString()
			self.showCursorTooltip(screen, szHelp)
			if CyInterface().isCityScreenUp():
				screen.setHelpTextString( szHelp )
			else:
				screen.setHelpTextString( u"" )
		else:
			screen.setHelpTextString( CyInterface().getHelpString() )

		return 0

	# Will set the promotion button position
	def setPromotionButtonPosition( self, szName, iPromotionCount ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		yResolution = screen.getYResolution()

		if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW ):
			screen.moveItem( szName, 266 - (24 * (iPromotionCount / 6)), yResolution - 144 + (24 * (iPromotionCount % 6)), -0.3 )

	# Will set the selection button position
	def setScoreTextPosition( self, szButtonID, iWhichLine ):

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		yResolution = screen.getYResolution()
		if ( CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_SHOW ):
			yCoord = yResolution - 180
		else:
			yCoord = yResolution - 88
		screen.moveItem( szButtonID, 996, yCoord - (iWhichLine * 18), -0.3 )

	# Will build the globeview UI
	def updateGlobeviewButtons( self ):
		kInterface = CyInterface()
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		kEngine = CyEngine()
		kGLM = CyGlobeLayerManager()
		iCurrentLayerID = kGLM.getCurrentLayerID()

		# Positioning things based on the visibility of the globe
		#screen.setHelpTextArea( HELPTEXT_AREA_MAX_WIDTH, FontTypes.SMALL_FONT, HELTTEXT_AREA_X_MARGIN, yResolution - (MINI_MAP_RADIUS - 80), -0.1, False, "", True, False, CvUtil.FONT_LEFT_JUSTIFY, HELPTEXT_AREA_MIN_WIDTH)
		# Set base Y position for the LayerOptions, if we find them
		if CyInterface().getShowInterface() == InterfaceVisibility.INTERFACE_HIDE:
			iY = yResolution - iGlobeLayerOptionsY_Minimal
		else:
			iY = yResolution - LOWER_RIGHT_CORNER_BACKGROUND_HEIGHT

		# Hide the layer options ... all of them
		for i in range (20):
			szName = "GlobeLayerOption" + str(i)
			screen.hide(szName)

		# Setup the GlobeLayer panel
		if kEngine.isGlobeviewUp() and CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_HIDE_ALL:
			# set up panel
			if iCurrentLayerID != -1 and kGLM.getLayer(iCurrentLayerID).getNumOptions() != 0:
				bHasOptions = True
			else:
				bHasOptions = False
				screen.hide("ScoreBackground")

			# set up toggle button
			screen.overlayButtonGFC("GlobeToggle", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())

			# Set GlobeLayer indicators correctly
			for i in range(kGLM.getNumLayers()):
				szButtonID = "GlobeLayer" + str(i)
				if (iCurrentLayerID == i):
					screen.overlayButtonGFC(szButtonID, ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
				else:
					screen.overlayButtonGFC(szButtonID, None)

			# Set up options pane
			if bHasOptions:
				kLayer = kGLM.getLayer(iCurrentLayerID)

				iCurY = iY
				iNumOptions = kLayer.getNumOptions()
				iCurOption = kLayer.getCurrentOption()
				iMaxTextWidth = -1
				for iTmp in range(iNumOptions):
					iOption = iTmp
					szName = "GlobeLayerOption" + str(iOption)
					szCaption = kLayer.getOptionName(iOption)
					if(iOption == iCurOption):
						szBuffer = "  <color=76,230,153>%s</color>  " % (szCaption)
					else:
						szBuffer = "  %s  " % (szCaption)
					iTextWidth = CyInterface().determineWidth( szBuffer )

					screen.setText( szName, "Background", szBuffer, CvUtil.FONT_LEFT_JUSTIFY, xResolution - 9 - iTextWidth, iCurY-iGlobeLayerOptionHeight - 10, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GLOBELAYER_OPTION, iOption, -1 )
					screen.show( szName )

					iCurY -= iGlobeLayerOptionHeight

					if iTextWidth > iMaxTextWidth:
						iMaxTextWidth = iTextWidth

				#make extra space
				iCurY -= iGlobeLayerOptionHeight;
				iPanelWidth = iMaxTextWidth + 32
				iPanelHeight = iY - iCurY
				iPanelX = xResolution - 14 - iPanelWidth
				iPanelY = iCurY
#				screen.setPanelSize("ScoreBackground", iPanelX, iPanelY, iPanelWidth, iPanelHeight )
#				screen.show("ScoreBackground")

		else:
			if iCurrentLayerID != -1:
				kLayer = kGLM.getLayer(iCurrentLayerID)
				if kLayer.getName() == "RESOURCES":
					screen.overlayButtonGFC("ResourceIcons", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
				else:
					screen.overlayButtonGFC("ResourceIcons", None)

				if kLayer.getName() == "UNITS":
					screen.overlayButtonGFC("UnitIcons", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
				else:
					screen.overlayButtonGFC("UnitIcons", None)
			else:
				screen.overlayButtonGFC("ResourceIcons", None)
				screen.overlayButtonGFC("UnitIcons", None)

			if CyUserProfile().getGrid():
				screen.overlayButtonGFC("Grid", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			else:
				screen.overlayButtonGFC("Grid", None)
			if CyUserProfile().getMap():
				screen.overlayButtonGFC("BareMap", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			else:
				screen.overlayButtonGFC("BareMap", None)
			if CyUserProfile().getYields():
				screen.overlayButtonGFC("Yields", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			else:
				screen.overlayButtonGFC("Yields", None)
			if CyUserProfile().getScores():
				screen.overlayButtonGFC("ScoresVisible", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			else:
				screen.overlayButtonGFC("ScoresVisible", None)

			screen.hide("InterfaceGlobeLayerPanel")
			screen.overlayButtonGFC("GlobeToggle", None)

	# Update minimap buttons
	def setMinimapButtonVisibility( self, bVisible ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		kInterface = CyInterface()
		kGLM = CyGlobeLayerManager()
		xResolution = screen.getXResolution()
		yResolution = screen.getYResolution()

		if (CyInterface().isCityScreenUp() or (CyInterface().getHeadSelectedCity() != None and not CyEngine().isGlobeviewUp())):
			bVisible = False

		kMainButtons = ["UnitIcons", "Grid", "BareMap", "Yields", "ScoresVisible", "ResourceIcons"]
		kGlobeButtons = []
		for i in range(kGLM.getNumLayers()):
			szButtonID = "GlobeLayer" + str(i)
			kGlobeButtons.append(szButtonID)

		if bVisible:
			if CyEngine().isGlobeviewUp():
				kHide = kMainButtons
				kShow = kGlobeButtons
			else:
				kHide = kGlobeButtons
				kShow = kMainButtons
			screen.show("GlobeToggle")

		else:
			kHide = kMainButtons + kGlobeButtons
			kShow = []
			screen.hide("GlobeToggle")

		for szButton in kHide:
			screen.hide(szButton)

		if len(kShow) > 0:
			for szButton in kShow:
				screen.show(szButton)

	def toggleTerritorialInfluence(self):

		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		self.bTerritorialInfluenceMode = not self.bTerritorialInfluenceMode

		if self.bTerritorialInfluenceMode:
			self.bTerritorialInfluenceOldNoUnitCycling = CyUserProfile().getPlayerOption(PlayerOptionTypes.PLAYEROPTION_NO_UNIT_CYCLING)

			if not self.bTerritorialInfluenceOldNoUnitCycling:
				CyMessageControl().sendPlayerOption(PlayerOptionTypes.PLAYEROPTION_NO_UNIT_CYCLING, True)

			screen.overlayButtonGFC("TerritorialInfluenceButton", ArtFileMgr.getInterfaceArtInfo("INTERFACE_HIGHLIGHTED_BUTTON").getPath())
			self.refreshTerritorialInfluence()
		else:
			if not self.bTerritorialInfluenceOldNoUnitCycling:
				CyMessageControl().sendPlayerOption(PlayerOptionTypes.PLAYEROPTION_NO_UNIT_CYCLING, False)

			screen.overlayButtonGFC("TerritorialInfluenceButton", None)
			CyEngine().clearAreaBorderPlots(AreaBorderLayers.AREA_BORDER_LAYER_WORLD_BUILDER)
			CyEngine().clearAreaBorderPlots(AreaBorderLayers.AREA_BORDER_LAYER_REVEALED_PLOTS)

	# Will handle the input for this screen...
	def handleInput ( self, inputClass ):

		global BUILDING_MANAGMENT_PANEL_UP
		global AUTOMATION_MANAGMENT_PANEL_UP
		global MAP_MANAGMENT_PANEL_UP
		global SHOW_ALL_YIELDS
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )

		if self.handleWtpHudInput(inputClass):
			return 1

		if (inputClass.getNotifyCode() == NotifyCode.NOTIFY_CLICKED):

			# Menfolk: the views of the city screen, and the places for the colonist the player is placing
			if (inputClass.getButtonType() == WidgetTypes.WIDGET_CITY_VIEW):
				if inputClass.getData1() >= SHIP_ORDER_FIRST:
					pass # (an order of a ship, see CvUnit::sendCityOrder)
				elif inputClass.getData1() == VIEW_STOP_PLACING:
					self.stopPlacing()
				elif inputClass.getData1() == VIEW_SHIPS and self.iRightBox == VIEW_SHIPS:
					self.setCityView(VIEW_LAND) # a second click closes it
				else:
					self.setCityView(inputClass.getData1())

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == NOTICE_LINE):
				gc.getGame().dismissNotice(inputClass.getData2())
				self.updateNotices()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == NOTICE_PLACE):
				gc.getGame().lookAtNotice(inputClass.getData2())

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == NOTICE_ALL):
				gc.getGame().dismissNotice(-1)
				self.updateNotices()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == SOLDIER_PAY):
				CyMessageControl().sendPlayerAction(gc.getGame().getActivePlayer(), PlayerActionTypes.PLAYER_ACTION_PAY_SOLDIERS, -1, -1, -1)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == CROWN_DEBT):
				CyMessageControl().sendPlayerAction(gc.getGame().getActivePlayer(), PlayerActionTypes.PLAYER_ACTION_PAY_CROWN, -1, -1, -1)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == PLOT_ICONS_TOGGLE):
				self.bPlotIcons = not self.bPlotIcons
				self.updateCitizenButtons()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == SHIP_NEXT):
				self.iShownShip = self.iNextShip
				self.updateCitizenButtons()

			elif (inputClass.getFunctionName().startswith("CityPlaceLit")):
				if inputClass.getButtonType() in (WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_PLOT, WidgetTypes.WIDGET_CITY_PLOT_INFO):
					self.placeHeldUnit(inputClass.getData1(), -1)
				elif inputClass.getButtonType() == WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING:
					self.placeHeldUnit(-1, inputClass.getData1())

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == BUILDING_MANAGMENT_TOGGLE):
				if self.iRightBox == VIEW_BUILD:
					self.setCityView(VIEW_LAND) # a second click closes it
				else:
					self.setCityView(VIEW_BUILD)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == AUTOMATION_MANAGMENT_TOGGLE):
				iOrders = VIEW_ORDERS
				if self.iCityView == VIEW_ORDERS and AUTOMATION_MANAGMENT_PANEL_UP:
					iOrders = VIEW_BUILDINGS # a second click closes it
				AUTOMATION_MANAGMENT_PANEL_UP = True
				BUILDING_MANAGMENT_PANEL_UP, MAP_MANAGMENT_PANEL_UP = False, False
				self.setCityView(iOrders)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == MAP_MANAGMENT_TOGGLE):
				iOrders = VIEW_ORDERS
				if self.iCityView == VIEW_ORDERS and MAP_MANAGMENT_PANEL_UP:
					iOrders = VIEW_BUILDINGS # a second click closes it
				MAP_MANAGMENT_PANEL_UP = True
				AUTOMATION_MANAGMENT_PANEL_UP, BUILDING_MANAGMENT_PANEL_UP = False, False
				self.setCityView(iOrders)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_DOMESTIC_MARKET and inputClass.getData1() < 0): # (a good in the list: see the DLL)
				self.bMarket = not self.bMarket
				self.redrawCityView()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_CLOSE_SCREEN):
				CyInterface().clearSelectedCities()

			elif CvGoodsSort.isSortButton(inputClass):
				CvGoodsSort.clickSortButton(inputClass)
				self.updateResourceTable()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_HELP_SHOW_OR_HIDE_YIELDS):
				SHOW_ALL_YIELDS = not SHOW_ALL_YIELDS
				self.updateResourceTable()
				self.updateCitizenButtons() # (the goods at the buildings)

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == ACHIEVE_ADVISOR_SCREEN_MI):
				CvScreensInterface.showAchieveAdvisorScreen()

			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == self.BUTTON_TERRITORIAL_INFLUENCE):
				self.toggleTerritorialInfluence()


			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == self.BUTTON_AUTO_ASSIGN_TARGET):
				self.toggleAutoAssignTarget()



			# WTP: a click on a building of the city screen opens the panel to upgrade it; the buttons of the panel start the construction
			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING and inputClass.getFunctionName().startswith("CityBuildingGraphic")):
				self.showBuildingUpgradePanel(inputClass.getData1(), inputClass.getMouseX(), inputClass.getMouseY())
			# WTP: a left click on the production bar of a building does the same as a click on the building (the button over the bar, see the creation of the building buttons)
			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING and inputClass.getFunctionName().startswith("WtpBarClick")):
				if not (inputClass.getFlags() & MouseFlags.MOUSE_RBUTTONUP):
					self.showBuildingUpgradePanel(inputClass.getData1(), inputClass.getMouseX(), inputClass.getMouseY())
			# (in case the icon or the text of the bar do deliver clicks too: the same)
			elif (not (inputClass.getFlags() & MouseFlags.MOUSE_RBUTTONUP) and self.getProductionBarSpecial(inputClass.getFunctionName()) >= 0):
				self.showBuildingUpgradePanel(self.getProductionBarSpecial(inputClass.getFunctionName()), inputClass.getMouseX(), inputClass.getMouseY())
			# (after an order the panel stays open and shows it, so that it can be bought there; when bought it closes)
			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_HURRY and inputClass.getFunctionName().startswith("WtpUpg")):
				self.hideBuildingUpgradePanel()
			elif (inputClass.getButtonType() == WidgetTypes.WIDGET_GENERAL and inputClass.getData1() == self.BUTTON_BUILDING_UPGRADE_CLOSE):
				self.hideBuildingUpgradePanel()
		return 0

	# WTP: panel of the city screen to upgrade a building (click on the building): the buildings of the same slot that can be
	# constructed now, with the hammers; the buttons are the construction buttons of the game (tooltip of the building, a click
	# puts the building to the top of the construction list, with the shift key to its end)
	def hideBuildingUpgradePanel(self):
		try:
			screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
			for szName in self.aszUpgradeWidgets:
				screen.hide(szName)
				screen.deleteWidget(szName)
			self.aszUpgradeWidgets = []
			self.iUpgradeCity = -1
		except:
			self.aszUpgradeWidgets = []
			self.iUpgradeCity = -1

	# the building slot of an element of the production bar (-1: it is none)
	def getProductionBarSpecial(self, szName):
		try:
			if szName.startswith("ProductionBox"):
				return int(szName[len("ProductionBox"):])
			return self.dBarSpecial.get(szName, -1)
		except:
			return -1

	# Menfolk: what the panel shows of the queue; if it changes the panel is drawn again
	def getUpgradeKey(self, pCity):
		return (repr(self.getQueueRows(pCity)), self.getHurryText(pCity), pCity.canHurry(HurryTypes.HURRY_GOLD, False))

	def showBuildingUpgradePanel(self, iSpecial, iMouseX, iMouseY, tPlace = None):
		try:
			self.hideBuildingUpgradePanel()
			pCity = CyInterface().getHeadSelectedCity()
			if pCity is None or iSpecial < 0:
				return
			if pCity.getOwner() != gc.getGame().getActivePlayer():
				return
			eCivilization = gc.getPlayer(pCity.getOwner()).getCivilizationType()
			aiCandidates = []
			iCurrent = -1
			for iBuildingClass in range(gc.getNumBuildingClassInfos()):
				iBuilding = gc.getCivilizationInfo(eCivilization).getCivilizationBuildings(iBuildingClass)
				if iBuilding < 0 or gc.getBuildingInfo(iBuilding).getSpecialBuildingType() != iSpecial:
					continue
				if pCity.isHasBuilding(iBuilding):
					iCurrent = iBuilding
				elif pCity.canConstruct(iBuilding, False, False, False):
					# the same test as the construction list on the right side
					aiCandidates.append((iBuildingClass, iBuilding))
			# Menfolk: those in the queue already are shown with their turns
			dQueued = {}
			for i in range(CyInterface().getNumOrdersQueued()):
				if CyInterface().getOrderNodeType(i) == OrderTypes.ORDER_CONSTRUCT:
					iBuilding = CyInterface().getOrderNodeData1(i)
					if gc.getBuildingInfo(iBuilding).getSpecialBuildingType() == iSpecial and not dQueued.has_key(iBuilding):
						dQueued[iBuilding] = self.getTurnsText(pCity.getBuildingProductionTurnsLeft(iBuilding, i))
						tCandidate = (gc.getBuildingInfo(iBuilding).getBuildingClassType(), iBuilding)
						if tCandidate not in aiCandidates:
							aiCandidates.append(tCandidate)
			if iCurrent < 0 or (len(aiCandidates) == 0 and tPlace is None):
				return
			bHurry = CyInterface().getNumOrdersQueued() > 0

			screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
			xRes = screen.getXResolution()
			yRes = screen.getYResolution()
			iRow = max(30, int(yRes * 0.028))
			iIcon = iRow - 4
			iPad = max(8, iRow / 3)
			iWidth = max(340, int(xRes * 0.17))
			iHeaderHeight = iRow
			iHeight = iPad * 2 + iHeaderHeight + (len(aiCandidates) + 1 + bHurry) * iRow
			# anchored at the cursor: left of it, on the right side if there is not enough room on the left
			iCursorX = gc.getGame().getCursorClientX()
			iCursorY = gc.getGame().getCursorClientY()
			if iCursorX < 0 or iCursorY < 0:
				iCursorX = iMouseX
				iCursorY = iMouseY
			iCursorX = min(max(0, iCursorX), xRes)
			iCursorY = min(max(0, iCursorY), yRes)
			iGap = 8
			if iCursorX - iGap - iWidth >= 0:
				iX = iCursorX - iGap - iWidth
			else:
				iX = min(iCursorX + iGap, xRes - iWidth - 4)
			iY = min(max(0, iCursorY - iPad), yRes - iHeight - 4)
			if tPlace is not None: # (drawn again: it stays where it is)
				iX, iY = tPlace
				iY = min(iY, yRes - iHeight - 4)
			self.iUpgradeCity = pCity.getID()
			self.tUpgrade = (iSpecial, iX, iY, self.getUpgradeKey(pCity))

			# a denser background (the panel style is semi-transparent)
			for iLayer in range(3):
				szPanel = "WtpUpgBack%d" % iLayer
				screen.addPanel(szPanel, u"", u"", True, False, iX, iY, iWidth, iHeight, PanelStyles.PANEL_STYLE_HUD_HELP, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.show(szPanel)
				screen.moveToFront(szPanel)
				self.aszUpgradeWidgets.append(szPanel)

			szHeader = localText.getText("TXT_KEY_WTP_BUILDING_UPGRADE_HEADER", (gc.getBuildingInfo(iCurrent).getTextKey(), pCity.getNameKey()))
			screen.setText("WtpUpgHeader", "Background", self.setFontSize(szHeader, -1), CvUtil.FONT_LEFT_JUSTIFY, iX + iPad, iY + iPad, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.show("WtpUpgHeader")
			screen.moveToFront("WtpUpgHeader")
			self.aszUpgradeWidgets.append("WtpUpgHeader")

			iRowY = iY + iPad + iHeaderHeight
			for i in range(len(aiCandidates)):
				iBuildingClass, iBuilding = aiCandidates[i]
				kBuilding = gc.getBuildingInfo(iBuilding)
				iHammers = pCity.getBuildingYieldProductionNeeded(iBuilding, YieldTypes.YIELD_HAMMERS)
				szText = u"%s (%d%c)" % (kBuilding.getDescription(), iHammers, gc.getYieldInfo(YieldTypes.YIELD_HAMMERS).getChar())
				szIcon = "WtpUpgIcon%d" % i
				szLabel = "WtpUpgText%d" % i
				eWidget = WidgetTypes.WIDGET_CONSTRUCT
				if dQueued.has_key(iBuilding):
					eWidget = WidgetTypes.WIDGET_GENERAL # (ordered already)
					szText = u"<color=150,205,130>" + kBuilding.getDescription() + u"  " + dQueued[iBuilding] + u"</color>"
				screen.setImageButton(szIcon, kBuilding.getButton(), iX + iPad, iRowY, iIcon, iIcon, eWidget, iBuildingClass, pCity.getID())
				screen.setText(szLabel, "Background", self.setFontSize(szText, -1), CvUtil.FONT_LEFT_JUSTIFY, iX + iPad + iIcon + 8, iRowY + iIcon / 4, -0.3, FontTypes.SMALL_FONT, eWidget, iBuildingClass, pCity.getID())
				for szName in (szIcon, szLabel):
					screen.show(szName)
					screen.moveToFront(szName)
					self.aszUpgradeWidgets.append(szName)
				iRowY += iRow

			# Menfolk: buy the current project
			if bHurry:
				szText = localText.getText("TXT_KEY_MISC_HURRY_PROD", (pCity.getProductionNameKey(), )) + u"  " + self.getHurryText(pCity)
				bCan = pCity.canHurry(HurryTypes.HURRY_GOLD, False)
				if not bCan:
					szText = u"<color=140,132,118>" + pCity.getProductionName() + u"  " + self.getHurryText(pCity) + u"</color>"
				screen.setImageButton("WtpUpgHurry", ArtFileMgr.getInterfaceArtInfo("INTERFACE_EUROPE_PURCHASE_UNIT").getPath(), iX + iPad, iRowY, iIcon, iIcon, WidgetTypes.WIDGET_HURRY, HurryTypes.HURRY_GOLD, -1)
				screen.enable("WtpUpgHurry", bCan)
				screen.setText("WtpUpgHurryText", "Background", self.setFontSize(szText, -1), CvUtil.FONT_LEFT_JUSTIFY, iX + iPad + iIcon + 8, iRowY + iIcon / 4, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_HURRY, HurryTypes.HURRY_GOLD, -1)
				for szName in ("WtpUpgHurry", "WtpUpgHurryText"):
					screen.show(szName)
					screen.moveToFront(szName)
					self.aszUpgradeWidgets.append(szName)
				iRowY += iRow

			szClose = localText.getText("TXT_KEY_CITY_BUILD_CLOSE", ())
			screen.setText("WtpUpgClose", "Background", self.setFontSize(szClose, -1), CvUtil.FONT_LEFT_JUSTIFY, iX + iPad + iIcon + 8, iRowY + iIcon / 4, -0.3, FontTypes.SMALL_FONT, WidgetTypes.WIDGET_GENERAL, self.BUTTON_BUILDING_UPGRADE_CLOSE, -1)
			screen.show("WtpUpgClose")
			screen.moveToFront("WtpUpgClose")
			self.aszUpgradeWidgets.append("WtpUpgClose")
		except:
			self.hideBuildingUpgradePanel()
			CvUtil.pyPrint("Building upgrade panel failed: " + str(sys.exc_info()[1]))

	# the building upgrade panel closes with the city screen / when another city is shown
	def updateBuildingUpgradePanel(self):
		if len(self.aszUpgradeWidgets) > 0:
			pUpgradeCity = CyInterface().getHeadSelectedCity()
			if (not CyInterface().isCityScreenUp()) or pUpgradeCity is None or pUpgradeCity.getID() != self.iUpgradeCity:
				self.hideBuildingUpgradePanel()
			elif self.tUpgrade is not None and self.tUpgrade[3] != self.getUpgradeKey(pUpgradeCity):
				iSpecial, iX, iY, tKey = self.tUpgrade
				self.showBuildingUpgradePanel(iSpecial, iX, iY, (iX, iY))

	def updateTerritorialInfluenceEditor(self):

		if not self.bTerritorialInfluenceMode:
			return

		if CyInterface().isCityScreenUp() or CyEngine().isGlobeviewUp():
			return

		pPlot = CyInterface().getMouseOverPlot()

		if pPlot is None or pPlot.isNone():
			return

		self.m_pCurrentTerritorialInfluencePlot = pPlot

		CyEngine().clearAreaBorderPlots(AreaBorderLayers.AREA_BORDER_LAYER_WORLD_BUILDER)
		CyEngine().fillAreaBorderPlotAlt(pPlot.getX(), pPlot.getY(), AreaBorderLayers.AREA_BORDER_LAYER_WORLD_BUILDER, "COLOR_BLUE", 1.0)

		bLeftMouseDown = CyInterface().isLeftMouseDown()
		bRightMouseDown = CyInterface().isRightMouseDown()

		if bLeftMouseDown and not self.bTerritorialInfluenceLeftMouseDown:
			iPlayer = CyGame().getActivePlayer()

			if iPlayer >= 0 and pPlot.canSetNotCulture(iPlayer):
				CyMessageControl().sendModNetMessage(
					750,
					iPlayer,
					pPlot.getX(),
					pPlot.getY(),
					1
				)

				CyEngine().fillAreaBorderPlotAlt(
					pPlot.getX(),
					pPlot.getY(),
					AreaBorderLayers.AREA_BORDER_LAYER_REVEALED_PLOTS,
					"COLOR_BLACK",
					1.0
				)

		elif bRightMouseDown and not self.bTerritorialInfluenceRightMouseDown:
			iPlayer = CyGame().getActivePlayer()

			if iPlayer >= 0:
				CyMessageControl().sendModNetMessage(
					750,
					iPlayer,
					pPlot.getX(),
					pPlot.getY(),
					0
				)

				self.refreshTerritorialInfluence(
					pPlot.getX(),
					pPlot.getY()
				)

		self.bTerritorialInfluenceLeftMouseDown = bLeftMouseDown
		self.bTerritorialInfluenceRightMouseDown = bRightMouseDown

	def refreshTerritorialInfluence(self, iSkipX = -1, iSkipY = -1):

		CyEngine().clearAreaBorderPlots(AreaBorderLayers.AREA_BORDER_LAYER_REVEALED_PLOTS)

		iPlayer = CyGame().getActivePlayer()

		if iPlayer < 0:
			return

		for iX in range(CyMap().getGridWidth()):
			for iY in range(CyMap().getGridHeight()):

				if iX == iSkipX and iY == iSkipY:
					continue

				pPlot = CyMap().plot(iX, iY)

				if not pPlot.isNone():
					if pPlot.isNotCulture(iPlayer):
						CyEngine().fillAreaBorderPlotAlt(
							iX,
							iY,
							AreaBorderLayers.AREA_BORDER_LAYER_REVEALED_PLOTS,
							"COLOR_BLACK",
							1.0
						)

	# Menfolk: values that interfaceScreen() sets. update() and the mouse can come before it (first turn, after loading), so the class
	# has them too (as in Resettled 0.4.2)
	bTerritorialInfluenceMode = False
	bTerritorialInfluenceLeftMouseDown = False
	bTerritorialInfluenceRightMouseDown = False
	bTerritorialInfluenceOldNoUnitCycling = False
	m_pCurrentTerritorialInfluencePlot = None
	aszUpgradeWidgets = ()
	iUpgradeCity = -1
	tUpgrade = None
	TableYields = ()
	aszGoodsHead = ()
	abTownWork = ()
	aiTownOrder = ()
	aiTownTarget = ()
	dBuildList = {}

	# Updates the Screen
	def update( self, fDelta ):
		# (an error here would come back with every frame: it is told once)
		for updateExtra in (self.updateWtpHud, CvBattleSmoke.update):
			try:
				updateExtra()
			except:
				if not self.bExtraFailed:
					self.bExtraFailed = True
					import traceback
					szError = traceback.format_exc()
					CvUtil.pyPrint(szError)
					CyInterface().addImmediateMessage(szError[-600:], "")
		self.updateTerritorialInfluenceEditor()
		self.updateBuildingUpgradePanel()
		self.updateCityView()
		try:
			CvScreensInterface.yieldAmountScreen.update(fDelta) # (the mouse wheel of the amount dialog)
		except:
			pass
		return

	# Adds Mouse Over Help to General Widgets
	# WTP: city screen: the colony takes colonists of the job automation (the screen shows the new state at once, the game state
	# follows with the network message)
	# Menfolk: opens a view of the city screen
	def setCityView( self, iView ):
		self.hideBuildingUpgradePanel()
		if iView in (VIEW_LAND, VIEW_BUILD, VIEW_SHIPS): # in the box on the right, the left side stays as it is
			self.iRightBox = iView
		else:
			self.iCityView = iView
		self.redrawCityView()

	def redrawCityView( self ):
		self.applyCityView()
		CyInterface().setDirty(InterfaceDirtyBits.SelectionButtons_DIRTY_BIT, True)
		CyInterface().setDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT, True)
		CyInterface().setDirty(InterfaceDirtyBits.ResourceTable_DIRTY_BIT, True)

	# Menfolk: something was dropped on the button of a view, or (view -1) a colonist on any other place in the city
	# (called by the DLL while the drop is carried out: so nothing is drawn
	# here, updateCityView does it in the next frame)
	def cityViewDrop( self, iView, iUnitId ):
		self.tDropped = (iView, iUnitId)

	# Menfolk: the colonist the player is placing, None if there is none
	def getHeldUnit( self ):
		if self.iHeldUnit < 0:
			return None
		pCity = CyInterface().getHeadSelectedCity()
		if CyInterface().isCityScreenUp() and pCity and pCity.getID() == self.iHeldCity:
			pUnit = pCity.getPopulationUnitById(self.iHeldUnit)
			if pUnit and not pUnit.isNone():
				return pUnit
			pUnit = gc.getPlayer(pCity.getOwner()).getUnit(self.iHeldUnit)
			if pUnit and not pUnit.isNone() and pUnit.getX() == pCity.getX() and pUnit.getY() == pCity.getY():
				return pUnit
		self.iHeldUnit = -1
		return None

	# Menfolk: has something been loaded or unloaded since the transport square was drawn? (the game itself only draws the goods again)
	def isHoldChanged( self, pCity ):
		if self.iShownShip < 0:
			return False
		pPlayer = gc.getPlayer(pCity.getOwner())
		pShip = pPlayer.getUnit(self.iShownShip)
		if not pShip or pShip.isNone():
			self.iShownShip = -1
			return True
		bChanged = (pShip.getCargo() != self.iShownCargo)
		for iUnit, iAmount in self.tShownHold:
			if not bChanged:
				pUnit = pPlayer.getUnit(iUnit)
				bChanged = (not pUnit or pUnit.isNone() or pUnit.getYieldStored() != iAmount)
		if bChanged: # (once for every change; the drawing sets them again)
			self.iShownCargo = pShip.getCargo()
			self.tShownHold = ()
		return bChanged

	# Menfolk: the frames around the places go away
	def stopPlacing( self ):
		self.iHeldUnit = -1
		self.bPlaced = False
		self.redrawCityView()

	# Menfolk: the colonist goes to the plot or the building slot; the same orders as for a drop on it
	def placeHeldUnit( self, iPlotIndex, iSpecial ):
		pCity = CyInterface().getHeadSelectedCity()
		if self.getHeldUnit() is None or self.isPlaceOfHeldUnit(pCity, iPlotIndex, iSpecial):
			self.stopPlacing()
			return
		if iPlotIndex >= 0:
			CyMessageControl().sendDoTask(pCity.getID(), TaskTypes.TASK_CHANGE_WORKING_PLOT, iPlotIndex, self.iHeldUnit, True, False, False, False)
		elif iSpecial in self.dTown:
			CyMessageControl().sendDoTask(pCity.getID(), TaskTypes.TASK_CHANGE_WORKING_BUILDING, self.dTown[iSpecial], self.iHeldUnit, True, False, False, False)
		self.stopPlacing()

	# Menfolk: does the colonist work there already?
	def isPlaceOfHeldUnit( self, pCity, iPlotIndex, iSpecial ):
		if iPlotIndex >= 0:
			pWorker = pCity.getUnitWorkingPlot(iPlotIndex)
			return not pWorker.isNone() and pWorker.getID() == self.iHeldUnit
		pUnit = pCity.getPopulationUnitById(self.iHeldUnit)
		if not pUnit or pUnit.isNone() or pUnit.getProfession() == ProfessionTypes.NO_PROFESSION:
			return False
		return gc.getProfessionInfo(pUnit.getProfession()).getSpecialBuilding() == iSpecial

	# Menfolk: the colonist gets the most suitable place in this view (the colony's own valuation of the work) and stays selected, so
	# that the player sees the other places and can move the colonist with a click
	def placeAutomatically( self, pCity, iView ):
		self.bPlaced = False
		iBest = pCity.getBestPlacement(self.iHeldUnit, iView == VIEW_LAND)
		if iBest < 0:
			return
		iPlace = iBest / 1000
		if iView == VIEW_LAND:
			if not self.isPlaceOfHeldUnit(pCity, iPlace, -1):
				CyMessageControl().sendDoTask(pCity.getID(), TaskTypes.TASK_CHANGE_WORKING_PLOT, iPlace, self.iHeldUnit, False, False, False, False)
		else:
			if iPlace not in self.dTown:
				return
			if not self.isPlaceOfHeldUnit(pCity, -1, iPlace):
				CyMessageControl().sendDoTask(pCity.getID(), TaskTypes.TASK_CHANGE_WORKING_BUILDING, self.dTown[iPlace], self.iHeldUnit, False, False, False, False)
		CyMessageControl().sendDoTask(pCity.getID(), TaskTypes.TASK_CHANGE_PROFESSION, self.iHeldUnit, iBest % 1000, False, False, False, False)
		self.bPlaced = True

	# Menfolk: every frame: carries out a drop, forgets the colonist when the city is left, and places the buttons of the colony map
	# again when the camera has come to rest somewhere else
	def updateCityView( self ):
		if not CyInterface().isCityScreenUp():
			self.iHeldUnit = -1
			self.tDropped = None
			return
		pCity = CyInterface().getHeadSelectedCity()
		if not pCity:
			return
		if self.tDropped is not None:
			iView, iUnitId = self.tDropped
			self.tDropped = None
			self.iHeldUnit = -1
			self.bPlaced = False
			if iView < 0 or iView == VIEW_SHIPS:
				# dropped on a place, not on the button of a view; and loading a ship does not change the view, only a click on it does
				self.redrawCityView()
				if iView == VIEW_SHIPS:
					self.iRedrawIn = 10 # once more when the goods are on board
			else:
				if iUnitId >= 0 and iView in (VIEW_BUILDINGS, VIEW_LAND):
					self.iHeldUnit = iUnitId
					self.iHeldCity = pCity.getID()
					self.bHeldLand = (iView == VIEW_LAND)
					self.placeAutomatically(pCity, iView)
				self.setCityView(iView)
		elif self.iRedrawIn > 0:
			self.iRedrawIn -= 1
			if self.iRedrawIn == 0:
				self.redrawCityView()
		elif self.iHeldUnit >= 0 and self.getHeldUnit() is None:
			self.redrawCityView()
		elif self.isHoldChanged(pCity):
			self.redrawCityView()
		elif self.tShownCenter is not None and self.tShownCenter != self.getCenterHarvest(pCity):
			self.tShownCenter = None # (once; the drawing sets it again)
			self.redrawCityView()
		tNow = self.getMapPosition(pCity)
		if tNow == self.tMapSeen:
			if tNow != self.tMapDrawn:
				self.tMapDrawn = tNow
				CyInterface().setDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT, True)
			self.checkCityZoom(pCity, tNow)
		self.tMapSeen = tNow
		if self.bLookAgain:
			self.bLookAgain = False
			self.lookAtCity(pCity)

	# Menfolk: if the plots of the city are larger or smaller than the space for them, the camera distance is corrected. Once for every size
	# measured: if the game takes the new distance only when a city is opened, the next one is right
	def checkCityZoom( self, pCity, tNow ):
		if self.iZoomWait > 0:
			self.iZoomWait -= 1
			return
		iPlotSize = tNow[2]
		if tNow == self.iZoomMeasured:
			return
		self.iZoomMeasured = tNow
		iMapSize = self.getMapSize()
		iX, iY, iWidth, iHeight = self.getMapArea()
		iOffX = tNow[0] - iX - iWidth / 2
		iOffY = tNow[1] - iY - iHeight / 2
		fRatio = float(iPlotSize * self.getZoomDiameter()) / iMapSize
		print "Menfolk city map: way %d try %d, plots %d of %d, off the middle %d %d, distance %d" % (self.iLookWay, self.iLookTries, iPlotSize * self.getZoomDiameter(), iMapSize, iOffX, iOffY, int(gc.getDefineFLOAT("CAMERA_CITY_ZOOM_IN_DISTANCE")))

		if (iPlotSize == self.iZoomBefore and (fRatio > 1.08 or fRatio < 0.85)) or abs(iOffX) > iMapSize / 6 or abs(iOffY) > iMapSize / 6:
			# the game has not taken the new distance or place: the next way to tell it
			if self.iLookTries < 3:
				self.iLookTries += 1
				self.iLookWay = (self.iLookWay + 1) % 3
				self.lookAtCity(pCity)
			elif not self.bCameraFixed:
				print "Menfolk city map: the camera does not move while a city is open"
				self.bCameraFixed = True
				CyInterface().setDirty(InterfaceDirtyBits.CityScreen_DIRTY_BIT, True)
				self.redrawCityView()
			return
		CyInterface().setDirty(InterfaceDirtyBits.CitizenButtons_DIRTY_BIT, True)
		if (fRatio > 1.03 or fRatio < 0.9) and self.iZoomTries < 4:
			self.iZoomTries += 1
			self.dZoomFactor[self.getZoomKey()] = min(3.0, max(0.4, self.dZoomFactor.get(self.getZoomKey(), 1.0) * fRatio * 1.01))
			self.setCityZoom()
			CyInterface().setDirty(InterfaceDirtyBits.CityScreen_DIRTY_BIT, True)
			self.bLookAgain = True

	# Menfolk: the camera goes to the city once more, with the present distance (the game reads it only then)
	def lookAtCity( self, pCity ):
		self.iZoomWait = 40
		self.iZoomMeasured = -1
		if self.iLookWay == 0:
			CyCamera().LookAt(pCity.plot().getPoint(), CameraLookAtTypes.CAMERALOOKAT_CITY_ZOOM_IN, NiPoint3(0.0, 1.0, 0.0))
		elif self.iLookWay == 1:
			CyInterface().selectCity(pCity, False)
		else:
			CyInterface().lookAtCityOffset(pCity.getID())

	# Menfolk: is the real map behind the plots in the box on the right?
	def isLandMap( self ):
		return not self.bCameraFixed

	# Menfolk: the place of the real map on the screen, and the size of all plots of the city on it
	def getMapArea( self ):
		if self.isLandMap():
			return CITY["LandMap"]
		return CITY["Map"]

	def getMapSize( self ):
		if self.isLandMap():
			return CITY["LandMapSize"]
		return CITY["MapSize"]

	# Menfolk: do the plots of the real map lie in the box now? (not while the camera moves, or if the game keeps the old distance)
	def isLandMapFitting( self, pCity ):
		if not self.isLandMap():
			return False
		iCityX, iCityY, iSize = self.getMapPosition(pCity)
		iX, iY, iWidth, iHeight = CITY["LandMap"]
		iAll = iSize * self.getShownDiameter()
		return iSize * self.getZoomDiameter() * 100 >= CITY["LandMapSize"] * 60 and abs(iCityX - iX - iWidth / 2) + iAll / 2 <= iWidth / 2 + 20 and abs(iCityY - iY - iHeight / 2) + iAll / 2 <= iHeight / 2 + 20

	# Menfolk: where the city plot is on the screen, and the size of a plot
	def getMapPosition( self, pCity ):
		pPoint = CyEngine().worldPointToScreenPoint(pCity.plot().getPoint())
		return (int(pPoint.x), int(pPoint.y), self.getCityPlotSize(pCity))

	# Menfolk: shows what belongs to the view and hides the rest
	def applyCityView( self ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		if CyInterface().getShowInterface() != InterfaceVisibility.INTERFACE_SHOW:
			return
		iView = self.iCityView
		bMap = self.isLandMap() and self.iRightBox == VIEW_LAND # (else the box and the planks cover the map)
		for i in range(9):
			if bMap:
				screen.show("CityLandBox" + str(i))
			else:
				screen.hide("CityLandBox" + str(i))
		for szName, bVisible in (("CityViewBackground", not bMap), ("CityFrameTileR", not bMap),
				("CityFrameOrdersBox", iView == VIEW_BUILDINGS), ("CityScroll", iView == VIEW_BUILDINGS),
				("CityFrameListBox", iView == VIEW_ORDERS and not AUTOMATION_MANAGMENT_PANEL_UP), ("CityFrameWorkBox", iView == VIEW_ORDERS and not AUTOMATION_MANAGMENT_PANEL_UP),
				("CityFrameEmphasizeBox", iView == VIEW_ORDERS and AUTOMATION_MANAGMENT_PANEL_UP), ("CityFrameTradeBox", iView == VIEW_ORDERS and AUTOMATION_MANAGMENT_PANEL_UP),
				("CityBandListHead", iView == VIEW_ORDERS and not AUTOMATION_MANAGMENT_PANEL_UP), ("CityBandWorkHead", iView == VIEW_ORDERS and not AUTOMATION_MANAGMENT_PANEL_UP),
				("CityBandQueueHead", iView == VIEW_ORDERS and BUILDING_MANAGMENT_PANEL_UP), ("CityBandPicture", iView == VIEW_ORDERS and BUILDING_MANAGMENT_PANEL_UP),
				("CityTransportPanel", self.iRightBox == VIEW_SHIPS)):
			aszNames = [szName]
			if szName.startswith("CityFrame"):
				aszNames.append(szName + "Inside")
			for szPart in aszNames:
				if bVisible:
					screen.show(szPart)
				else:
					screen.hide(szPart)

		if iView != VIEW_BUILDINGS:
			for iSpecial in range(gc.getNumSpecialBuildingInfos()):
				screen.hide("CityBuildingGraphic" + str(iSpecial))
				screen.hide("ProductionBox" + str(iSpecial))
				screen.hide("WtpBarClick" + str(iSpecial))
		else:
			for iSpecial in self.dTown.keys():
				screen.show("CityBuildingGraphic" + str(iSpecial))

		if self.iRightBox != VIEW_BUILD:
			screen.hide("CityLandBuildList")
			for szName in ("CityLandQueue", "CityLandHeadList", "CityLandHeadNeeds", "CityLandHeadTurns", "CityLandHeadWork", "CityLandHeadGold", "CityLandHurry"):
				screen.hide(szName)

		if iView != VIEW_ORDERS:
			for szName in CITY_ORDER_WIDGETS:
				screen.hide(szName)
		if self.iRightBox == VIEW_BUILD:
			screen.show("BuildHighlightButton")
		else:
			screen.hide("BuildHighlightButton")

		pHeld = self.getHeldUnit()
		if pHeld is None:
			screen.hide("CityPlacingBack")
			screen.hide("CityPlacingText")
		# the bars of the strip make room for the text about the colonist being placed
		for szName in ("CityProductionBar", "CityProductionBarFrame", "ProductionText", "RebelBar", "RebelBarFrame", "RebelText"):
			if pHeld is None and (szName != "ProductionText" or CyInterface().getNumOrdersQueued() > 0):
				screen.show(szName)
			else:
				screen.hide(szName)
		pPromiseCity = CyInterface().getHeadSelectedCity()
		if pHeld is None and pPromiseCity and pPromiseCity.getPromiseTurns() > 0:
			screen.show("PromiseText")
		else:
			screen.hide("PromiseText")

	# Menfolk: while a colonist is being placed (or can still be moved): a frame around the free places with what the colonist would
	# produce there. A click on it moves the colonist, a drop works as on the place itself; the present place is marked in green
	def drawPlaces( self, screen, pCity, HideList ):
		pHeld = self.getHeldUnit()
		if pHeld is None:
			return
		aPlaces = []
		if self.bHeldLand:
			for iPlotIndex, iX, iY, iSize, iWorker in self.aiLandCells:
				if iWorker == -1 or iWorker == pHeld.getID():
					aPlaces.append(("P" + str(iPlotIndex), iX + 2, iY + 2, iSize - 4, iWorker != -1, pCity.getPlacementOutput(pHeld.getID(), iPlotIndex, -1), WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_PLOT, iPlotIndex, -1))
		elif self.iCityView == VIEW_BUILDINGS:
			for iSpecial in self.dTown.keys():
				if self.abTownWork[iSpecial]:
					bHere = self.isPlaceOfHeldUnit(pCity, -1, iSpecial)
					iOutput = pCity.getPlacementOutput(pHeld.getID(), -1, iSpecial)
					aPlaces.append(("B" + str(iSpecial), BUILDING_GRID[iSpecial][0] + STACK_BAR_HEIGHT, BUILDING_GRID[iSpecial][1] + CITY_TITLE_BAR_HEIGHT, BUILDING_GRID[iSpecial][3], bHere, iOutput, WidgetTypes.WIDGET_ASSIGN_CITIZEN_TO_BUILDING, iSpecial, self.dTown[iSpecial]))

		for szPlace, iX, iY, iSize, bHere, iOutput, eWidget, iData1, iData2 in aPlaces:
			if iOutput < 0 and not bHere:
				continue
			iHeight = iSize
			if not self.bHeldLand:
				iHeight = iSize * 72 / 100 # (the goods below stay free)
			szName = "CityPlaceLit" + szPlace
			if bHere: # (does not take the mouse, so that the colonist can be dragged from here)
				screen.addDDSGFC(szName + "Here", "Art/Interface/Screens/City_Management/Menfolk_place_lit.dds", iX, iY, iSize, iHeight, WidgetTypes.WIDGET_GENERAL, -1, -1)
				screen.setHitTest(szName + "Here", HitTestTypes.HITTEST_NOHIT)
				HideList.append(szName + "Here")
			else:
				screen.setImageButton(szName, "Art/Interface/Screens/City_Management/Menfolk_place_lit.dds", iX, iY, iSize, iHeight, eWidget, iData1, iData2)
			HideList.append(szName)
			szText = u""
			if iOutput >= 0:
				szText = u"%d%c" % (iOutput / 1000, gc.getYieldInfo(iOutput % 1000).getChar())
			szColor = "235,222,190"
			if bHere:
				szColor = "150,230,130"
				szText = u"%c " % CyGame().getSymbolID(FontSymbols.STAR_CHAR) + szText
			iChip = STACK_BAR_HEIGHT * 11 / 4
			szName = "CityPlaceBox" + szPlace
			screen.addDDSGFC(szName, ArtFileMgr.getInterfaceArtInfo("INTERFACE_WIDE_BOX").getPath(), iX + (iSize - iChip) / 2, iY + 3, iChip, STACK_BAR_HEIGHT, eWidget, iData1, iData2)
			screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
			HideList.append(szName)
			szName = "CityPlaceText" + szPlace
			screen.setLabel(szName, "Background", self.setFontSize(u"<color=" + szColor + u">" + szText + u"</color>", 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iSize / 2, iY + 3 + STACK_BAR_HEIGHT / 8, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_GENERAL, -1, -1)
			screen.setHitTest(szName, HitTestTypes.HITTEST_NOHIT)
			screen.show(szName)
			HideList.append(szName)

		if self.iCityView != VIEW_ORDERS:
			# over the two bars of the strip
			szKey = "TXT_KEY_CITY_VIEW_PLACING"
			if self.bPlaced:
				szKey = "TXT_KEY_CITY_VIEW_PLACED"
			iX, iY, iWidth, iHeight = CITY["Production"]
			iWidth = CITY["Rebel"][0] + CITY["Rebel"][2] - iX
			screen.setImageButton("CityPlacingBack", ArtFileMgr.getInterfaceArtInfo("INTERFACE_WIDE_BOX").getPath(), iX, iY - 2, iWidth, iHeight + 4, WidgetTypes.WIDGET_CITY_VIEW, VIEW_STOP_PLACING, -1)
			screen.setText("CityPlacingText", "Background", self.setFontSize(localText.getText(szKey, (pHeld.getName(), )), 0), CvUtil.FONT_CENTER_JUSTIFY, iX + iWidth / 2, iY + iHeight / 8, -0.3, FontTypes.GAME_FONT, WidgetTypes.WIDGET_CITY_VIEW, VIEW_STOP_PLACING, -1)
			for szName in ("CityPlacingBack", "CityPlacingText"):
				screen.show(szName)
				HideList.append(szName)

	# Menfolk: the camera distance of the city screen, so that the plots of the city fill the colony map (the DLL sets the value for
	# the old, smaller map when a game starts)
	def setCityZoom( self ):
		if self.iZoomSize != self.getZoomKey():
			# the camera has to move: measure again when it has had time for it
			self.bLookAgain = self.iZoomSize != -1 or self.getShownDiameter() != gc.getCityDiameter()
			self.iZoomSize = self.getZoomKey()
			self.iZoomWait = 40
			self.iLookTries = 0
			self.iZoomTries = 0
			self.iZoomMeasured = -1
			self.iZoomBefore = -1
			pCity = CyInterface().getHeadSelectedCity()
			if pCity and self.tMapSeen is not None:
				self.iZoomBefore = self.tMapSeen[2]
		fDistance = gc.getDefineFLOAT("CAMERA_CITY_ZOOM_IN_DISTANCE_ONE_PLOT") * self.getZoomDiameter() / 3
		if gc.getCityDiameter() == 5:
			fDistance = gc.getDefineFLOAT("CAMERA_CITY_ZOOM_IN_DISTANCE_TWO_PLOT") * self.getZoomDiameter() / 5
		fDistance = fDistance * CITY_VIEW_BOX_HEIGHT_AND_WIDTH / self.getMapSize() * self.dZoomFactor.get(self.getZoomKey(), 1.0)
		if abs(gc.getDefineFLOAT("CAMERA_CITY_ZOOM_IN_DISTANCE") - fDistance) > 1.0:
			gc.setDefineFLOAT("CAMERA_CITY_ZOOM_IN_DISTANCE", fDistance)

	def drawAutoAssignTarget( self, bOn ):
		screen = CyGInterfaceScreen("MainInterface", CvScreenEnums.MAIN_INTERFACE )
		if bOn:
			screen.changeImageButton("AutoAssignTarget", "Art/Interface/Game Hud/Actions/auto_assign_target_on.dds")
		else:
			screen.changeImageButton("AutoAssignTarget", "Art/Interface/Game Hud/Actions/auto_assign_target_off.dds")

	def toggleAutoAssignTarget( self ):
		pCity = CyInterface().getHeadSelectedCity()
		iPlayer = CyGame().getActivePlayer()
		if pCity is None or pCity.isNone() or pCity.getOwner() != iPlayer:
			return
		bOn = not pCity.isAutoAssignTarget()
		CyMessageControl().sendModNetMessage(758, iPlayer, pCity.getID(), int(bOn), 0)
		self.drawAutoAssignTarget(bOn)

	def getWidgetHelp( self, argsList ):
		iScreen, eWidgetType, iData1, iData2, bOption = argsList

		if eWidgetType == WidgetTypes.WIDGET_GENERAL:
			if iData1 == BUILDING_MANAGMENT_TOGGLE:
				return localText.getText("TXT_KEY_INTERFACE_BUILD_TOGGLE", ());
			elif iData1 == self.BUTTON_TIP_LINE:
				return self.getTipPediaHelp(iData2)
			elif iData1 == SOLDIER_PAY:
				pPlayer = gc.getActivePlayer()
				return localText.getText("TXT_KEY_MENFOLK_PAY_HELP", (pPlayer.getSoldierPayInfo(2), pPlayer.getSoldierPayInfo(1), pPlayer.getSoldierPayInfo(3), pPlayer.getSoldierPayInfo(4), pPlayer.getSoldierPayInfo(5)))
			elif iData1 == HERITAGE_PROMISE:
				pCity = CyInterface().getHeadSelectedCity()
				if pCity:
					return pCity.getPromiseText(2)
				return u""
			elif iData1 == CROWN_DEBT:
				pPlayer = gc.getActivePlayer()
				return localText.getText("TXT_KEY_MENFOLK_CROWN_HELP", (pPlayer.getCrownDebtInfo(0), pPlayer.getCrownDebtInfo(1), pPlayer.getCrownDebtInfo(4)))
			elif iData1 == PLOT_ICONS_TOGGLE:
				return localText.getText("TXT_KEY_CITY_PLOT_ICONS_HELP", ())
			elif iData1 == SHIP_NEXT:
				return localText.getText("TXT_KEY_REPLAY_SCREEN_NEXT", ())
			elif iData1 == MAP_MANAGMENT_TOGGLE:
				return localText.getText("TXT_KEY_INTERFACE_MAP_TOGGLE", ());
			elif iData1 == AUTOMATION_MANAGMENT_TOGGLE:
				return localText.getText("TXT_KEY_INTERFACE_GOVERNOR_TOGGLE", ());
			elif iData1 == ACHIEVE_ADVISOR_SCREEN_MI:
				return localText.getText("TXT_KEY_INTERFACE_ACHIEVE_ADVISOR", ("F10", ""));
			elif iData1 == self.BUTTON_TERRITORIAL_INFLUENCE:
				return localText.getText("TXT_KEY_INTERFACE_TERRITORIAL_INFLUENCE", ("Ctrl+I", ""));
			elif iData1 == self.BUTTON_AUTO_ASSIGN_TARGET:
				pCity = CyInterface().getHeadSelectedCity()
				if pCity and pCity.isAutoAssignTarget():
					return localText.getText("TXT_KEY_INTERFACE_AUTO_ASSIGN_TARGET_ON", ())
				return localText.getText("TXT_KEY_INTERFACE_AUTO_ASSIGN_TARGET_OFF", ())
			elif iData1 == VET_NEW_CAPACITY:
				return localText.getText("TXT_KEY_NEW_STORAGE_CITY_SCREEN", ());
			elif iData1 == FOOD_STORAGE:
				return localText.getText("TXT_KEY_CITY_FOOD_STORAGE", ());
			elif iData1 == NEW_HARBOUR_SYSTEM:
				return localText.getText("TXT_KEY_CONCEPT_NEW_HARBOUR_SYSTEM", ());
			elif iData1 == NEW_BARRACKS_SYSTEM:
				return localText.getText("TXT_KEY_CONCEPT_NEW_BARRACKS_SYSTEM", ());
			elif iData1 == HELP_TOTAL_HAPPINESS_POSITIVE:
				return localText.getText("TXT_KEY_TOTAL_HAPPINESS_POSITIVE_EFFECTS", ());
			elif iData1 == HELP_TOTAL_HAPPINESS_NEGATIVE:
				return localText.getText("TXT_KEY_TOTAL_HAPPINESS_NEGATIVE_EFFECTS", ());
			elif iData1 == HELP_TOTAL_HAPPINESS_ZERO:
				return localText.getText("TXT_KEY_TOTAL_HAPPINESS_ZERO_EFFECTS", ());
			elif iData1 == HELP_TOTAL_LAW_POSITIVE:
				return localText.getText("TXT_KEY_TOTAL_LAW_POSITIVE_EFFECTS", ());
			elif iData1 == HELP_TOTAL_LAW_NEGATIVE:
				return localText.getText("TXT_KEY_TOTAL_LAW_NEGATIVE_EFFECTS", ());
			elif iData1 == HELP_TOTAL_LAW_ZERO:
				return localText.getText("TXT_KEY_TOTAL_LAW_ZERO_EFFECTS", ());
			elif iData1 == TIMETEXT_ID:
				return self.timeTextHelp()

		return u""

	def timeTextHelp(self):
		player = gc.getPlayer(gc.getGame().getActivePlayer())
		team = gc.getTeam(player.getTeam())

		bMessage = False
		szMessage  = localText.getText("TXT_KEY_TIMETEXT_TURN_NO_LIMIT", (CyGame().getGameTurn() + 1,))
		for iLoopVC in range(gc.getNumVictoryInfos()):
			victory = gc.getVictoryInfo(iLoopVC)
			if gc.getGame().isVictoryValid(iLoopVC):
				if (victory.isEndScore()):
					szMessage  = localText.getText("TXT_KEY_TIMETEXT_TURN", (CyGame().getGameTurn() + 1,CyGame().getEstimateEndTurn() +1))
					bMessage  = True
					break
		if not bMessage:
			for i in range(gc.getMAX_CIV_PLAYERS()):
				if gc.getPlayer(i).isInRevolution():
					szMessage  = localText.getText("TXT_KEY_TIMETEXT_TURN", (CyGame().getGameTurn() + 1,CyGame().getEstimateEndTurn() +1))
					break

		if gc.getGame().isOption(GameOptionTypes.GAMEOPTION_NO_MORE_VARIABLES_HIDDEN):
			szMessage += localText.getText("TXT_KEY_CURRENT_ERA", (gc.getEraInfo(player.getCurrentEra()).getText(),()))
		szMessage += localText.getText("TXT_KEY_TIMETEXT_IMMIGRATION_TITLE", ())
		szMessage += localText.getText("TXT_KEY_TIMETEXT_IMMIGRATION", (player.getCrossesStored(), player.immigrationThreshold(), gc.getYieldInfo(YieldTypes.YIELD_CROSSES).getChar(), player.getYieldRate(YieldTypes.YIELD_CROSSES)))
		szMessage += localText.getText("TXT_KEY_TIMETEXT_REBELS_TITLE", ())
		szMessage += localText.getText("TXT_KEY_TIMETEXT_REBELS", (team.getRebelPercent(),))
		szMessage += u"   " + team.getRebelHelp() + u"\n" # Menfolk
		szMessage += localText.getText("TXT_KEY_TIMETEXT_GENERALS_TITLE", ())
		szMessage += localText.getText("TXT_KEY_TIMETEXT_GENERALS", (player.getCombatExperience(), player.greatGeneralThreshold()))

		Fathers = []
		for i in range(gc.getNumFatherCategoryInfos()):
			Fathers.append([])

		for i in range(gc.getNumFatherInfos()):
			if gc.getGame().getFatherTeam(i) == TeamTypes.NO_TEAM:
				if not team.isFatherIgnore(i) and not team.isFatherPostponed(i):
					iType = gc.getFatherInfo(i).getFatherCategory()
					Fathers[iType].append(i)

		def _fatherCostKey(eFather):
			cat = gc.getFatherInfo(eFather).getFatherCategory()
			return team.getFatherPointCost(eFather, cat)

		for category in Fathers:
			category.sort(key=_fatherCostKey)
		for iCategory in range(gc.getNumFatherCategoryInfos()):
			szCategory = gc.getFatherCategoryInfo(iCategory).getDescription()
			if Fathers[iCategory] > []:
				iFather = Fathers[iCategory][0]
				szFather = gc.getFatherInfo(iFather).getDescription()
				szMessage += localText.getText("TXT_KEY_TIMETEXT_FF", (szCategory, szFather))
				for iFatherPoint in range(gc.getNumFatherPointInfos()):
					iCost = team.getFatherPointCost(iFather, iFatherPoint)
					if iCost > 0:
						iPoints = team.getFatherPoints(iFatherPoint)
						szMessage += localText.getText("TXT_KEY_TIMETEXT_FF_POINTS", (iPoints, iCost, gc.getFatherPointInfo(iFatherPoint).getChar()))

		szMessage += localText.getText("TXT_KEY_TIMETEXT_CLOCK", (getClockText(),()))

		return szMessage

