// SPDX-License-Identifier: GPL-2.0-only
#include <assert.h>
#include <stdint.h>
#include <string.h>

struct drm_color_lut { uint16_t red, green, blue, reserved; };
#define drm_color_lut_extract(v, bits) ((v) >> (16 - (bits)))
#include "rgds-cubic.h"

int main(void)
{
	struct drm_color_lut lut[RGDS_STOPS];
	unsigned int bank[RGDS_BANK_SIZE / 4];
	unsigned int i;

	for (i = 0; i < RGDS_STOPS; i++) {
		lut[i].red = (0x123 + i * 350) << 4;
		lut[i].green = (0xfff - i * 414) << 4;
		lut[i].blue = (0x789 + i * 213) << 4;
	}
	memset(bank, 0xff, sizeof(bank));
	rgds_pack_cube(bank, lut);
	for (i = 0; i < RGDS_NODES; i++) {
		unsigned int *p = &bank[i / 2 * 4];
		uint64_t rgb = i & 1 ? (p[1] >> 4) | ((uint64_t)p[2] << 28) :
			p[0] | ((uint64_t)(p[1] & 15) << 32);

		assert((rgb & 4095) == (uint64_t)(lut[i % 9].red >> 4));
		assert(((rgb >> 12) & 4095) == (uint64_t)(lut[i / 9 % 9].green >> 4));
		assert((rgb >> 24) == (uint64_t)(lut[i / 81].blue >> 4));
		assert(!p[3]);
	}
	assert(!(bank[364 * 4 + 1] >> 4) && !bank[364 * 4 + 2]);
	return 0;
}
