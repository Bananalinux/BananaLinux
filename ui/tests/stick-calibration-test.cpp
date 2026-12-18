#include "gamepad_calibration.h"
#include <cstdlib>
#include <iostream>

using namespace banana::gamepad;

static void require(bool pass, const char* what)
{
	if (pass) return;
	std::cerr << "FAIL " << what << '\n';
	std::exit(1);
}

static bool parse(const std::string& text, Profile& profile, bool& custom, int sticks)
{
	std::istringstream in(text);
	return Profile::read(in, profile, custom, sticks);
}

int main()
{
	auto count = [](const char* text) { std::istringstream in(text); return readSticks(in); };
	require(count("1\n") == 1 && count("2\n") == 2, "physical stick count");
	require(!count("0") && !count("3") && !count("1x") && !count("2 1"), "unknown boards disabled");

	Profile p;
	bool custom = true;
	require(parse("0\n", p, custom, 2) && !custom, "automatic profile");
	const auto factory = p.serialize();
	require(factory == "3 8 8 -720 0 720 -720 0 720 -720 0 720 -720 0 720", "stable basic ABI");
	require(!parse("1" + factory.substr(1), p, custom, 1) && !parse("2" + factory.substr(1), p, custom, 2),
	        "legacy coordinates refused");
	require(!parse(factory + " garbage", p, custom, 2) && !parse(factory.substr(0, factory.size() - 2), p, custom, 2),
	        "malformed profile refused");
	require(parse(factory, p, custom, 1) && custom, "Plus canonical inactive right stick");

	Axes raw{};
	auto sample = [&](const char* text, int sticks) { std::istringstream in(text); return readRaw(in, raw, sticks); };
	require(sample("-1023 1023 0 0", 1) && raw == Axes{-1023, 1023, 0, 0}, "absolute ADC extremes");
	const Axes previous = raw;
	require(!sample("0 -1024 0 0", 1) && !sample("0 0 0", 1) && !sample("0 0 0 0 x", 1) &&
	        !sample("0 0 1 0", 1) && raw == previous, "bad or phantom raw samples not accepted");
	require(sample("3 4 -5 6\n", 2), "original right axes accepted");

	Capture center;
	for (int i = 0; i < kCenterSamples; ++i) center.add({16, -12, 0, 0}, 1);
	require(center.stable(1) && center.center() == Axes{16, -12, 0, 0}, "Plus center needs only left stick");
	Capture moved;
	for (int i = 0; i < kCenterSamples; ++i) moved.add({i * 20, 0, 0, 0}, 1);
	require(!moved.stable(1), "moving center rejected");
	Capture range;
	range.add({-750, -690, 0, 0}, 1);
	require(!range.range(p, center.center(), 1) && p.serialize() == factory, "partial range leaves draft untouched");
	range.add({780, 810, 0, 0}, 1);
	Profile original = p;
	require(!range.range(original, center.center(), 2) && original.serialize() == factory,
	        "RG DS does not silently replace unmeasured right stick");
	require(range.range(p, center.center(), 1) && p.center == center.center() &&
	        p.lo == Axes{-750, -690, -720, -720} && p.hi == Axes{780, 810, 720, 720},
	        "Plus range preserves canonical inactive right axis records");
	require(p.preview(center.center(), 0) == Vector{0, 0}, "center and deadzone preview");
	p.dead[1] = 9;
	require(!p.valid(1) && p.valid(2), "Plus cannot edit phantom deadzone");
	p.dead[1] = 8;

	DirectionCapture direction;
	for (int i = 0; i < kReachSamples; ++i) direction.add({1600, 1600}, 0);
	require(!direction.estimate(), "neighboring octant not accepted");
	for (int i = 0; i < kReachSamples; ++i) direction.add({1600, 1600}, 1);
	require(direction.estimate() == 2262, "stable diagonal measured in normalized units");
	p.reach[0].fill(direction.estimate());
	const auto advanced = p.serialize();
	require(advanced.substr(0, 2) == "4 " && parse(advanced, original, custom, 1) && custom &&
	        original.serialize() == advanced, "directional ABI round-trip");
	original.reach[1].fill(1800);
	require(!original.valid(1) && original.valid(2) &&
	        !parse(original.serialize(), p, custom, 1) && p.serialize() == advanced, "phantom direction never accepted");
	range.add({-740, -750, 0, 0}, 1);
	require(range.range(p, center.center(), 1) && !p.useReach(0), "new center/range invalidates old direction radii");

	Capture both;
	both.add({-620, -630, -640, -650}, 2);
	both.add({720, 730, 740, 750}, 2);
	require(both.range(p, {10, 20, 30, 40}, 2) && p.center[2] == 30 && p.hi[3] == 750,
	        "both sticks measured on original RG DS");
	std::cout << "stick calibration UI models: OK\n";
}
