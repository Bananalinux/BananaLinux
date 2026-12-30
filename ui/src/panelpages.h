#pragma once
// banana-ui: what the game panel shows a companion's pages through (settings_gamepanel.cpp): the built-in GBA Pokémon
// companion's (gba/panel.h), or an installed companion app's picture (compapp.h). The panel switches between them and
// its own menu the same way for both: the icon in the top-right corner, a Companion button, F for the menu.
#include <string>

namespace banana
{
	class PanelPages
	{
	public:
		virtual ~PanelPages() {}
		virtual bool active() const = 0;			// there is a companion for this game
		virtual bool pagesShown() const = 0;		// its pages are on the panel (else the menu's tiles)
		virtual bool update(double nowMs) = 0;		// each turn of the menu's loop. True: draw again
		virtual void draw() = 0;					// the pages, within the frame the caller began
		virtual void touch(bool down, int x, int y, double nowMs) = 0;	// (device px; with the pages shown)
		virtual void touchMove(int x, int y, double nowMs) = 0;
		virtual void showMenu() = 0;
		virtual void toggle(double nowMs) = 0;
		virtual int badge() const = 0;				// the icon's red count
		virtual std::string view() const = 0;		// (tests) "pages:<page>", "game" (the menu) or "" without a companion
	};
}
