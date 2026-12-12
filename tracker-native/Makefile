# Builds libtracker.so (and the stock Tracker app) natively on Haiku, without the full OS build.
#   make            -> out/libtracker.so
#   make install    -> /boot/system/non-packaged/{Tracker,lib/libtracker.so}
#   make install-launch -> start that Tracker at boot (user launch file)
#   make uninstall
# Needs the haiku_devel package (headers, libshared.a, libcolumnlistview.a, liblocalestub.a).
TOP    := ..
OUT    := out
KIT    := $(TOP)/src/kits/tracker
SC     := $(TOP)/src/add-ons/input_server/filters/shortcut_catcher
INFO   := $(KIT)/infowindow
DEV    := /boot/system/develop
# x86_64, or x86_gcc2 (32-bit Haiku, whose gcc 2.95 is old: no -MP, no -Wno-deprecated-declarations)
ARCH     := $(shell getarch)
ARCH_INC := $(if $(findstring x86_64,$(ARCH)),x86_64,x86)
GCC2     := $(findstring gcc2,$(ARCH))
CXXLIBS  := $(if $(GCC2),,-lsupc++ -lstdc++)   # gcc 2 links its own libstdc++ (.r4)

TRACKER_SRCS := $(filter-out $(KIT)/FilePanel.cpp,$(wildcard $(KIT)/*.cpp))
# libtracker.so's own list (see src/kits/tracker/Jamfile) -- the wildcard above is trimmed to it below.
LISTED := SidePanel SnakeCustomIcons SnakeDeskFont SnakeSelector SnakeMenuItem SnakeWallpaperView SnakeWorkspacesView SnakeHeaderIconView SnakeSettingsWindow SnakeDoodlesView SnakeIconCredits SnakeOceanMenu SnakeThemesView SnakeFade AttributeStream AutoMounterSettings BackgroundImage Bitmaps ContainerWindow CountView DeskWindow \
  DesktopPoseView DraggableContainerIcon DialogPane DirMenu EntryIterator FBCPadding FSClipboard FSUndoRedo \
  FSUtils FavoritesMenu FilePanel FilePanelPriv FindPanel GroupedMenu IconCache IconMenuItem LiveMenu \
  MimeTypeList MiniMenuField Model MountMenu Navigator NavMenu NodePreloader NodeWalker OpenWithWindow \
  OverrideAlert PendingNodeMonitorCache Pose PoseList PoseView PoseViewScripting QueryContainerWindow \
  QueryPoseView RecentItems RegExp SelectionWindow Settings SettingsViews Shortcuts SlowMenu StatusWindow \
  TaskLoop TemplatesMenu Tests TextWidget Thumbnails TitleView Tracker TrackerInitialState TrackerScripting \
  TrackerSettings TrackerSettingsWindow TrackerString TrashWatcher Utilities ViewState \
  VirtualDirectoryEntryList VirtualDirectoryManager VirtualDirectoryPoseView VirtualDirectoryWindow \
  WidgetAttributeText
INFO_LISTED := AttributesView FilePermissionsView GeneralInfoView HeaderView InfoWindow

SRCS := $(addprefix $(KIT)/,$(addsuffix .cpp,$(LISTED))) $(addprefix $(INFO)/,$(addsuffix .cpp,$(INFO_LISTED)))
OBJS := $(patsubst $(TOP)/%.cpp,$(OUT)/%.o,$(SRCS))
SCSRCS := BitFieldTesters CommandActuators KeyInfos ParseCommandLine
SCOBJS := $(addprefix $(OUT)/sc/,$(addsuffix .o,$(SCSRCS)))

HDR := -I$(TOP)/headers/private/tracker -I$(KIT) -I$(INFO) -I$(SC) \
  -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/mount -I$(DEV)/headers/private/shared \
  -I$(DEV)/headers/private/storage -I$(DEV)/headers/private/support -I$(DEV)/headers/private/tracker \
  -I$(DEV)/headers/private/system -I$(DEV)/headers/private/system/arch/$(ARCH_INC) -I$(DEV)/headers/private
# The build of the wallpaper server, as the window of the wallpaper settings (in Tracker) and the server both know it: the window
# restarts a server that is not of the same build (one left running after the package was updated). It follows what the server
# and the messages between them are made of.
SNAKE_BUILD := $(shell cat snaketracker_server.cpp $(KIT)/SnakeWallpaper.h | cksum | cut -d' ' -f1)
SNAKE_BUILD_ID := $(shell sed -n 's/.*\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\).*/\1/p' VERSION | head -1)-$(SNAKE_BUILD)

CXXFLAGS := -DSNAKE_BUILD_ID=\"$(SNAKE_BUILD_ID)\" -MMD $(if $(GCC2),,-MP -Wno-deprecated-declarations) -O2 -fPIC -Wno-multichar -D_BUILDING_tracker=1 -D_SUPPORTS_RESOURCES=1 $(HDR)
LIBS := -lbe -llocalestub -ltranslation -lshared -lcolumnlistview $(CXXLIBS)

all: $(OUT)/libtracker.so

$(OUT)/src/kits/tracker/SnakeWallpaperView.o: snaketracker_server.cpp VERSION

$(OUT)/%.o: $(TOP)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(OUT)/sc/%.o: $(SC)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT)/libtracker.rsrc: $(KIT)/libtracker.rdef $(KIT)/TrackerIcons.rdef
	@mkdir -p $(OUT)
	cpp -P -DHAIKU_OFFICIAL_RELEASE=1 $(KIT)/TrackerIcons.rdef > $(OUT)/TrackerIcons.pp.rdef
	cpp -P $(KIT)/libtracker.rdef > $(OUT)/libtracker.pp.rdef
	rc -o $@ $(OUT)/TrackerIcons.pp.rdef $(OUT)/libtracker.pp.rdef

# see snaketracker_cxxabi.cpp: lets what a newer gcc builds load with the gcc_syslibs of a Haiku that has 13.3.0
CXXABI_OBJ := $(if $(GCC2),,$(OUT)/snaketracker_cxxabi.o)
$(OUT)/snaketracker_cxxabi.o: snaketracker_cxxabi.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT)/libtracker.so: $(OBJS) $(SCOBJS) $(CXXABI_OBJ) $(OUT)/libtracker.rsrc
	$(CXX) -shared -Xlinker -soname=libtracker.so -o $@ $(OBJS) $(SCOBJS) $(CXXABI_OBJ) $(LIBS) -L$(DEV)/lib
	xres -o $@ $(OUT)/libtracker.rsrc
	setversion $@ -system 1 -short "custom" 2>/dev/null || true

