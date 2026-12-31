# banana-ui. Cross builds set CXX (and PKG_CONFIG for the target's sysroot); Buildroot does both.
#   make                 the frontend (needs libdrm, freetype; ALSA=1 by default for the menu sounds)
#   make host            a headless build for this machine (no ALSA), for tests and screenshots
CXX ?= g++
PKG_CONFIG ?= pkg-config
ALSA ?= 1
CXXFLAGS ?= -O2
override CXXFLAGS += -std=c++17 -Wall -Wno-unused-function
override LDLIBS += -lpthread

SRC = src/main.cpp src/recorder.cpp src/lang.cpp src/soft.cpp src/kms.cpp src/colors.cpp src/input.cpp src/library.cpp src/sound.cpp src/splash.cpp src/arrival.cpp src/settings.cpp src/glass.cpp src/parental.cpp src/settings_parental.cpp src/speaker_eq.cpp src/settings_pal.cpp src/settings_defaults.cpp src/wifi.cpp src/bluetooth.cpp src/zip.cpp src/zipdir.cpp src/carts.cpp src/cart3d.cpp src/theme.cpp src/vkbd.cpp src/json.cpp src/expr.cpp src/layout.cpp src/fileops.cpp src/settings_files.cpp src/settings_text.cpp src/textfile.cpp src/complink.cpp src/bcomp.c rnds/RndsRaster.cpp rnds/RndsUI.cpp src/settings_gamepanel.cpp src/gamesync.cpp
# (companion apps: a companion that is a program of its own, docs/COMPANION-APPS.md, and its icon on the game panel)
SRC += src/compapp.cpp src/compicon.cpp src/bovl.c
# (Bshare's pages: its helper, banana-bshare, does the network)
SRC += src/settings_bshare.cpp
# (Home server's pairing pages, and the QR code library they draw RomM's approval page with)
SRC += src/settings_homesrv.cpp src/qr/qrcodegen.cpp src/get_list.cpp
# (Files' servers: their pages, and the bits of banana-fetch they share with it; no network in banana-ui itself)
SRC += src/settings_servers.cpp src/nas.cpp src/sysfolders.cpp src/fetch/names.cpp src/fetch/jobfile.cpp src/fetch/servers.cpp
# (the Achievements page: a game's list from RetroAchievements, the game identified with rcheevos' rhash)
SRC += src/achievements.cpp src/settings_achievements.cpp
PKGS = freetype2 libdrm zlib
UI_FLAGS = -Isrc
ifeq ($(ALSA),1)
PKGS += alsa
UI_FLAGS += -DBANANA_ALSA
endif
# (banana-ui's own: asked for when it is built, so its helpers need none of its libraries)
UI_FLAGS += $(shell $(PKG_CONFIG) --cflags $(PKGS))
UI_LIBS = $(shell $(PKG_CONFIG) --libs $(PKGS))

