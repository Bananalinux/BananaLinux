#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace banana
{
	// DRM_MODE_PANEL_ORIENTATION_* numeric values from drm_mode.h.
	constexpr int panelRotation(int orientation)
	{
		return orientation == 1 ? 180 : orientation == 2 ? 270 : orientation == 3 ? 90 : 0;
	}

	struct RotatedPixel { int x, y; };

	struct PanelTouchTransform
	{
		int nativeWidth = 0, nativeHeight = 0;
		int logicalWidth = 0, logicalHeight = 0;
		int rotation = 0;
		int offsetX = 0, offsetY = 0;
	};

	// Convert raw touch coordinates (in native scanout orientation) to the logical frame.
	// Axis inversion is enabled only for devices whose kernel DT applies touchscreen-inverted-*.
	inline void mapTouch(float rawX, float rawY, int minX, int maxX, int minY, int maxY,
		const PanelTouchTransform& t, bool invertAxes, float& x, float& y)
	{
		const float sx = maxX > minX ? (float)t.nativeWidth / (maxX - minX + 1) : 1.0f;
		const float sy = maxY > minY ? (float)t.nativeHeight / (maxY - minY + 1) : 1.0f;
		float nx = (invertAxes ? maxX - rawX : rawX - minX) * sx - t.offsetX;
		float ny = (invertAxes ? maxY - rawY : rawY - minY) * sy - t.offsetY;
		switch (t.rotation)
		{
		case 90: x = ny; y = t.logicalHeight - 1 - nx; break;
		case 180: x = t.logicalWidth - 1 - nx; y = t.logicalHeight - 1 - ny; break;
		case 270: x = t.logicalWidth - 1 - ny; y = nx; break;
		default: x = nx; y = ny; break;
		}
	}

	// Rotate a logical frame clockwise into its panel's native scanout coordinates.
	constexpr RotatedPixel rotatePixel(int rotation, int x, int y, int width, int height)
	{
		switch (rotation)
		{
		case 90: return { height - 1 - y, x };
		case 180: return { width - 1 - x, height - 1 - y };
		case 270: return { y, width - 1 - x };
		default: return { x, y };
		}
	}

	// Copy the part x0,y0 - x1,y1 of a logical frame into a turned panel's buffer, each pixel where rotatePixel puts it.
	// The buffer is uncached: its rows are put together in "rows" (cached, room for TURN_ROWS rows of the longer side)
	// and copied out whole. Written pixel by pixel in the frame's order, every pixel went to another row of the buffer.
	// fix(row, n) corrects a finished row in place (the colour table).
	constexpr int TURN_ROWS = 8;
	template <class Fix>
	inline void copyTurned(int rotation, uint8_t* dst, size_t pitch, int ox, int oy, const uint32_t* src, int width, int height,
		int x0, int y0, int x1, int y1, uint32_t* rows, const Fix& fix)
	{
		auto put = [&](uint32_t* row, int nx, int ny, int n)
		{
			fix(row, n);
			memcpy(dst + (size_t)(ny + oy) * pitch + (size_t)(nx + ox) * 4, row, (size_t)n * 4);
		};
		if (rotation == 180)
		{
			const int n = x1 - x0;
			for (int y = y0; y < y1; y++)
			{
				const uint32_t* s = src + (size_t)y * width;
				for (int i = 0; i < n; i++) rows[i] = s[x1 - 1 - i];
				put(rows, width - x1, height - 1 - y, n);
			}
			return;
		}
		const bool cw = rotation == 90;
		const int n = y1 - y0;
		for (int x = x0; x < x1; x += TURN_ROWS)
		{
			const int c = std::min(TURN_ROWS, x1 - x);
			for (int y = y0; y < y1; y++)
			{
				const uint32_t* s = src + (size_t)y * width + x;
				uint32_t* to = rows + (cw ? y1 - 1 - y : y - y0);
				for (int k = 0; k < c; k++) to[(size_t)k * n] = s[k];
			}
			for (int k = 0; k < c; k++) put(rows + (size_t)k * n, cw ? height - y1 : y0, cw ? x + k : width - 1 - x - k, n);
		}
	}
}
