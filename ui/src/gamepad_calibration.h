#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>

namespace banana::gamepad
{
	// The stable ADC ABI is signed SARADC around a fixed 1023 midpoint.
	// Directional radii and UI percentages still use normalized 1800 units.
	constexpr int kRawFull = 1023;
	constexpr int kFull = 1800;
	constexpr int kProfileVersion = 4;
	constexpr int kSpan = 200;
	constexpr int kFactorySpan = 720;
	constexpr int kMaxDead = 35;
	constexpr int kCenterMotion = 120;
	constexpr int kCenterSamples = 20;
	constexpr int kReachMin = 750, kReachMax = 2545;
	constexpr int kDirections = 8;
	constexpr int kReachSamples = 12;
	using Vector = std::array<int, 2>;
	using Reach = std::array<int, kDirections>;
	// Clockwise from East; evdev's Y increases downwards.
	constexpr std::array<Vector, kDirections> kDirectionVectors{{
		{1,0}, {1,1}, {0,1}, {-1,1}, {-1,0}, {-1,-1}, {0,-1}, {1,-1}
	}};
	inline int magnitude(Vector v) { return (int)std::sqrt(v[0] * v[0] + v[1] * v[1]); }
	using Axes = std::array<int, 4>;
	inline int readSticks(std::istream& in) {
		int count;
		if (!(in >> count) || (count != 1 && count != 2)) return 0;
		in >> std::ws;
		return in.eof() ? count : 0;
	}
	inline bool readRaw(std::istream& in, Axes& raw, int sticks) {
		if (sticks != 1 && sticks != 2) return false;
		Axes next{};
		for (int& axis : next)
			if (!(in >> axis) || axis < -kRawFull || axis > kRawFull) return false;
		in >> std::ws;
		if (!in.eof() || (sticks == 1 && (next[2] || next[3]))) return false;
		raw = next;
		return true;
	}

	struct Profile {
		Axes lo{-kFactorySpan, -kFactorySpan, -kFactorySpan, -kFactorySpan}, center{}, hi{kFactorySpan, kFactorySpan, kFactorySpan, kFactorySpan};
		std::array<int, 2> dead{8, 8};
		std::array<Reach, 2> reach{};
		bool useReach(int stick) const { return reach[stick][0] != 0; }
		bool valid(int sticks) const {
			if (sticks != 1 && sticks != 2) return false;
			if (sticks == 1 && (dead[1] != 8 || useReach(1) || lo[2] != -kFactorySpan || lo[3] != -kFactorySpan ||
			                    center[2] || center[3] || hi[2] != kFactorySpan || hi[3] != kFactorySpan)) return false;
			for (int d : dead) if (d < 0 || d > kMaxDead) return false;
			for (int a = 0; a < 4; ++a)
				if (lo[a] < -kRawFull || lo[a] > kRawFull || hi[a] < -kRawFull || hi[a] > kRawFull || center[a] < -kRawFull || center[a] > kRawFull ||
				    center[a] - lo[a] < kSpan || hi[a] - center[a] < kSpan) return false;
			for (int stick = 0; stick < 2; ++stick)
				for (int r : reach[stick])
					if (useReach(stick) ? (r < kReachMin || r > kReachMax) : r != 0) return false;
			return true;
		}
		std::string serialize() const {
			std::ostringstream out;
			const bool directional = useReach(0) || useReach(1);
			out << (directional ? "4 " : "3 ") << dead[0] << ' ' << dead[1];
			for (int a = 0; a < 4; ++a) out << ' ' << lo[a] << ' ' << center[a] << ' ' << hi[a];
			if (directional) for (const auto& stick : reach) for (int r : stick) out << ' ' << r;
			return out.str();
		}
		static bool read(std::istream& in, Profile& p, bool& custom, int sticks) {
			int v = -1;
			if (!(in >> v)) return false;
			Profile parsed;
			if (v == 3 || v == 4) {
				if (!(in >> parsed.dead[0] >> parsed.dead[1])) return false;
				for (int a = 0; a < 4; ++a)
					if (!(in >> parsed.lo[a] >> parsed.center[a] >> parsed.hi[a])) return false;
				if (v == 4) for (auto& stick : parsed.reach) for (int& r : stick) if (!(in >> r)) return false;
				if (!parsed.valid(sticks)) return false;
			} else if (v != 0 || !parsed.valid(sticks)) return false;
			in >> std::ws;
			if (!in.eof()) return false;
			p = parsed;
			custom = v != 0;
			return true;
		}
		Vector normalized(const Axes& raw, int stick) const {
			Vector v{};
			for (int i = 0; i < 2; ++i) {
				const int a = stick * 2 + i;
				const int n = std::clamp(raw[a], -kRawFull, kRawFull) - center[a];
				const int span = n < 0 ? center[a] - lo[a] : hi[a] - center[a];
				v[i] = std::clamp(n * kFull / std::max(1, span), -kFull, kFull);
			}
			return v;
		}
		Vector preview(const Axes& raw, int stick) const {
			const Vector v = normalized(raw, stick);
			const int m = magnitude(v), d = kFull * dead[stick] / 100;
			int numerator = m - d, denominator = (kFull - d) * m;
			if (useReach(stick) && m) {
				const int x = std::abs(v[0]), y = std::abs(v[1]);
				const int major = std::max(x, y), minor = std::min(x, y);
				const int c = x >= y ? (v[0] >= 0 ? 0 : 4) : (v[1] >= 0 ? 2 : 6);
				const int q = v[1] >= 0 ? (v[0] >= 0 ? 1 : 3) : (v[0] >= 0 ? 7 : 5);
				const int limit = (reach[stick][c] * (major - minor) + reach[stick][q] * minor + major / 2) / major;
				const int target = magnitude({kFull, kFull * minor / major});
				numerator = std::min(m, limit) * target / limit - d;
				denominator = major * (target - d);
			}
			if (numerator <= 0 || denominator <= 0) return {};
			auto scale = [&](int a) { return std::clamp((int)((long long)a * kFull * numerator / denominator), -kFull, kFull); };
			return {scale(v[0]), scale(v[1])};
		}

	};

