#include "settings.h"
#include "settings_draw.h"
#include <fstream>
#include <unistd.h>

namespace banana
{
	using rnds::Color;
	using namespace gamepad;

	namespace
	{
		constexpr const char* helper = "/usr/libexec/banana/gamepad-calibration";
		constexpr const char* driver = "/sys/bus/platform/devices/rocknix-singleadc-joypad/";
		constexpr int sampleMs = 45;
		constexpr int rowY = 101, rowPitch = 51, rowH = 43;
		enum Row { Range, Directions, LeftDeadzone, RightDeadzone, Save, Reset, End };
		constexpr const char* names[] = {
			"Center and range", "Fine-tune directions", "Left stick deadzone",
			"Right stick deadzone", "Save and apply", "Restore automatic calibration"
		};
		constexpr const char* directions[] = {
			"Right", "Down-right", "Down", "Down-left", "Left", "Up-left", "Up", "Up-right"
		};

		bool sample(Axes& axes, int sticks)
		{
			std::ifstream in(std::string(driver) + "joystick_raw");
			return readRaw(in, axes, sticks);
		}
	}

	void Settings::openStickCalibration()
	{
		page = STICKCAL;
		stickPage = SC_OPTIONS;
		stickRow = Range;
		stickNext = 0;
		stickNotice.clear();
		stickProfile = {};
		stickSaved = false;
		stickReady = false;
		stickHasRaw = false;
		stickDirty = false;
		stickCount = 0;
		// This node comes from the built-in driver and its board model, not the
		// four evdev axes it exposes on both consoles or any external pad.
		std::ifstream count(std::string(driver) + "joystick_sticks");
		std::ifstream version(std::string(driver) + "joystick_profile_version");
		std::ifstream profile(std::string(driver) + "joystick_profile");
		int v = 0;
		const int n = readSticks(count);
		if (!n || !(version >> v) || v != kProfileVersion || access(helper, X_OK) != 0 ||
		    !Profile::read(profile, stickProfile, stickSaved, n)) return;
		stickCount = n;
		stickReady = stickSaved;
		stickHasRaw = sample(stickRaw, n);
	}

	void Settings::applyStickCalibration(bool reset)
	{
		// Values are formatted only from bounded integers, never profile text read
		// from disk or user input. Use the same async runner as other Settings tasks.
		stickApplyReset = reset;
		stickPage = SC_WRITING;
		stickJob.start(std::string(helper) + " save '" + (reset ? "0" : stickProfile.serialize()) +
		               "' >/dev/null && printf ok");
	}

	bool Settings::updateStickCalibration(double t)
	{
		if (stickPage == SC_WRITING) {
			std::string result;
			if (!stickJob.take(result)) return false;
			const bool reset = stickApplyReset;
			if (result == "ok") {
				openStickCalibration();
				stickNotice = reset ? "Automatic calibration restored." : "Calibration saved.";
			} else {
				stickPage = SC_OPTIONS;
				stickNotice = "Could not save calibration.";
			}
			return true;
		}
		if (!stickCount || t < stickNext) return false;
		stickNext = t + sampleMs;
		const Axes previous = stickRaw;
		const bool wasRaw = stickHasRaw;
		stickHasRaw = sample(stickRaw, stickCount);
		if (!stickHasRaw) {
			if (stickPage == SC_CENTER || stickPage == SC_RANGE || stickPage == SC_DIRECTION) {
				stickPage = SC_OPTIONS;
				stickNotice = "Stick input was lost. Start the capture again.";
				return true;
			}
			return wasRaw;
		}
		if (stickPage == SC_CENTER) {
			stickCapture.add(stickRaw, stickCount);
			if (stickCapture.count == kCenterSamples) {
				if (stickCapture.stable(stickCount)) {
					stickCenter = stickCapture.center();
					stickPage = SC_RANGE;
				} else {
					stickNotice = "The stick moved. Leave it still and try again.";
					stickPage = SC_OPTIONS;
				}
				stickCapture = {};
			}
			return true;
		}
		if (stickPage == SC_RANGE) {
			stickCapture.add(stickRaw, stickCount);
		} else if (stickPage == SC_DIRECTION) {
			const int before = stickDirection.count;
			stickDirection.add(stickProfile.normalized(stickRaw, stickPick), stickStep);
			if (before != stickDirection.count) return true;
		}
		return !wasRaw || previous != stickRaw;
	}

