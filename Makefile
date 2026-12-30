# Banana: a light Linux for the Anbernic RG DS and RG DS Plus.
#
#   make rgds          the RG DS's SD card image        -> output/rgds/images/banana-rgds.img.gz
#   make rgds-plus     the RG DS Plus's SD card image   -> output/rgds-plus/images/banana-rgds-plus.img.gz
#   make both          build rgds-plus once, then assemble both rgds-plus and rgds images from it
#   make universal     one card for both                -> output/universal/images/banana-universal.img.gz
#   make rgdds         the RG DDS (SM7675) dev image    -> output/rgdds/images/banana-rgdds.img.gz
#   make ui            banana-ui for this computer (headless renders, no panels needed), and its helpers when their
#                      libraries are there (banana-fetch: libcurl, libssh2, OpenSSL; libsmb2 too, or it has no SMB)
#   make test          renders the menu headless from a test library and checks it (needs ImageMagick), then the
#                      helpers' own checks (banana-fetch's: archives, the session, the runner; 7zz for 7z and RAR)
#                      and Activity's history (store/apps/activity/tests)
#   make fuzz          the readers of the card's files fuzzed (needs clang; FUZZ_SECONDS each, 60 by default)
#   make theme-studio  the layout-theme editor's tests (the expression port, the preview server, the schema)
#   make theme-studio-desktop  the PySide6 designer's smoke test
#   make menuconfig-rgds / linux-menuconfig-rgds ...   any Buildroot target, per board
#   make help          this list (a bare `make` too)
#   JOBS=N             compilers at once, for the images and `make ui` (by default from the CPUs and the memory). Not
#                      -j1 or MAKEFLAGS=-j1 for an image: Buildroot then builds each package one file at a time
#
# The first image build downloads Buildroot (below) and everything it builds: expect an hour or more.
BUILDROOT_VERSION = 2026.02.3
# Optional shared root for Buildroot checkout, outputs, downloads and ccache
# (e.g. BANANA_BUILD_ROOT=/mnt/storage/banana-build to keep large build trees off /).
ifdef BANANA_BUILD_ROOT
BUILDROOT_DIR ?= $(BANANA_BUILD_ROOT)/buildroot-$(BUILDROOT_VERSION)
OUT ?= $(BANANA_BUILD_ROOT)/out
BR2_DL_DIR ?= $(BANANA_BUILD_ROOT)/dl
BR2_CCACHE_DIR ?= $(BANANA_BUILD_ROOT)/ccache
export BR2_DL_DIR BR2_CCACHE_DIR
else
BUILDROOT_DIR ?= $(CURDIR)/.buildroot
OUT ?= $(CURDIR)/output
endif
ROCKNIXDS_STORE ?=	# (the Store's test: a rocknixds-store checkout with BananaOS's patches)
BOARDS = rgds rgds-plus universal rgdds
# how many compilers at once: one per CPU, and no more than one per 2 GiB of memory (rounded up). On a 12-thread laptop
# with 16 GB, 8 built banana-ui and a part of the kernel as fast as Buildroot's 13 and needed a third less memory
JOBS ?= $(shell c=$$(nproc 2>/dev/null || echo 1); m=$$(awk '/^MemTotal:/ { print int(($$2 + 2097151) / 2097152) }' /proc/meminfo 2>/dev/null); \
	[ "$${m:-0}" -ge 1 ] && [ "$$m" -lt "$$c" ] && c=$$m; echo $$c)
UI_MAKE_JOBS = $(if $(filter -j%,$(MAKEFLAGS)),,-j$(JOBS))
# the image's, the first of these that is there: BR2_JLEVEL=N, make -jN, JOBS=N, the board's .config (menuconfig's
# "Number of jobs", unless 0), the number above
IMAGE_JOBS = $(if $(filter command,$(origin BR2_JLEVEL)),,$(addprefix BR2_JLEVEL=,$(or \
	$(patsubst -j%,%,$(filter -j%,$(MAKEFLAGS))),$(if $(and $(filter file,$(origin JOBS)),\
	$(shell grep -s '^BR2_JLEVEL=[1-9]' $(OUT)/$(1)/.config)),,$(JOBS)))))