# The Tracker application itself is stock (src/apps/tracker); it is built and installed next to the
# library because an application loads "%A/lib" -- the lib folder next to it -- before anything else,
# so /boot/system/non-packaged/Tracker picks up /boot/system/non-packaged/lib/libtracker.so, while the
# packaged /boot/system/Tracker always loads the packaged library.
APP := $(TOP)/src/apps/tracker
$(OUT)/Tracker.rsrc: $(APP)/Tracker.rdef
	@mkdir -p $(OUT)
	cpp -P $(APP)/Tracker.rdef > $(OUT)/Tracker.pp.rdef
	rc -o $@ $(OUT)/Tracker.pp.rdef

$(OUT)/Tracker: $(APP)/main.cpp $(OUT)/Tracker.rsrc $(OUT)/libtracker.so
	$(CXX) $(CXXFLAGS) -o $@ $(APP)/main.cpp -L$(OUT) -ltracker -lbe -llocalestub -L$(DEV)/lib
	xres -o $@ $(OUT)/Tracker.rsrc
	mimeset -f $@ >/dev/null 2>&1 || true

# Deskbar (src/apps/deskbar): its Be menu and the Applications/Recents menus use Tracker's menus, so it
# is built here too and installed next to the library for the same reason as Tracker.
DESK := $(TOP)/src/apps/deskbar
DESK_SRCS := BarApp BarMenuBar BarMenuTitle BarView BarWindow DeskbarMenu DeskbarUtils ExpandoMenuBar \
  InlineScrollView PreferencesWindow ScreenCornerSelector HeaderIcon ShowHideMenuItem StatusView StatusViewShelf \
  TeamMenu TeamMenuItem TimeView TruncatableMenuItem WindowMenu WindowMenuItem ResourceSet Switcher \
  CalendarMenuWindow SnakeCorners SnakeWallpaperPanel $(if $(GCC2),,SnakeShell)
