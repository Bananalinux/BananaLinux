// banana-ui: the companion's icon (compicon.h).
#include "compicon.h"
#include <algorithm>
#include <cmath>

namespace banana
{
	using rnds::Bitmap;
	using rnds::Color;

	static Bitmap box(int w, int h, float radius, Color bg, float border = 0, Color edge = Color(), int* ox = nullptr, int* oy = nullptr,
		const std::vector<rnds::Shadow>& shadows = {})
	{
		rnds::BoxStyle st;
		st.radius = radius;
		st.bg = bg;
		st.border = border;
		st.borderColor = edge;
		st.shadows = shadows;
		rnds::PaintedBox pb = rnds::paintBox(st, w, h);
		if (ox) *ox = pb.originX;
		if (oy) *oy = pb.originY;
		return pb.bmp;
	}

	// the badge's count in white, centred on bx, by, B x B
	static void count(Bitmap& pic, const std::string& assets, float k, int badge, int bx, int by, int B)
	{
		const float size = badge > 9 ? 12 : 15;
		rnds::TextStyle st;
		st.font = rnds::Font::load(assets + "/fonts/PixelifySans-Medium.ttf");
		st.size = size;
		if (!st.font) return;
		const rnds::TextLine l = rnds::layoutLine(rnds::utf8to32(badge > 9 ? "9+" : std::to_string(badge)), st);
		const rnds::TextBitmap tb = rnds::renderLine(l, st, k, st.font->ascent(size));
		if (tb.bmp.empty()) return;
		Bitmap t;	// (its coverage, A8, as white with that alpha)
		t.w = tb.bmp.w;
		t.h = tb.bmp.h;
		t.px.assign((size_t)t.w * t.h * 4, 255);
		for (size_t i = 0; i < (size_t)t.w * t.h; i++) t.px[i * 4 + 3] = tb.bmp.px[i];
		const float high = (st.font->ascent(size) + st.font->descent(size)) * k;
		rnds::blit(pic, t, bx + (int)std::lround((B - l.width * k) / 2) - tb.padX, by + (int)std::lround((B - high) / 2) - tb.padY);
	}

	Bitmap companionIcon(const std::string& assets, float k, int badge)
	{
		// the plate in the corner itself, the badge over its inner corner (down and left), so it never hangs off the panel
		const int S = (int)std::lround(44 * k), O = (int)std::lround(9 * k), D = (int)std::lround(3 * k);
		Bitmap pic;
		pic.w = O + S;
		pic.h = S + std::max(O, D);
		pic.px.assign((size_t)pic.w * pic.h * 4, 0);
		const Color cream(236 / 255.0f, 228 / 255.0f, 210 / 255.0f, 1), ink = Color::hex(0x1c1b21);
		int ox, oy;
		// the plate: the theme's accent, see-through, a cream lip, a drop under it
		Color edge = cream;
		edge.a = 0.86f;
		const Bitmap b = box(S, S, 10 * k, Color::hex(rnds::accent.base, 0.75f), std::max(1.0f, std::round(3 * k)), edge, &ox, &oy,
			{ rnds::Shadow{ 0, (float)D, 0, Color(12 / 255.0f, 11 / 255.0f, 15 / 255.0f, 0.6f), false } });
		rnds::blit(pic, b, O - ox, -oy);
		// the glyph: two pages, the front one with three lines
		Color back = ink, page = cream;
		back.a = 0.9f;
		page.a = 0.94f;
		const int pw = (int)std::lround(18 * k), ph = (int)std::lround(22 * k);
		rnds::blit(pic, box(pw, ph, 0, back), O + (int)std::lround(12 * k), (int)std::lround(10 * k));
		rnds::blit(pic, box(pw, ph, 0, page), O + (int)std::lround(16 * k), (int)std::lround(14 * k));
		for (int i = 0; i < 3; i++)
			rnds::blit(pic, box((int)std::lround(12 * k), std::max(1, (int)std::lround(2 * k)), 0, ink),
				O + (int)std::lround(19 * k), (int)std::lround((19 + 5 * i) * k));
		if (badge > 0)
		{
			const int B = (int)std::lround(22 * k), by = S + O - B;
			rnds::blit(pic, box(B, B, B / 2.0f, Color::hex(0xe8574d), std::max(1.0f, std::round(2 * k)), cream), 0, by);
			count(pic, assets, k, badge, 0, by, B);
		}
		return pic;
	}
}
