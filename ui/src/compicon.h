#pragma once
// banana-ui: the companion's icon, on the game panel's menu while a companion app has pages for the game
// (settings_gamepanel.cpp): the accent plate with a cream lip in the panel's top-right corner, a page glyph, and the red
// badge with the count over the plate's inner corner when badge > 0. Straight RGBA at scale k (CSS px -> device px).
#include "../rnds/RndsUI.h"
#include <string>

namespace banana
{
	// assets: the theme's folder (the badge's font, <assets>/fonts)
	rnds::Bitmap companionIcon(const std::string& assets, float k, int badge);
}