	Settings::Result Settings::pressStickCalibration(Key k)
	{
		if (stickPage == SC_WRITING) return NONE;
		if (k == Key::B) {
			if (stickPage == SC_OPTIONS) page = LIST;
			else stickPage = SC_OPTIONS;
			stickNotice.clear();
			return MOVED;
		}
		if (!stickCount || !stickHasRaw) return NONE;
		if (stickPage == SC_CENTER) return NONE;
		if (stickPage == SC_RANGE && k == Key::A) {
			if (!stickCapture.range(stickProfile, stickCenter, stickCount)) {
				stickNotice = stickCount == 1 ? "Move the stick all the way in every direction." :
				             "Move both sticks all the way in every direction.";
				return MOVED;
			}
			stickReady = stickDirty = true;
			stickPage = SC_OPTIONS;
			stickRow = Save;
			stickNotice = "Review the preview, then save to apply.";
			return MOVED;
		}
		if (stickPage == SC_PICK_DIRECTION) {
			if (k == Key::LEFT || k == Key::RIGHT) {
				stickPick = k == Key::RIGHT;
				return MOVED;
			}
			if (k != Key::A) return NONE;
			startStickDirections();
			return MOVED;
		}
		if (stickPage == SC_DIRECTION && k == Key::A) {
			const int radius = stickDirection.estimate();
			if (!radius) return NONE;
			stickReach[stickStep++] = radius;
			stickDirection = {};
			if (stickStep == kDirections) {
				stickProfile.reach[stickPick] = stickReach;
				stickDirty = true;
				stickPage = SC_OPTIONS;
				stickRow = Save;
				stickNotice = "Review the preview, then save to apply.";
			}
			return MOVED;
		}
		if ((stickPage == SC_CONFIRM_SAVE || stickPage == SC_CONFIRM_RESET) && k == Key::A) {
			const bool reset = stickPage == SC_CONFIRM_RESET;
			if (reset ? stickSaved : stickReady && stickDirty && stickProfile.valid(stickCount))
				applyStickCalibration(reset);
			return MOVED;
		}
		if (stickPage != SC_OPTIONS) return NONE;
		if (k == Key::UP || k == Key::DOWN) {
			do { stickRow = (stickRow + (k == Key::UP ? End - 1 : 1)) % End; }
			while (stickCount == 1 && stickRow == RightDeadzone);
			return MOVED;
		}
		// (Left and Right as on every other row with arrows; L and R as well)
		const bool less = k == Key::L || k == Key::LEFT, more = k == Key::R || k == Key::RIGHT;
		if ((less || more) && stickReady &&
		    (stickRow == LeftDeadzone || stickRow == RightDeadzone)) {
			int& dead = stickProfile.dead[stickRow - LeftDeadzone];
			const int value = std::clamp(dead + (less ? -1 : 1), 0, kMaxDead);
			stickDirty |= value != dead;
			dead = value;
			return MOVED;
		}
		if (k != Key::A) return NONE;
		stickNotice.clear();
		switch (stickRow) {
		case Range:
			stickCapture = {};
			stickPage = SC_CENTER;
			break;
		case Directions:
			if (!stickReady) { stickNotice = "Measure center and range first."; break; }
			stickPick = 0;
			if (stickCount == 1) startStickDirections();
			else stickPage = SC_PICK_DIRECTION;
			break;
		case LeftDeadzone: case RightDeadzone:
			stickNotice = stickReady ? "Left and Right change the deadzone." : "Measure center and range first.";
			break;
		case Save:
			if (stickReady && stickDirty) stickPage = SC_CONFIRM_SAVE;
			break;
		case Reset:
			if (stickSaved) stickPage = SC_CONFIRM_RESET;
			break;
		}
		return MOVED;
	}

	void Settings::startStickDirections()
	{
		stickStep = 0;
		stickReach = {};
		stickDirection = {};
		stickPage = SC_DIRECTION;
	}