DESK_OBJS := $(addprefix $(OUT)/deskbar/,$(addsuffix .o,$(DESK_SRCS)))
DESK_FLAGS := -DDB_ADDONS -D_INCLUDES_CLASS_DEVICE_MAP=1 -D_SUPPORTS_RESOURCES=1 \
  -D_SUPPORTS_FEATURE_SCRIPTING=1 -D_SHOW_CALENDAR_MENU_WINDOW=1 -DMOUNT_MENU_IN_DESKBAR=1 \
  -I$(DEV)/headers/private/app -I$(DEV)/headers/private/locale

$(OUT)/deskbar/%.o: $(DESK)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DESK_FLAGS) -c $< -o $@

# the shell themes (hDesktop's code, in shell/) need C++17, and the pictures they load the translators
$(OUT)/deskbar/SnakeShell.o: $(DESK)/SnakeShell.cpp $(wildcard $(DESK)/shell/*.h) $(DESK)/SnakeShellHost.h
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(DESK_FLAGS) -std=gnu++17 -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -c $< -o $@

$(OUT)/Deskbar.rsrc: $(DESK)/Deskbar.rdef $(DESK)/icons.rdef
	@mkdir -p $(OUT)
	cpp -P $(DESK)/Deskbar.rdef > $(OUT)/Deskbar.pp.rdef
	cpp -P $(DESK)/icons.rdef > $(OUT)/icons.pp.rdef
	rc -o $@ $(OUT)/Deskbar.pp.rdef $(OUT)/icons.pp.rdef

$(OUT)/Deskbar: $(DESK_OBJS) $(CXXABI_OBJ) $(OUT)/Deskbar.rsrc $(OUT)/libtracker.so
	$(CXX) -o $@ $(DESK_OBJS) $(CXXABI_OBJ) -L$(OUT) -ltracker -lbe -llocalestub -lshared $(if $(GCC2),,-ltranslation) $(CXXLIBS) -L$(DEV)/lib
	xres -o $@ $(OUT)/Deskbar.rsrc
	mimeset -f $@ >/dev/null 2>&1 || true

app: $(OUT)/Tracker $(OUT)/Deskbar

install: all app
	mkdir -p /boot/system/non-packaged/lib
	# remove first: overwriting a library a running Tracker has mapped crashes that Tracker
	rm -f /boot/system/non-packaged/lib/libtracker.so /boot/system/non-packaged/Tracker /boot/system/non-packaged/Deskbar
	cp $(OUT)/libtracker.so /boot/system/non-packaged/lib/libtracker.so
	cp $(OUT)/Tracker /boot/system/non-packaged/Tracker
	cp $(OUT)/Deskbar /boot/system/non-packaged/Deskbar

# The control look add-on (src/add-ons/control_look/SnakeControlLook) gives every program's menus the
# snake-trail look, not just Tracker's and Deskbar's. Select it in Appearance, or `make activate-look`.
CL := $(TOP)/src/add-ons/control_look/SnakeControlLook
CL_DIR := /boot/system/non-packaged/add-ons/control_look
$(OUT)/SnakeControlLook: $(CL)/SnakeControlLook.cpp
	@mkdir -p $(OUT)
	$(CXX) $(CXXFLAGS) -I$(DEV)/headers/private/interface -shared -Xlinker -soname=SnakeControlLook \
		-o $@ $< -lbe $(CXXLIBS) -L$(DEV)/lib

# On a 32-bit Haiku the program above is built with gcc 2, which gcc 13 programs (hDesktop, and any other made with the
# secondary architecture's compiler) cannot load: the system keeps one control look path, which is loaded as it is by every
# program. So a gcc 13 build goes in the secondary architecture's folder, add-ons/x86/control_look/, for hDesktop to load
# itself (it asks for it there).
$(OUT)/SnakeControlLook.x86: $(CL)/SnakeControlLook.cpp
	@mkdir -p $(OUT)
	g++-x86 -O2 -fPIC -Wno-multichar -Wno-deprecated-declarations -I$(DEV)/headers/private/interface \
		-I$(DEV)/headers/private/shared -I$(DEV)/headers/private -shared -Xlinker -soname=SnakeControlLook \
		-o $@ $< -L$(DEV)/lib/x86 -lbe -lsupc++ -lstdc++

look: $(OUT)/SnakeControlLook $(if $(GCC2),$(OUT)/SnakeControlLook.x86)

# The background server that makes sure these Tracker and Deskbar are the ones running (see snaketracker_server.cpp)
# (on 32-bit Haiku it is built with the secondary architecture's gcc, like hDesktop: the libcurl that is there is curl_x86's, and gcc 2
# could not use it)
SERVER_CXX := $(if $(GCC2),g++-x86,$(CXX))
SERVER_LIBS := $(if $(GCC2),-L/boot/system/lib/x86,$(CXXLIBS) -L$(DEV)/lib)
$(OUT)/snaketracker_server: snaketracker_server.cpp snaketracker_server.rdef VERSION $(KIT)/SnakeWallpaper.h $(KIT)/SnakeBackup.h
	@mkdir -p $(OUT)
	$(SERVER_CXX) -O2 -Wno-multichar -DSNAKETRACKER_VERSION=\"$(PKG_VERSION)\" -DSNAKE_BUILD_ID=\"$(SNAKE_BUILD_ID)\" -I$(DEV)/headers/private/app -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -I$(KIT) -o $@ snaketracker_server.cpp -lbe -lnetwork -lcurl $(SERVER_LIBS)
	rc -o $(OUT)/snaketracker_server.rsrc snaketracker_server.rdef
	xres -o $@ $(OUT)/snaketracker_server.rsrc
	mimeset -f $@ >/dev/null 2>&1 || true
server: $(OUT)/snaketracker_server $(OUT)/SnakeTrackerUpdateHelper $(OUT)/SnakeTrackerIconRestore $(if $(GCC2),,$(OUT)/SnakeTrackerDecorHelper $(OUT)/SnakeSpaceGame)

# Desktop Space Game (an animated doodle, 64-bit only: C++17): a program of its own with a window as big as the screen; the
# Animated Doodles menu starts it.
$(OUT)/SnakeSpaceGame: snaketracker_game.cpp snaketracker_game.rdef
	@mkdir -p $(OUT)
	$(SERVER_CXX) -std=gnu++17 -O2 -Wall -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -o $@ snaketracker_game.cpp -lbe -ltranslation -lmedia $(SERVER_LIBS)
	rc -o $(OUT)/snaketracker_game.rsrc snaketracker_game.rdef
	xres -o $@ $(OUT)/snaketracker_game.rsrc

# The window that fetches the window frames of the shell themes (the xfwm_decorators package: download, SHA-256 check, install
# when the user says so): hDesktop's helper (src/apps/deskbar/shell/decor_helper.cpp, one source) with a name of its own.
$(OUT)/SnakeTrackerDecorHelper: $(DESK)/shell/decor_helper.cpp $(DESK)/shell/qnx_decor.h snaketracker_decor_helper.rdef
	@mkdir -p $(OUT)
	$(SERVER_CXX) -std=gnu++17 -O2 -Wall -DHDESKTOP_DECOR_HELPER_NAME=\"SnakeTrackerDecorHelper\" -DHDESKTOP_DECOR_HELPER_SIGNATURE=\"application/x-vnd.snaketracker-decorhelper\" -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -o $@ $(DESK)/shell/decor_helper.cpp -lbe -lshared -lcurl $(SERVER_LIBS)
	rc -o $(OUT)/snaketracker_decor_helper.rsrc snaketracker_decor_helper.rdef
	xres -o $@ $(OUT)/snaketracker_decor_helper.rsrc
	mimeset -f $@ >/dev/null 2>&1 || true

# Run when the package is removed: puts the user's own icons back if an icon theme is applied.
$(OUT)/SnakeTrackerIconRestore: snaketracker_icon_restore.cpp $(KIT)/SnakeIconTheme.h
	@mkdir -p $(OUT)
	$(SERVER_CXX) -O2 -Wall -Wno-multichar -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -I$(KIT) -o $@ snaketracker_icon_restore.cpp -lbe -ltranslation -lshared $(SERVER_LIBS)
	mimeset -f $@ >/dev/null 2>&1 || true

# The window that offers an update of SnakeTracker, downloads and installs it (built like the server).
$(OUT)/SnakeTrackerUpdateHelper: snaketracker_update.cpp snaketracker_update.rdef
	@mkdir -p $(OUT)
	$(SERVER_CXX) -O2 -Wall -Wno-multichar -I$(DEV)/headers/private/interface -I$(DEV)/headers/private/shared -o $@ snaketracker_update.cpp -lbe -lshared -lcurl $(SERVER_LIBS)
	rc -o $(OUT)/snaketracker_update.rsrc snaketracker_update.rdef
	xres -o $@ $(OUT)/snaketracker_update.rsrc
	mimeset -f $@ >/dev/null 2>&1 || true
install-look: look
	mkdir -p $(CL_DIR)
	rm -f $(CL_DIR)/SnakeControlLook
	cp $(OUT)/SnakeControlLook $(CL_DIR)/SnakeControlLook
	mimeset -f $(CL_DIR)/SnakeControlLook >/dev/null 2>&1 || true
# Programs read the control look when they start; restart Tracker/Deskbar.
activate-look: install-look
	$(CXX) -o $(OUT)/setlook setlook.cpp -I$(DEV)/headers/private/interface -lbe
	$(OUT)/setlook $(CL_DIR)/SnakeControlLook
deactivate-look:
	$(CXX) -o $(OUT)/setlook setlook.cpp -I$(DEV)/headers/private/interface -lbe
	$(OUT)/setlook ""

# Makes the launch daemon start /boot/system/non-packaged/{Tracker,Deskbar} instead of the packaged ones
# (a user launch file that amends the two services). Takes effect the next time Tracker is started.
install-launch:
	mkdir -p /boot/home/config/settings/launch
	printf 'service x-vnd.Be-TRAK {\n\tlaunch /system/non-packaged/Tracker\n}\nservice x-vnd.Be-TSKB {\n\tlaunch /system/non-packaged/Deskbar\n}\n' > /boot/home/config/settings/launch/custom-tracker
uninstall-launch:
	rm -f /boot/home/config/settings/launch/custom-tracker

uninstall: uninstall-launch
	rm -f /boot/system/non-packaged/lib/libtracker.so /boot/system/non-packaged/Tracker /boot/system/non-packaged/Deskbar

# A package for people who want to try the look without a source build:
#   make package    -> out/snaketracker-$(PKG_VERSION)-1-$(ARCH).hpkg
# It installs next to (not over) the system's Tracker and Deskbar:
#   /boot/system/apps/SnakeTracker/{Tracker,Deskbar,lib/libtracker.so}
#   /boot/system/add-ons/control_look/SnakeControlLook
#   /boot/system/data/user_launch/x-snake-tracker   (makes the launch daemon start the two above)
# It has to be installed for the system (not "home"): the launch file points at /system/apps, and the
# launch daemon only reads /boot/system/data/user_launch, so a home install is silently ignored.
# Removing the package puts the stock Tracker and Deskbar back. A package can't replace files that
# another package (haiku.hpkg) owns, hence the separate folder and the launch file.
# The one place a release changes is the VERSION file: the package, the server (which compares it with the one on GitHub) and the notes.
PKG_VERSION := $(shell sed -n 's/.*\([0-9][0-9]*\.[0-9][0-9]*\.[0-9][0-9]*\).*/\1/p' VERSION | head -1)
CURL_PKG := curl$(if $(GCC2),_x86,)
PKG := $(OUT)/package
package: all app look server
	rm -rf $(PKG)
	mkdir -p $(PKG)/apps/SnakeTracker/lib $(PKG)/add-ons/control_look $(PKG)/data/user_launch $(PKG)/servers \
		$(PKG)/documentation/packages/snaketracker
	cp $(OUT)/Tracker $(OUT)/Deskbar $(OUT)/SnakeTrackerUpdateHelper $(OUT)/SnakeTrackerIconRestore $(PKG)/apps/SnakeTracker/
	$(if $(GCC2),,cp $(OUT)/SnakeTrackerDecorHelper $(OUT)/SnakeSpaceGame $(PKG)/apps/SnakeTracker/)
	$(if $(GCC2),,cp -r space sounds $(PKG)/apps/SnakeTracker/)
	mkdir -p $(PKG)/boot/pre-uninstall
	cp package/icon_restore.sh $(PKG)/boot/pre-uninstall/snaketracker-icons.sh
	chmod 755 $(PKG)/boot/pre-uninstall/snaketracker-icons.sh
	cp package/look_restore.sh $(PKG)/boot/pre-uninstall/snaketracker-look.sh
	chmod 755 $(PKG)/boot/pre-uninstall/snaketracker-look.sh
	cp $(OUT)/snaketracker_server $(PKG)/servers/
	cp $(OUT)/libtracker.so $(PKG)/apps/SnakeTracker/lib/
	cp $(OUT)/SnakeControlLook $(PKG)/add-ons/control_look/
	$(if $(GCC2),mkdir -p $(PKG)/add-ons/x86/control_look && cp $(OUT)/SnakeControlLook.x86 $(PKG)/add-ons/x86/control_look/SnakeControlLook)
	cp package/x-snake-tracker $(PKG)/data/user_launch/
	cp package/README.md $(PKG)/documentation/packages/snaketracker/
	mkdir -p $(PKG)/data/AnimatedWallpapers
	cp -r animated/* $(PKG)/data/AnimatedWallpapers/
	$(if $(GCC2),,sh package/check_runtime.sh $(PKG))
	sed 's/@VERSION@/$(PKG_VERSION)/; s/@ARCH@/$(ARCH)/; s/@CURL@/$(CURL_PKG)/' package/PackageInfo.in > $(PKG)/.PackageInfo
	rm -f $(OUT)/snaketracker-$(PKG_VERSION)-1-$(ARCH).hpkg
	package create -C $(PKG) $(OUT)/snaketracker-$(PKG_VERSION)-1-$(ARCH).hpkg

clean:
	rm -rf $(OUT)
.PHONY: package server look install-look activate-look deactivate-look all app install install-launch uninstall-launch uninstall clean

-include $(shell find $(OUT) -name "*.d" 2>/dev/null)

# SnakeSceneMap, the optional package that recognizes what is in a wallpaper for the animated doodles (64-bit; needs
# opencv and opencv_devel). The network is not in the repository: MODEL=<file.onnx>.
SCENEMAP := $(OUT)/scenemap
$(OUT)/SnakeSceneMap: scenemap/scenemap.cpp
	@mkdir -p $(OUT)
	$(CXX) -O2 -Wall -Wno-multichar -I/boot/system/develop/headers/opencv4 -o $@ $< -lopencv_dnn -lopencv_core -lbe

scenemap-package: $(OUT)/SnakeSceneMap
	@test -f "$(MODEL)" || { echo "give the network: make scenemap-package MODEL=<file.onnx>"; exit 1; }
	rm -rf $(SCENEMAP) && mkdir -p $(SCENEMAP)/apps/SnakeTracker $(SCENEMAP)/data/SnakeSceneMap
	cp $(OUT)/SnakeSceneMap $(SCENEMAP)/apps/SnakeTracker/
	cp "$(MODEL)" $(SCENEMAP)/data/SnakeSceneMap/scene.onnx
	sed 's/@VERSION@/$(PKG_VERSION)/g' scenemap/PackageInfo.in > $(SCENEMAP)/.PackageInfo
	package create -C $(SCENEMAP) $(OUT)/snaketracker_scenemap-$(PKG_VERSION)-1-x86_64.hpkg

.PHONY: scenemap-package