# rcheevos' rhash (third_party/rcheevos: only its hashing): C, so built with CC, its objects linked in (no archive: the
# host's ar may not index a cross build's objects); a folder per compiler, so a host build's objects never go into a
# device build. Upstream code: its warnings off
RC = third_party/rcheevos
RC_SRC = $(wildcard $(RC)/src/rhash/*.c) $(RC)/src/rc_compat.c
RC_DIR = rc-obj/$(notdir $(CC))
RC_OBJ = $(patsubst $(RC)/src/%.c,$(RC_DIR)/%.o,$(RC_SRC))
$(RC_DIR)/%.o: $(RC)/src/%.c $(wildcard $(RC)/include/*.h $(RC)/src/*.h $(RC)/src/rhash/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -O2 -I$(RC)/include -w -c -o $@ $<
UI_FLAGS += -I$(RC)/include

banana-ui: $(SRC) $(wildcard src/*.h src/fetch/*.h rnds/*.h) $(RC_OBJ)
	$(CXX) $(CXXFLAGS) $(UI_FLAGS) $(LDFLAGS) -o $@ $(SRC) $(RC_OBJ) $(UI_LIBS) $(LDLIBS)

# box art, title screens, genres and years from libretro's free collections, TwilightBoxart and IGDB (Settings and the
# first-time setup)
banana-scrape: src/scrape.cpp src/boxart_pick.h src/pbp.h src/json.cpp src/json.h
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ src/scrape.cpp src/json.cpp -lpthread -ldl

# home server sync (Settings > Network > Home server): Romhost and RomM, games, box art and saves
banana-sync: src/sync.cpp src/sync_core.cpp src/sync_romm.cpp src/save_adapt.cpp src/save_adapt.h src/save_paths.cpp src/save_paths.h src/save_vault.cpp src/save_vault.h src/sync_core.h src/sync_romm.h src/sync_util.h src/get_list.cpp src/get_list.h src/json.cpp src/json.h
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ src/sync.cpp src/sync_core.cpp src/sync_romm.cpp src/save_adapt.cpp src/save_paths.cpp src/save_vault.cpp src/get_list.cpp src/json.cpp -ldl

# Bshare (the shelf's tile): files to and from phones and computers with LocalSend, run by banana-ui while Receive
# is on or its page is open (settings_bshare.cpp)
banana-bshare: src/bshare.cpp src/json.cpp src/json.h
	$(CXX) $(CXXFLAGS) $(shell $(PKG_CONFIG) --cflags libcurl libcrypto) $(LDFLAGS) -o $@ src/bshare.cpp src/json.cpp \
		$(shell $(PKG_CONFIG) --libs libcurl libcrypto) -lpthread

# Files' servers: SMB, SFTP and FTP, the downloads and the unpacking, run by banana-ui while there is work
# (settings_servers.cpp). SMB=0 builds it without libsmb2, for a computer that has none.
SMB ?= 1
FETCH_SRC = $(wildcard src/fetch/*.cpp) src/zipdir.cpp
FETCH_PKGS = libcurl libssh2 libssl libcrypto zlib
ifeq ($(SMB),1)
FETCH_PKGS += libsmb2
else
FETCH_SRC := $(filter-out src/fetch/remote_smb.cpp,$(FETCH_SRC))
FETCH_FLAGS = -DFETCH_NO_SMB
endif
banana-fetch: $(FETCH_SRC) $(wildcard src/fetch/*.h) src/zipdir.h
	$(CXX) $(CXXFLAGS) $(FETCH_FLAGS) $(shell $(PKG_CONFIG) --cflags $(FETCH_PKGS)) $(LDFLAGS) -o $@ $(FETCH_SRC) \
		$(shell $(PKG_CONFIG) --libs $(FETCH_PKGS)) -lpthread

# the game panel's DRM lease for RetroArch (preloaded by run-retroarch)
CC ?= gcc
banana-leaseshim.so: src/leaseshim.c
	$(CC) $(CFLAGS) $(LDFLAGS) -O2 -Wall -shared -fPIC -o $@ $< -ldl

# the speaker EQ (Settings > Look & sound > Speaker EQ): an ALSA filter plugin, in alsa-lib's plugin folder where
# bananad's `type banana_eq` finds it. -DPIC: alsa-lib's plugin macros only skip their static-build symbol with it
libasound_module_pcm_banana_eq.so: src/eq/pcm_banana_eq.c src/eq/eq.h
	$(CC) $(CFLAGS) $(LDFLAGS) -O2 -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -shared -fPIC -DPIC \
		$(shell $(PKG_CONFIG) --cflags alsa) -o $@ $< $(shell $(PKG_CONFIG) --libs alsa) -lm

host:
	$(MAKE) ALSA=0 banana-ui

# the translations' number placeholders (tests/run.sh runs it)
tests/lang-raw-test: tests/lang-raw-test.cpp src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/lang-raw-test.cpp src/lang.cpp -lpthread

# the save sync's blank saves, vault and journal (tests/run.sh runs it)
tests/paths-test: tests/paths-test.cpp src/save_paths.cpp src/save_paths.h src/sync_core.cpp src/sync_core.h src/json.cpp
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/paths-test.cpp src/save_paths.cpp src/sync_core.cpp src/json.cpp -ldl

tests/vault-test: tests/vault-test.cpp src/save_adapt.cpp src/save_adapt.h src/save_vault.cpp src/save_vault.h src/sync_core.cpp src/sync_core.h src/json.cpp
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/vault-test.cpp src/save_adapt.cpp src/save_vault.cpp src/sync_core.cpp src/json.cpp -ldl

# the menu's side of the sync around a game (tests/run.sh runs it)
tests/gamesync-test: tests/gamesync-test.cpp src/gamesync.cpp src/gamesync.h src/sync_util.h src/json.cpp
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/gamesync-test.cpp src/gamesync.cpp src/json.cpp
# the Achievements page's data: the systems' consoles, the replies, the card's cache, the ROM's hash, the loader's
# states (tests/run.sh runs it)
ACH_SRC = tests/ach-test.cpp src/achievements.cpp src/json.cpp src/zipdir.cpp
tests/ach-test: $(ACH_SRC) src/achievements.h src/settings_curl.h $(RC_OBJ)
	$(CXX) $(CXXFLAGS) -Isrc -I$(RC)/include -o $@ $(ACH_SRC) $(RC_OBJ) -lz -lpthread -ldl

# which box art each screen shows: a game's, a system's or all games' choice (tests/run.sh runs it)
tests/boxart-pick-test: tests/boxart-pick-test.cpp src/boxart_pick.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/boxart-pick-test.cpp

# a PBP's own name from its PARAM.SFO, as the scrape matches it (tests/run.sh runs it)
tests/pbp-test: tests/pbp-test.cpp src/pbp.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/pbp-test.cpp

# the left stick's deadzone and hysteresis (tests/run.sh runs it)
tests/input-test: tests/input-test.cpp src/input.cpp src/input.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/input-test.cpp src/input.cpp

# the screen colours' file, each screen's own (#74), and the software correction (tests/run.sh runs it)
tests/colors-test: tests/colors-test.cpp src/colors.cpp src/colors.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/colors-test.cpp src/colors.cpp

# the line a Game Boy Advance game starts with beside GBA DS (tests/run.sh runs it)
tests/gbarun-test: tests/gbarun-test.cpp src/gbarun.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/gbarun-test.cpp

# the speaker EQ's arithmetic: the profile parser, the filters against reference curves, headroom, stability (tests/run.sh runs it)
tests/eq-test: tests/eq-test.c src/eq/eq.h
	$(CC) $(CFLAGS) -O2 -Wall -Wextra -Wno-unused-function -Isrc -o $@ tests/eq-test.c -lm

# the reader's text: encodings, line ends, a file that isn't text, the wrap (tests/run.sh runs it)
tests/textfile-test: tests/textfile-test.cpp src/textfile.cpp src/textfile.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/textfile-test.cpp src/textfile.cpp

# the JSON reader's strings: \u escapes, surrogate pairs, a bad or cut-off escape refused (tests/run.sh runs it)
tests/json-test: tests/json-test.cpp src/json.cpp src/json.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/json-test.cpp src/json.cpp

# the menu's WAV reader on theme sounds (tests/run.sh runs it)
tests/wav-test: tests/wav-test.cpp src/sound.cpp src/sound.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/wav-test.cpp -lpthread

# theme sound reload through ALSA's file/null plugins (requires ALSA development files)
tests/sound-reload-test: tests/sound-reload-test.cpp src/sound.cpp src/sound.h
	$(CXX) $(CXXFLAGS) -DBANANA_ALSA -Isrc -o $@ tests/sound-reload-test.cpp src/sound.cpp $(shell $(PKG_CONFIG) --cflags --libs alsa) -lpthread

# the menu's language lookup on the shipped translations (tests/run.sh runs it)
tests/lang-test: tests/lang-test.cpp src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/lang-test.cpp src/lang.cpp -lpthread

# settings.conf made whole at the start: a card from before keeps its choices (tests/run.sh runs it)
tests/settings-test: tests/settings-test.cpp src/settings_defaults.cpp src/settings_defaults.h src/settings_storage.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/settings-test.cpp src/settings_defaults.cpp

# which entries are apps for Settings > System > Apps in play time (tests/run.sh runs it)
tests/playtime-test: tests/playtime-test.cpp src/playtime.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/playtime-test.cpp

# a game's play time without the time away: the lid shut, asleep, dark on the charger (tests/run.sh runs it)
tests/away-test: tests/away-test.cpp src/away.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/away-test.cpp

# a failed atomic commit's one retry (blocking, after a delay, with ALLOW_MODESET), its flags and its log lines
# (tests/run.sh runs it)
tests/kms-retry-test: tests/kms-retry-test.cpp src/kms_retry.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/kms-retry-test.cpp

# (the three below link library.cpp, which reads the parental controls and writes the date: parental.cpp and lang.cpp come with it)
# second SD card racing the first library scan (tests/run.sh runs it)
tests/sd2-race-test: tests/sd2-race-test.cpp src/library.cpp src/library.h src/parental.cpp src/parental.h src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/sd2-race-test.cpp src/library.cpp src/parental.cpp src/lang.cpp -lpthread

# PICO-8 cart artwork and cover precedence
tests/pico8-art-test: tests/pico8-art-test.cpp src/library.cpp src/library.h src/parental.cpp src/parental.h src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/pico8-art-test.cpp src/library.cpp src/parental.cpp src/lang.cpp -lpthread
# PortMaster's installed gameinfo artwork and its precedence against gamelist.xml
tests/portmaster-art-test: tests/portmaster-art-test.cpp src/library.cpp src/library.h src/parental.cpp src/parental.h src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/portmaster-art-test.cpp src/library.cpp src/parental.cpp src/lang.cpp -lpthread

# the arcade systems in one tile on the home row (systems.conf's group =); library.cpp with what it reads (parental.cpp,
# lang.cpp)
tests/arcade-tile-test: tests/arcade-tile-test.cpp src/library.cpp src/library.h src/parental.cpp src/parental.h src/lang.cpp src/lang.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/arcade-tile-test.cpp src/library.cpp src/parental.cpp src/lang.cpp -lpthread

install:
	install -D -m 755 banana-ui $(DESTDIR)/usr/bin/banana-ui
	install -D -m 755 banana-leaseshim.so $(DESTDIR)/usr/lib/banana/banana-leaseshim.so
	install -D -m 755 libasound_module_pcm_banana_eq.so $(DESTDIR)/usr/lib/alsa-lib/libasound_module_pcm_banana_eq.so
	# (the speaker EQ's profiles measured for a handheld: <board>.txt, /etc/banana/board's name)
	mkdir -p $(DESTDIR)/usr/share/banana/speaker-eq
	cp -r assets/speaker-eq/. $(DESTDIR)/usr/share/banana/speaker-eq/
	install -D -m 755 banana-scrape $(DESTDIR)/usr/bin/banana-scrape
	install -D -m 755 banana-sync $(DESTDIR)/usr/bin/banana-sync
	install -D -m 755 banana-bshare $(DESTDIR)/usr/bin/banana-bshare
	install -D -m 755 banana-fetch $(DESTDIR)/usr/bin/banana-fetch
	# (Bshare's tile on the shelf: its one entry, systems.conf's [bshare])
	mkdir -p $(DESTDIR)/usr/share/banana/apps/bshare
	touch $(DESTDIR)/usr/share/banana/apps/bshare/Bshare.app
	# (the folders' contents: "cp -r dir dst" into a dst that is there from a build before nests a copy in it, and
	# the files in use were never replaced)
	mkdir -p $(DESTDIR)/usr/share/banana/rnds $(DESTDIR)/usr/share/banana/splash $(DESTDIR)/usr/share/banana/banana
	cp -r assets/rnds/. $(DESTDIR)/usr/share/banana/rnds/
	cp -r assets/splash/. $(DESTDIR)/usr/share/banana/splash/
	cp -r assets/banana/. $(DESTDIR)/usr/share/banana/banana/	# (fonts/: Inter, the Carts theme's)
	# the menu's languages (lang.h): one file each, the menu's and the DS emulators' translations
	mkdir -p $(DESTDIR)/usr/share/banana/lang
	cp -r assets/lang/. $(DESTDIR)/usr/share/banana/lang/
	# the shelf's Files tile: one of the menu's own pages (systems.conf's [files]), its one entry
	mkdir -p $(DESTDIR)/usr/share/banana/apps/files
	touch $(DESTDIR)/usr/share/banana/apps/files/Files.app

clean:
	rm -rf rc-obj
	rm -f tests/kms-retry-test tests/sd2-race-test tests/arcade-tile-test
	rm -f banana-ui banana-leaseshim.so libasound_module_pcm_banana_eq.so banana-scrape banana-sync banana-bshare banana-fetch tests/input-test tests/wav-test tests/eq-test tests/lang-raw-test tests/lang-test tests/complink-test tests/compapp-test tests/soft-base-test tests/ach-test tests/boxart-pick-test tests/gbarun-test tests/settings-test tests/playtime-test tests/away-test
	rm -f tests/pbp-test
	rm -f tests/colors-test

.PHONY: host install clean

# companion apps (src/compapp.*), the app itself played by the test (tests/run.sh runs it)
COMPAPP_SRC = src/compapp.cpp src/soft.cpp
tests/compapp-test: tests/compapp-test.cpp $(COMPAPP_SRC) src/compapp.h src/soft.h src/bcomp.c src/bcomp.h src/bovl.c src/bovl.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/compapp-test.cpp $(COMPAPP_SRC) -x c++ src/bcomp.c src/bovl.c -lpthread

# the companion export's file (tests/run.sh runs it)
tests/complink-test: tests/complink-test.cpp src/complink.cpp src/complink.h src/bcomp.c src/bcomp.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/complink-test.cpp src/complink.cpp -x c++ src/bcomp.c

# the software backend's background copy after invalidate (tests/run.sh runs it)
tests/soft-base-test: tests/soft-base-test.cpp src/soft.cpp src/soft.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ tests/soft-base-test.cpp src/soft.cpp -lpthread