	Settings::Result Settings::touchStickCalibration(float x, float y)
	{
		auto tap = [&](float left, float top, float right, float bottom) {
			return x >= left && x <= right && y >= top && y <= bottom &&
			       downX >= left && downX <= right && downY >= top && downY <= bottom &&
			       std::abs(x - downX) <= 20 && std::abs(y - downY) <= 20;
		};
		if (tap(22, 418, 215, 466)) return pressStickCalibration(Key::B);
		if (tap(420, 418, 618, 466)) return pressStickCalibration(Key::A);
		if (!stickCount || !stickHasRaw) return NONE;
		if (stickPage == SC_PICK_DIRECTION) {
			for (int i = 0; i < 2; ++i) {
				const int left = 24 + i * 308;
				if (tap(left, 155, left + 284, 244)) {
					stickPick = i;
					return pressStickCalibration(Key::A);
				}
			}
		} else if (stickPage == SC_OPTIONS) {
			int n = 0;
			for (int r = 0; r < End; ++r) {
				if (stickCount == 1 && r == RightDeadzone) continue;
				const int top = rowY + rowPitch * n++;
				if (!tap(22, top, 618, top + rowH)) continue;
				stickRow = r;
				if (r == LeftDeadzone || r == RightDeadzone) {
					if (tap(465, top, 518, top + rowH)) return pressStickCalibration(Key::L);
					if (tap(561, top, 618, top + rowH)) return pressStickCalibration(Key::R);
					return MOVED;
				}
				return pressStickCalibration(Key::A);
			}
		}
		return NONE;
	}