	struct Capture {
		Axes lo{}, hi{}, sum{};
		int count = 0;
		void add(const Axes& axes, int sticks) {
			for (int a = 0; a < 2 * sticks; ++a) {
				lo[a] = count == 0 ? axes[a] : std::min(lo[a], axes[a]);
				hi[a] = count == 0 ? axes[a] : std::max(hi[a], axes[a]);
				if (count < kCenterSamples) sum[a] += axes[a];
			}
			++count;
		}
		bool stable(int sticks) const {
			if (count != kCenterSamples) return false;
			for (int a = 0; a < 2 * sticks; ++a) if (hi[a] - lo[a] > kCenterMotion) return false;
			return true;
		}
		Axes center() const {
			Axes result{};
			for (int a = 0; a < 4; ++a) result[a] = sum[a] / kCenterSamples;
			return result;
		}
		bool range(Profile& p, const Axes& center, int sticks) const {
			if (!count || (sticks != 1 && sticks != 2)) return false;
			Profile probe = p;
			for (int a = 0; a < 2 * sticks; ++a) {
				probe.lo[a] = lo[a];
				probe.center[a] = center[a];
				probe.hi[a] = hi[a];
			}
			probe.reach = {};    // radii belong to the old center and normalization
			if (!probe.valid(sticks)) return false;
			p = probe;
			return true;
		}
	};
	struct DirectionCapture {
		std::array<int, kReachSamples> measured{};
		int count = 0, next = 0, radius = 0;
		bool aimed = false;
		void add(Vector v, int direction) {
			const Vector aim = kDirectionVectors[direction];
			const int dot = v[0] * aim[0] + v[1] * aim[1];
			const int cross = std::abs(v[0] * aim[1] - v[1] * aim[0]);
			radius = magnitude(v);
			// 20 degrees lets a real diagonal be somewhat skewed, without accepting an adjoining target.
			aimed = dot > 0 && cross * 1000 <= dot * 364 && radius >= kReachMin;
			if (!aimed) { count = next = 0; return; }
			measured[next] = radius;
			next = (next + 1) % kReachSamples;
			count = std::min(count + 1, kReachSamples);
		}
		int estimate() const {
			if (count < kReachSamples) return 0;
			auto sorted = measured;
			std::sort(sorted.begin(), sorted.end());
			const int center = (sorted[kReachSamples / 2] + sorted[kReachSamples / 2 - 1]) / 2;
			// Ignore a single outlier at each end (quantization or a bumped ADC sample), not actual movement.
			return sorted[kReachSamples - 2] - sorted[1] <= std::max(45, center / 14) ? center : 0;
		}
	};

}
