# Builds SnakeTracker (Vitruvian's Tracker with SnakeTracker's changes merged in) natively on Vitruvian, without root.
#   make -j6        -> out/lib/libtracker.so and out/Tracker (which loads the library next to it, in lib/)
TOP := ..
OUT := out
# where the built Tracker looks for its libtracker.so (the package's own folder)
RPATH := /usr/lib/snaketracker
KIT := $(TOP)/src/kits/tracker
SC  := $(TOP)/src/add-ons/input_server/filters/shortcut_catcher

SRCS := AttributeStream AutoMounterSettings BackgroundImage Bitmaps ContainerWindow CountView DesktopPoseView DeskWindow DialogPane DirMenu DraggableContainerIcon EntryIterator FavoritesMenu FBCPadding FilePanel FilePanelPriv FindPanel FSClipboard FSUndoRedo FSUtils GroupedMenu IconCache IconMenuItem LiveMenu MimeTypeList MiniMenuField Model MountMenu Navigator NavMenu NodePreloader NodeWalker OpenWithWindow OverrideAlert PendingNodeMonitorCache Pose PoseList PoseView PoseViewScripting QueryContainerWindow QueryPoseView RecentItems RegExp SelectionWindow Settings SettingsViews Shortcuts SlowMenu StatusWindow TaskLoop TemplatesMenu Tests TextWidget Thumbnails TitleView Tracker TrackerInitialState TrackerScripting TrackerSettings TrackerSettingsWindow TrackerString TrashInfo TrashWatcher Utilities ViewState DisksWindow VirtualDirectoryEntryList VirtualDirectoryManager VirtualDirectoryPoseView VirtualDirectoryWindow WidgetAttributeText infowindow/AttributesView infowindow/FilePermissionsView infowindow/GeneralInfoView infowindow/HeaderView infowindow/InfoWindow SidePanel SnakeCustomIcons SnakeDeskFont SnakeDoodlesView SnakeFade SnakeHeaderIconView SnakeIconCredits SnakeMenuItem SnakeOceanMenu SnakeSelector SnakeSettingsWindow SnakeThemesView SnakeWallpaperView SnakeWorkspacesView 
SCSRCS := BitFieldTesters CommandActuators CommandExecutor KeyCommandMap KeyInfos ParseCommandLine ShortcutsServerFilter
OBJS := $(addprefix $(OUT)/kit/,$(addsuffix .o,$(SRCS))) $(addprefix $(OUT)/sc/,$(addsuffix .o,$(SCSRCS))) $(OUT)/InputServerFilter.o

# Vitruvian's compile flags (vos.pc), with this tree's private headers (Vitruvian's) ahead of the system's
# (without the system's private headers, which newer V\OS adds: this tree has its own copies)
VOS := $(shell PKG_CONFIG_PATH=$$(dirname $$(find /usr/lib /usr/share -name vos.pc | head -1)) pkg-config --cflags vos | tr ' ' '\n' | grep -v /private)
PRIVATE := $(patsubst %,-idirafter %,$(TOP)/headers/private $(wildcard $(TOP)/headers/private/*))
SNAKE_BUILD := $(shell cat snaketracker_server.cpp $(KIT)/SnakeWallpaper.h | cksum | cut -d' ' -f1)
SNAKE_BUILD_ID := $(shell sed -n 's/.*\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\).*/\1/p' VERSION | head -1)-$(SNAKE_BUILD)

CXXFLAGS := -std=gnu++17 -O2 -fPIC -w -fpermissive -MMD -MP -D_BUILDING_tracker=1 -D_SUPPORTS_RESOURCES=1 \
  -DSNAKE_BUILD_ID=\"$(SNAKE_BUILD_ID)\" -I$(TOP)/headers/private/tracker -I$(KIT) -I$(KIT)/infowindow -I$(SC) \
  -I/usr/include/vos/os/add-ons/input_server -I$(TOP)/src/servers/input \
  -idirafter $(TOP)/headers/private/system/arch/x86_64 $(PRIVATE) $(VOS)
LIBS := -L/system/lib -lbe -lroot -llocalestub -ltranslation -lshared -lgame -lcolumnlistview

# resources are preprocessed without the compatibility header that vos.pc force-includes
RFLAGS := $(subst -include LinuxBuildCompatibility.h,,$(VOS)) $(PRIVATE)

all: $(OUT)/lib/libtracker.so $(OUT)/Tracker $(OUT)/snaketracker_server $(OUT)/SnakeControlLook $(OUT)/Deskbar $(OUT)/SnakeTrackerUpdateHelper

# "Get themes" runs this: it downloads the icon themes' package and has apt install it
$(OUT)/SnakeTrackerUpdateHelper: snaketracker_update.cpp snaketracker_update.rdef
	@mkdir -p $(OUT)
	$(CXX) $(filter-out -MMD -MP -fPIC -D_BUILDING_tracker=1,$(CXXFLAGS)) -o $@ snaketracker_update.cpp $(LIBS) -lcurl
	cpp -P -x c++ $(RFLAGS) snaketracker_update.rdef > $(OUT)/snaketracker_update.pp.rdef
	rc -o $(OUT)/snaketracker_update.rsrc $(OUT)/snaketracker_update.pp.rdef
	xres -o $@ $(OUT)/snaketracker_update.rsrc

# (the settings window and the server must carry the same build id, or the window takes the server for an old one)
$(OUT)/kit/SnakeWallpaperView.o: snaketracker_server.cpp $(KIT)/SnakeWallpaper.h VERSION

$(OUT)/kit/%.o: $(KIT)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OUT)/sc/%.o: $(SC)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OUT)/InputServerFilter.o: $(TOP)/src/servers/input/InputServerFilter.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT)/libtracker.rsrc: $(KIT)/libtracker.rdef $(KIT)/TrackerIcons.rdef
	@mkdir -p $(OUT)
	cpp -P $(RFLAGS) -x c++ $(KIT)/TrackerIcons.rdef > $(OUT)/TrackerIcons.pp.rdef
	cpp -P $(RFLAGS) -x c++ $(KIT)/libtracker.rdef > $(OUT)/libtracker.pp.rdef
	rc -o $@ $(OUT)/TrackerIcons.pp.rdef $(OUT)/libtracker.pp.rdef