	void Settings::renderStickCalibration()
	{
		const SPal p = pal(light);
		auto line = [&](const std::string& s, float x, float y, float w, float size, const Color& c) {
			textFit(s, true, size, x, y, w, c, false);
		};
		auto rect = [&](float x, float y, float w, float h, const Color& c) { be->fill(X(x), X(y), X(w), X(h), c); };
		const bool rawView = stickPage == SC_CENTER || stickPage == SC_RANGE || !stickReady;
		beginScreen(0);
		box("screen", false, 0, 0, 640, 480);
		line("Stick calibration", 24, 24, 592, 29, p.ink);
		if (!stickCount || !stickHasRaw) {
			wrapped("No compatible built-in stick input. Nothing was changed.", 21, 25, 135, 590, 4, p.muted);
		} else {
			line(rawView ? "Raw stick input" : "Calibration preview", 24, 62, 592, 18, p.muted);
			for (int i = 0; i < stickCount; ++i) {
				const float x = stickCount == 1 ? 176 : 20 + i * 312, cx = x + 144, cy = 243, half = 85;
				box("slot", false, x, 103, 288, 308);
				line(i ? "Right stick" : "Left stick", x + 20, 121, 248, 21, p.ink);
				rect(cx - half, cy - half, half * 2, half * 2, p.screenBg);
				rect(cx - half, cy, half * 2, 1, p.line);
				rect(cx, cy - half, 1, half * 2, p.line);
				const bool guide = stickPage == SC_DIRECTION && stickPick == i;
				if (guide) {
					const Vector aim = kDirectionVectors[stickStep];
					rect(cx + aim[0] * (half - 7) - 6, cy + aim[1] * (half - 7) - 6, 13, 13, p.muted);
				}
				const Vector v = rawView ? Vector{stickRaw[2 * i] * kFull / kRawFull, stickRaw[2 * i + 1] * kFull / kRawFull} :
				                 guide ? stickProfile.normalized(stickRaw, i) : stickProfile.preview(stickRaw, i);
				rect(cx + v[0] * (half - 7) / kFull - 6, cy + v[1] * (half - 7) / kFull - 6, 13, 13, p.accent);
				const std::string readings = "X " + std::to_string(v[0] * 100 / kFull) + "%      Y " +
				                             std::to_string(v[1] * 100 / kFull) + "%";
				line(readings, x + 20, 357, 248, 20, p.ink);
			}
		}
		if (!stickNotice.empty()) line(stickNotice, 24, 435, 592, 17, p.accent);
		be->endScreen();

		beginScreen(1);
		box("screen", false, 0, 0, 640, 480);
		line("Built-in sticks", 24, 24, 592, 28, p.ink);
		const char* ok = nullptr;
		const char* back = stickPage == SC_OPTIONS ? "Back" : "Cancel";
		if (stickPage == SC_OPTIONS) {
			line(stickDirty ? "Unsaved changes" : stickSaved ? "Saved calibration is active" : "Using automatic calibration",
			     24, 62, 592, 18, p.muted);
			if (stickCount && stickHasRaw) {
				int n = 0;
				for (int r = 0; r < End; ++r) {
					if (stickCount == 1 && r == RightDeadzone) continue;
					const auto y = rowY + rowPitch * n++;
					const bool selected = r == stickRow;
					const bool enabled = r == Range || (r == Save ? stickDirty : r == Reset ? stickSaved : stickReady);
					const Color& c = selected ? p.onPick : enabled ? p.ink : p.muted;
					box(selected ? "pick" : "slot", selected, 22, y, 596, rowH);
					line(names[r], 40, y + 10, 420, 21, c);
					if (enabled && (r == LeftDeadzone || r == RightDeadzone)) {
						arrow(false, 482, y + 15, c);
						arrow(true, 590, y + 15, c);
						line(std::to_string(stickProfile.dead[r - LeftDeadzone]) + "%", 518, y + 10, 58, 20, c);
					}
					if (enabled && selected) ok = "Open";
				}
			}
		} else if (stickPage == SC_CENTER || stickPage == SC_RANGE) {
			const bool center = stickPage == SC_CENTER;
			line(center ? "1. Measure center" : "2. Measure range", 26, 97, 588, 25, p.ink);
			const char* help = center ? (stickCount == 1 ? "Release the stick and leave it still." : "Release both sticks and leave them still.") :
			                   (stickCount == 1 ? "Rotate the stick all the way around, then press A." : "Rotate both sticks all the way around, then press A.");
			wrapped(help, 21, 26, 147, 588, 3, p.muted);
			if (center) {
				rect(26, 252, 588, 20, p.line);
				rect(26, 252, 588 * stickCapture.count / kCenterSamples, 20, p.accent);
			} else {
				constexpr const char* axes[] = {"Left X", "Left Y", "Right X", "Right Y"};
				for (int a = 0; a < 2 * stickCount; ++a) {
					const int x = (stickCount == 1 ? 178 : 34) + a * 144;
					line(axes[a], x, 242, 128, 18, p.ink);
					rect(x, 274, 50, 12, stickCapture.count && stickCenter[a] - stickCapture.lo[a] >= kSpan ? p.accent : p.line);
					rect(x + 58, 274, 50, 12, stickCapture.count && stickCapture.hi[a] - stickCenter[a] >= kSpan ? p.accent : p.line);
				}
				ok = "Review";
			}
		} else if (stickPage == SC_PICK_DIRECTION) {
			line("Choose one stick", 24, 101, 592, 23, p.ink);
			for (int i = 0; i < 2; ++i) {
				const bool on = i == stickPick;
				const int x = 24 + i * 308;
				box(on ? "pick" : "slot", on, x, 155, 284, 89);
				line(i ? "Right stick" : "Left stick", x + 18, 184, 248, 21, on ? p.onPick : p.ink);
			}
			ok = "Start";
		} else if (stickPage == SC_DIRECTION) {
			const int ready = stickDirection.estimate();
			line(directions[stickStep], 26, 109, 588, 29, p.ink);
			line(std::to_string(stickStep + 1) + " / 8", 26, 158, 588, 20, p.muted);
			wrapped(ready ? "Ready. Keep holding and press A." : "Hold the stick at the indicated edge until ready.",
			        21, 26, 222, 588, 3, ready ? p.accent : p.muted);
			if (ready) ok = "Next";
		} else if (stickPage == SC_CONFIRM_SAVE || stickPage == SC_CONFIRM_RESET) {
			const bool reset = stickPage == SC_CONFIRM_RESET;
			line(reset ? "Restore automatic calibration?" : "Apply this calibration?", 24, 123, 592, 25, p.ink);
			wrapped(reset ? "This removes the saved custom settings for the built-in sticks." :
			        "The system will use this calibration for the built-in sticks and restore it on startup.",
			        20, 24, 180, 590, 4, p.muted);
			ok = reset ? "Restore" : "Save";
		} else {
			line("Writing calibration…", 24, 134, 592, 25, p.ink);
			back = nullptr;
		}
		if (back) face("B", back, 22, faceWidth("B", back));
		if (ok) { const float w = faceWidth("A", ok); face("A", ok, 618 - w, w); }
		be->endScreen();
	}
}
