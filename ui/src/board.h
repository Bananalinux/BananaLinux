#pragma once
// Hardware board identity (rgds, rgds-plus or rgdds), matching /usr/libexec/banana/board:
// BANANA_BOARD overrides everything (host tests); a single-board image names itself in /etc/banana/board;
// a universal image says "universal" there and resolves the booted hardware from /proc/device-tree/model
// (or /sys/firmware/devicetree/base/model) or banana.board= on /proc/cmdline.
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace banana
{
	inline std::string detectBoard(const char* boardFile = "/etc/banana/board",
		const char* modelFile = "/proc/device-tree/model",
		const char* cmdlineFile = "/proc/cmdline",
		bool allowEnv = true)
	{
		if (allowEnv)
		{
			if (const char* env = std::getenv("BANANA_BOARD")) return env;
		}
		auto readTrim = [](const char* path) -> std::string
		{
			std::ifstream f(path);
			std::string s;
			if (!std::getline(f, s)) return {};
			while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
			size_t i = 0;
			while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
			return s.substr(i);
		};
		std::string b = readTrim(boardFile);
		if (b == "rgds" || b == "rgds-plus" || b == "rgdds") return b;

		auto lower = [](std::string s)
		{
			for (char& c : s) c = (char)std::tolower((unsigned char)c);
			return s;
		};
		auto checkModel = [&](const char* path) -> std::string
		{
			std::ifstream f(path, std::ios::binary);
			if (!f) return {};
			std::string m((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			std::string lm = lower(m);
			// (before "plus" and "rg ds": "Anbernic RG DDS" has neither, and without this line a universal card
			// on the RG DDS read as no board at all, where /usr/libexec/banana/board says rgdds)
			if (lm.find("rg dds") != std::string::npos) return "rgdds";
			if (lm.find("plus") != std::string::npos) return "rgds-plus";
			if (lm.find("rg ds") != std::string::npos) return "rgds";
			return {};
		};
		if (std::string r = checkModel(modelFile); !r.empty()) return r;
		if (std::string(modelFile) == "/proc/device-tree/model")
		{
			if (std::string r = checkModel("/sys/firmware/devicetree/base/model"); !r.empty()) return r;
		}

		std::ifstream cf(cmdlineFile);
		std::string w;
		while (cf >> w)
		{
			if (w == "banana.board=rgds-plus") return "rgds-plus";
			if (w == "banana.board=rgdds") return "rgdds";
			if (w == "banana.board=rgds") return "rgds";
		}
		return b;
	}
}