$(OUT)/lib/libtracker.so: $(OBJS) $(OUT)/libtracker.rsrc
	@mkdir -p $(dir $@)
	$(CXX) -shared -Wl,-soname=libtracker.so -Wl,--no-undefined -o $@ $(OBJS) $(LIBS)
	xres -o $@ $(OUT)/libtracker.rsrc

$(OUT)/Tracker: $(TOP)/src/apps/tracker/main.cpp $(TOP)/src/apps/tracker/Tracker.rdef $(OUT)/lib/libtracker.so
	$(CXX) $(CXXFLAGS) -o $@ $(TOP)/src/apps/tracker/main.cpp -L$(OUT)/lib -ltracker $(LIBS) -Wl,-rpath,$(RPATH) -Wl,--disable-new-dtags
	cpp -P -x c++ $(RFLAGS) $(TOP)/src/apps/tracker/Tracker.rdef > $(OUT)/Tracker.pp.rdef
	rc -o $(OUT)/Tracker.rsrc $(OUT)/Tracker.pp.rdef
	xres -o $@ $(OUT)/Tracker.rsrc

# the wallpaper server; SNAKE_VITRUVIAN leaves out what it does on Haiku besides (see the source)
$(OUT)/snaketracker_server: snaketracker_server.cpp snaketracker_server.rdef VERSION $(KIT)/SnakeWallpaper.h $(KIT)/SnakeBackup.h
	@mkdir -p $(OUT)
	$(CXX) $(filter-out -MMD -MP -fPIC -D_BUILDING_tracker=1,$(CXXFLAGS)) -DSNAKE_VITRUVIAN -DSNAKETRACKER_VERSION=\"$(word 1,$(subst -, ,$(SNAKE_BUILD_ID)))\" -o $@ snaketracker_server.cpp $(LIBS) -lcurl
	cpp -P -x c++ $(RFLAGS) snaketracker_server.rdef > $(OUT)/snaketracker_server.pp.rdef
	rc -o $(OUT)/snaketracker_server.rsrc $(OUT)/snaketracker_server.pp.rdef
	xres -o $@ $(OUT)/snaketracker_server.rsrc

# the Deskbar, with SnakeTracker's changes and the shell themes
DB := $(TOP)/src/apps/deskbar
DBSRCS := BarApp BarMenuBar BarMenuTitle BarView BarWindow CalendarMenuWindow DeskbarMenu DeskbarUtils ExpandoMenuBar HeaderIcon InlineScrollView PreferencesWindow ResourceSet ShowHideMenuItem SnakeCorners SnakeShell SnakeWallpaperPanel StatusView StatusViewShelf Switcher TeamMenu TeamMenuItem TimeView TruncatableMenuItem WindowMenu WindowMenuItem
DBOBJS := $(addprefix $(OUT)/db/,$(addsuffix .o,$(DBSRCS)))
DBFLAGS := $(filter-out -D_BUILDING_tracker=1,$(CXXFLAGS)) -DHD_VITRUVIAN -DDB_ADDONS -D_INCLUDES_CLASS_DEVICE_MAP=1 -D_SHOW_CALENDAR_MENU_WINDOW=1 -DMOUNT_MENU_IN_DESKBAR=1 -D_SUPPORTS_FEATURE_SCRIPTING=1 -I$(DB)

$(OUT)/db/%.o: $(DB)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(DBFLAGS) -c $< -o $@

$(OUT)/Deskbar: $(DBOBJS) $(OUT)/lib/libtracker.so $(DB)/Deskbar.rdef $(DB)/icons.rdef
	$(CXX) -o $@ $(DBOBJS) -L$(OUT)/lib -ltracker $(LIBS) -lcurl -Wl,-rpath,$(RPATH) -Wl,--disable-new-dtags
	cpp -P -x c++ $(RFLAGS) -I$(DB) $(DB)/Deskbar.rdef > $(OUT)/Deskbar.pp.rdef
	cpp -P -x c++ $(RFLAGS) -I$(DB) $(DB)/icons.rdef > $(OUT)/DeskbarIcons.pp.rdef
	rc -o $(OUT)/Deskbar.rsrc $(OUT)/Deskbar.pp.rdef $(OUT)/DeskbarIcons.pp.rdef
	xres -o $@ $(OUT)/Deskbar.rsrc

-include $(DBOBJS:.o=.d)

# the control look add-on: the snake trail for every program's menus (chosen in SnakeTracker Settings or Appearance)
CL := $(TOP)/src/add-ons/control_look/SnakeControlLook
$(OUT)/SnakeControlLook: $(CL)/SnakeControlLook.cpp
	@mkdir -p $(OUT)
	$(CXX) $(filter-out -MMD -MP -D_BUILDING_tracker=1,$(CXXFLAGS)) -shared -Wl,-soname=SnakeControlLook -o $@ $< -lbe -lroot

-include $(OBJS:.o=.d)
