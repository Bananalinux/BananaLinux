#pragma once
// banana-ui: both panels through KMS, with no compositor and no GPU. Each panel gets two dumb scanout buffers;
// present() copies the part that changed into the hidden one and flips to it on the next vblank.
#include <cstdint>
#include <string>
#include "colors.h"
#include "kms_transform.h"

namespace banana
{
	// a rectangle of a screen that changed: [x0, x1) x [y0, y1)
	struct Damage
	{
		int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		bool empty() const { return x0 >= x1 || y0 >= y1; }
		void add(const Damage& o)
		{
			if (o.empty()) return;
			if (empty()) { *this = o; return; }
			x0 = x0 < o.x0 ? x0 : o.x0; y0 = y0 < o.y0 ? y0 : o.y0;
			x1 = x1 > o.x1 ? x1 : o.x1; y1 = y1 > o.y1 ? y1 : o.y1;
		}
	};

	class Display
	{
	public:
		~Display() { close(); }
		// the first DRM device with two connected panels of top's connector type; top is the connector shown as the
		// top screen ("DSI-2" on the handheld; "Virtual-2" on QEMU's virtio GPU, see tools/qemu-boot.sh)
		bool open(const std::string& top, std::string& err);
		// the boot's early light-up (banana-ui --panels-on, from rcS's first lines): both panels powered up while the
		// rest of the boot runs; the master given up as soon as the modesets are queued, so the menu's own open() takes the
		// display over at once (the panels lit, no second power-up) whenever it comes
		bool handOver = false;
		void close();
		bool isOpen() const { return fd >= 0; }
		// screen s's frame as the user sees it (upright): its own width (the RG DDS's top is wider than its bottom),
		// both the same height
		int width(int s) const { return SW[s]; }
		int height() const { return H; }
		// the width both screens have (the narrower one's): the 4:3 frame the menus are laid out in, centred on a wider
		// screen. Touch is mapped into it (touchTransform)
		int contentWidth() const { return W; }
		PanelTouchTransform touchTransform(int screen) const
		{
			const Panel& pn = p[screen];
			const bool turned = pn.rot == 90 || pn.rot == 270;
			return { pn.mw, pn.mh, W, H, pn.rot,
				(pn.mw - (turned ? H : W)) / 2, (pn.mh - (turned ? W : H)) / 2 };
		}
		int pollFd() const { return fd; }
		bool flipPending() const { return pending > 0; }
		bool masterAtOpen = false;	// the master was had at open() (else another program still held it after the wait)
		int failedFlips = 0, failedSets = 0;	// page flips refused, and of those not put up by a modeset either (no master)
		// the composed screens (screen s: rows of width(s) words) and what changed on each since the last present
		bool present(const uint32_t* const screens[2], const Damage dmg[2]);
		void handleEvents();	// the flip events from pollFd()
		// after a resume or a lost master: show the current buffers again
		void restore();
		// after a game: the panels the menu owns (not a leased one) blacked at once, both buffers zeroed, the first
		// modeset up, front and pending reset. Whatever a game left on a panel (its last frame, a panel whose flip was
		// refused on the way back) is gone before the menu draws over it, so the launcher never shows stale game UI.
		void blank();
		// screen s's panel (its connector, CRTC and primary plane) leased to a program that draws on it itself (a
		// RetroArch game while the menu keeps the other panel for the game panel): the lease's fd, which is that
		// program's DRM device, or -1. present() and restore() leave the screen alone until close().
		int lease(int s);
		int leasedScreen() const { return leased; }
		// the DRM device this display opened (the RG DS's /dev/dri/card0, the RG DDS's /dev/dri/card1): the path a
		// program that draws through a lease of this display opens (banana-leaseshim.so, BANANA_DRM_LEASE_DEV)
		const std::string& devicePath() const { return devPath; }
		// the display controller's interrupt storm (VOP2 POST_BUF_EMPTY, a panel's scanout underflowing ~100k times a
		// second, seen after RetroArch's leased panel was given back): measured over 200 ms, and when it storms both
		// CRTCs are switched off and on again, the one thing that ends it. The rate after, or -1 when it was calm.
		long stormCheck();
		// the interrupts so far, for a cheap look every few seconds (-1: unknown)
		static long long vopIrqCount();
		// the screen colours (colors.h): the one table (GAMMA_LUT) on c.tableScreen()'s CRTC and none on the other; a
		// second screen corrected is corrected in present() instead. Neutral values: none on either. Kept, so a lease
		// takes the table to the game's screen. "" when it took, else what the kernel said
		std::string setColors(const ScreenColors& c);

	private:
		struct Buf { uint32_t handle = 0, fb = 0, pitch = 0; uint64_t size = 0; uint8_t* map = nullptr; };
		// mw, mh: the panel's own mode (its scanout buffer's size); rot: the clockwise rotation (0, 90, 180, 270) the
		// logical frame is written with, from the connector's panel orientation (a panel mounted turned in the device)
		struct Panel { uint32_t conn = 0, crtc = 0; std::string connName; uint8_t mode[68]; int mw = 0, mh = 0, rot = 0; Buf buf[2]; int front = 0; Damage missed[2]; int setFails = 0; };
		int fd = -1, W = 0, H = 0, pending = 0, leased = -1;
		std::string devPath;	// the card open() chose
		int SW[2] = { 0, 0 };	// each screen's own upright width (W: the narrower)
		// the screen colours asked for, and the screen whose frames present() corrects (the second one corrected: #74)
		ScreenColors colors;
		int softScreen = -1;
		ColorTable softTable;
		std::string applyColors(int prefer);
		int lightWaiting = 0;	// lightBoth's flips still to come (a member: an event late past its wait lands here)
		Panel p[2];
		bool makeBuf(Buf& b, int w, int h);
		bool lightBoth();
		bool setCrtc(int s, uint32_t fb, const char* op);
		void freeBuf(Buf& b);
	};
}
