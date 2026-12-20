#pragma once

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
}
