#include "kms_transform.h"
#include <cstdio>
#include <vector>
using namespace banana;

static int fails;
static void check(bool ok, const char* what)
{
	if (!ok) { fprintf(stderr, "FAIL %s\n", what); fails++; }
}

int main()
{
	check(panelRotation(0) == 0, "normal panel stays unrotated");
	check(panelRotation(1) == 180, "bottom-up orientation rotates 180 degrees");
	check(panelRotation(2) == 270, "left-up orientation rotates image clockwise 270 degrees");
	check(panelRotation(3) == 90, "right-up orientation rotates image clockwise 90 degrees");
	check(panelRotation(-1) == 0, "unknown orientation stays unrotated");

	// A non-square 2x3 frame makes the two quarter-turn directions distinguishable.
	RotatedPixel p = rotatePixel(90, 0, 0, 2, 3);
	check(p.x == 2 && p.y == 0, "clockwise 90 maps top-left to top-right of the 3x2 output");
	p = rotatePixel(90, 1, 2, 2, 3);
	check(p.x == 0 && p.y == 1, "clockwise 90 maps bottom-right to bottom-left");
	p = rotatePixel(270, 0, 0, 2, 3);
	check(p.x == 0 && p.y == 1, "clockwise 270 maps top-left to bottom-left of the 3x2 output");
	p = rotatePixel(270, 1, 2, 2, 3);
	check(p.x == 2 && p.y == 0, "clockwise 270 maps bottom-right to top-right");
	p = rotatePixel(180, 0, 0, 2, 3);
	check(p.x == 1 && p.y == 2, "180 maps opposite corners");
	p = rotatePixel(0, 1, 2, 2, 3);
	check(p.x == 1 && p.y == 2, "normal preserves coordinates");

	float x, y;
	PanelTouchTransform top{ 720, 1200, 720, 960, 0, 0, 120 };
	// DT inverts both raw axes; the top panel's 1200-line scanout is centred around the 960-line logical frame.
	mapTouch(519, 1079, 0, 719, 0, 1199, top, true, x, y);
	check(x == 200 && y == 0, "DDS top maps inverted raw coordinates through centered scanout margin");
	mapTouch(519, 1149, 0, 719, 0, 1199, top, true, x, y);
	check(x == 200 && y == -70, "DDS top margin remains outside the logical frame");
	PanelTouchTransform bottom{ 720, 960, 720, 960, 0, 0, 0 };
	mapTouch(519, 659, 0, 719, 0, 959, bottom, true, x, y);
	check(x == 200 && y == 300, "DDS bottom removes DT inverted axes without a margin");
	PanelTouchTransform identity{ 640, 480, 640, 480, 0, 0, 0 };
	mapTouch(100, 200, 0, 639, 0, 479, identity, false, x, y);
	check(x == 100 && y == 200, "non-DDS normal touch preserves existing coordinate mapping");
	PanelTouchTransform rotated{ 3, 2, 2, 3, panelRotation(3), 0, 0 };
	mapTouch(2, 0, 0, 2, 0, 1, rotated, false, x, y);
	check(x == 0 && y == 0, "touch inverse follows actual right-up clockwise quarter-turn");
	// the copy into a turned buffer: every pixel of the part where rotatePixel puts it, nothing written outside it
	{
		const int W = 21, H = 13, MARGIN = 3;
		std::vector<uint32_t> src(W * H), rows(TURN_ROWS * W);
		for (int i = 0; i < W * H; i++) src[i] = 0x1000u + i;
		const int parts[][4] = { { 0, 0, W, H }, { 0, 0, 1, 1 }, { W - 1, H - 1, W, H }, { 2, 3, 19, 11 }, { 5, 0, 13, H }, { 0, 4, W, 5 } };
		for (int rot : { 90, 180, 270 })
			for (auto& d : parts)
			{
				const int nw = rot == 180 ? W : H, nh = rot == 180 ? H : W, stride = nw + 2 * MARGIN + 5;
				std::vector<uint32_t> want((size_t)stride * (nh + 2 * MARGIN), 7), got = want;
				for (int y = d[1]; y < d[3]; y++)
					for (int x = d[0]; x < d[2]; x++)
					{
						const RotatedPixel q = rotatePixel(rot, x, y, W, H);
						want[(size_t)(q.y + MARGIN) * stride + q.x + MARGIN] = src[y * W + x] ^ 0xff00;
					}
				copyTurned(rot, reinterpret_cast<uint8_t*>(got.data()), (size_t)stride * 4, MARGIN, MARGIN, src.data(), W, H,
					d[0], d[1], d[2], d[3], rows.data(), [](uint32_t* r, int n) { for (int i = 0; i < n; i++) r[i] ^= 0xff00; });
				check(got == want, "turned copy: the same picture as rotatePixel's");
			}
	}
	if (fails) return 1;
	puts("kms-transform-test: ok");
	return 0;
}