# the comment this file starts with (a bare `make` used to take the first rule below: a Buildroot clone and no more)
.DEFAULT_GOAL := help
help:
	@sed -n '/^#/!q; s/^# \{0,1\}//p' $(firstword $(MAKEFILE_LIST))

$(BUILDROOT_DIR)/Makefile:
	git clone --depth 1 --branch $(BUILDROOT_VERSION) https://github.com/buildroot/buildroot $(BUILDROOT_DIR)

# Buildroot remembers its external tree. Check before even regenerating the config: an old output can otherwise
# silently build another checkout, or mix its installed files with ours.
define board
.PHONY: check-output-$(1)
check-output-$(1):
	@if test -f "$(OUT)/$(1)/.br2-external.mk" && ! grep -Fxq \
		"export BR2_EXTERNAL_BANANA_PATH = $(realpath buildroot)" "$(OUT)/$(1)/.br2-external.mk"; then \
		echo "$(OUT)/$(1) belongs to another external tree; choose a separate OUT= directory" >&2; exit 1; \
	fi

$(OUT)/$(1)/.config: $(BUILDROOT_DIR)/Makefile buildroot/configs/banana_$(subst -,_,$(1))_defconfig | check-output-$(1)
	$(MAKE) -C $(BUILDROOT_DIR) O=$(OUT)/$(1) BR2_EXTERNAL=$(realpath buildroot) banana_$(subst -,_,$(1))_defconfig

$(1): $(OUT)/$(1)/.config
	$(MAKE) -C $(OUT)/$(1) $$(call IMAGE_JOBS,$(1))

%-$(1): $(OUT)/$(1)/.config
	$(MAKE) -C $(OUT)/$(1) $$(call IMAGE_JOBS,$(1)) $$*
endef
$(foreach b,$(BOARDS),$(eval $(call board,$(b))))

ui:
	$(MAKE) $(UI_MAKE_JOBS) -C ui host
	@if pkg-config --exists libcurl libcrypto; then $(MAKE) $(UI_MAKE_JOBS) -C ui banana-bshare; \
	else echo "banana-bshare not built (libcurl's and OpenSSL's dev packages): Bshare's tests are skipped"; fi
	@if pkg-config --exists libcurl libssh2 libssl libcrypto zlib; then \
		$(MAKE) $(UI_MAKE_JOBS) -C ui banana-fetch SMB=$$(pkg-config --exists libsmb2 && echo 1 || echo 0); \
	else echo "banana-fetch not built (libcurl's, libssh2's and OpenSSL's dev packages): Files' servers' tests are skipped"; fi

test: ui
	ui/tests/run.sh
	@sh store/apps/randomizer/tests/run.sh
	@if [ -x ui/banana-bshare ]; then sh ui/tests/bshare-test.sh; fi
	@sh system/tests/wifi-busy-test.sh
	@if [ -x ui/banana-fetch ]; then sh ui/tests/fetch-test.sh; fi
	sh store/apps/activity/tests/sync-test.sh
	@python3 -I store/check-catalog.py
	@if [ -n "$(ROCKNIXDS_STORE)" ]; then python3 store/test-banana.py "$(ROCKNIXDS_STORE)"; else echo "store test skipped (set ROCKNIXDS_STORE to a rocknixds-store checkout)"; fi

# ui/fuzz: themes, expressions, zips, DS ROM banners, Banana's own files on the card, the DS Pokémon companion's ROM
# reader, the game companions' definitions and the GBA Pokémon ROM readers, under libFuzzer, ASan and UBSan
fuzz:
	sh ui/fuzz/run.sh

# tools/theme-studio: the layout-theme editor's tests (expr.js vs ui/src/expr.cpp, the preview server, the schema)
theme-studio: ui
	sh tools/theme-studio/tests/run.sh

# the PySide6 designer's headless smoke test (needs PySide6)
theme-studio-desktop:
	python3 tools/theme-studio-desktop/tests/smoke.py

clean:
	rm -rf $(OUT)
	$(MAKE) -C ui clean

both: rgds-plus
	sh tools/assemble-board.sh $(OUT)/rgds-plus $(OUT)/rgds rgds

.PHONY: $(BOARDS) both help ui test fuzz theme-studio theme-studio-desktop clean
