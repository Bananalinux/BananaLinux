/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef RGDS_CUBIC_H
#define RGDS_CUBIC_H

/* RK3568 TRM 13.3.9: 9^3 nodes, two RGB444 (12 bits per component)
 * samples per 128-bit fetch, red in the low bits. Expand three independent
 * transfer curves into the trilinear grid. Zero-pad the last half pair.
 */
#define RGDS_STOPS 9
#define RGDS_NODES (RGDS_STOPS * RGDS_STOPS * RGDS_STOPS)
#define RGDS_BANK_SIZE 8192

static inline void rgds_pack_cube(unsigned int *out, const struct drm_color_lut *lut)
{
	unsigned int i;

	for (i = 0; i < RGDS_NODES; i++) {
		unsigned int r = drm_color_lut_extract(lut[i % RGDS_STOPS].red, 12);
		unsigned int g = drm_color_lut_extract(lut[i / RGDS_STOPS % RGDS_STOPS].green, 12);
		unsigned int b = drm_color_lut_extract(lut[i / (RGDS_STOPS * RGDS_STOPS)].blue, 12);

		if (!(i & 1)) {
			out[0] = r | (g << 12) | (b << 24);
			out[1] = b >> 8;
			out[2] = 0;
			out[3] = 0;
		} else {
			out[1] |= (r << 4) | (g << 16) | (b << 28);
			out[2] = b >> 4;
			out += 4;
		}
	}
}
#endif
