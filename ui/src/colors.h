#pragma once
// Screen colours (#N3, #74): each panel has its own correction. On RK3568, VP0's cube and VP1's
// shared gamma table persist in DRM state. Older kernels need software correction on the menu's panel.
// Per channel out = black + (1 - black) * gain * brightness * in^gamma.
// Kept in banana/screen-colors.conf: target = top | bottom | both (the screen the page's values change), top.red ..
// top.black and bottom.red .. bottom.black; and, for an older BananaOS that corrects one screen, screen = top | bottom
// | none with red .. black (read when the file has no top. or bottom. keys: a file from before #74).
#include <cstdint>
#include <string>

namespace banana
{
	struct ScreenColors
	{
		// one screen's correction
		struct Cal
		{
			float red = 1, green = 1, blue = 1, gamma = 1, bright = 1, black = 0;
			bool neutral() const { return red == 1 && green == 1 && blue == 1 && gamma == 1 && bright == 1 && black == 0; }
			bool operator==(const Cal& o) const { return red == o.red && green == o.green && blue == o.blue && gamma == o.gamma && bright == o.bright && black == o.black; }
			bool operator!=(const Cal& o) const { return !(*this == o); }
			// a channel (0 red, 1 green, 2 blue) through the curve, in and out 0..1
			float apply(int ch, float in) const;
			// an 0xAARRGGBB colour through it
			uint32_t apply(uint32_t argb) const;
		};
		enum { TOP = 0, BOTTOM = 1, BOTH = 2 };
		Cal cal[2];			// cal[0] the top's, cal[1] the bottom's: each kept whatever the page adjusts
		int target = BOTTOM;	// the screen the page's values change (the bottom first, as before #74)
		bool neutral() const { return cal[0].neutral() && cal[1].neutral(); }
		bool corrected(int s) const { return s >= 0 && s < 2 && !cal[s].neutral(); }
		// the screen the one colour table goes on, -1 for none: the one corrected; with both, prefer (the panel a game
		// is leased while one is: RetroArch's screen through the table, the menu's game panel beside it in software)
		int tableScreen(int prefer = 0) const;
		static ScreenColors load(const std::string& path);
		bool save(const std::string& path) const;
	};

	// a screen's correction done in software on what banana-ui draws (XRGB8888), for the screen without the table:
	// apply() rounded to 8 bits per channel, looked up
	struct ColorTable
	{
		uint8_t lut[3][256];
		void build(const ScreenColors::Cal& c);
		uint32_t map(uint32_t c) const
		{
			return (c & 0xff000000) | (uint32_t)lut[0][(c >> 16) & 255] << 16 | (uint32_t)lut[1][(c >> 8) & 255] << 8 | lut[2][c & 255];
		}
		void row(uint32_t* dst, const uint32_t* src, int n) const { for (int i = 0; i < n; i++) dst[i] = map(src[i]); }
	};
}
