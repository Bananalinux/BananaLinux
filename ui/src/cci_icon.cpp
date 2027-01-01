#include "cci_icon.h"
#include <array>
#include <cstring>
#include <fstream>

namespace banana
{
	namespace
	{
		uint32_t le32(const uint8_t* p)
		{
			return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
		}

		bool within(uint64_t offset, uint64_t size, uint64_t limit)
		{
			return offset <= limit && size <= limit - offset;
		}

		bool readAt(std::ifstream& f, uint64_t offset, void* data, size_t size)
		{
			f.seekg((std::streamoff)offset);
			return bool(f.read(static_cast<char*>(data), size));
		}
	}

	rnds::Bitmap cciIcon(const std::string& path)
	{
		std::ifstream f(path, std::ios::binary | std::ios::ate);
		if (!f) return {};
		const auto end = f.tellg();
		if (end < 0) return {};
		const uint64_t fileSize = (uint64_t)end;
		std::array<uint8_t, 0x200> header;
		if (!within(0, header.size(), fileSize) || !readAt(f, 0, header.data(), header.size()) ||
			std::memcmp(header.data() + 0x100, "NCSD", 4)) return {};

		const uint64_t partition = uint64_t(le32(header.data() + 0x120)) * 0x200;
		const uint64_t partitionSize = uint64_t(le32(header.data() + 0x124)) * 0x200;
		if (partition < 0x200 || partitionSize < header.size() || !within(partition, header.size(), fileSize) ||
			!readAt(f, partition, header.data(), header.size()) || std::memcmp(header.data() + 0x100, "NCCH", 4)) return {};
		if (!(header[0x18f] & 4) || header[0x18e] > 22) return {};
		const uint64_t unit = uint64_t(0x200) << header[0x18e];
		const uint64_t exefs = uint64_t(le32(header.data() + 0x1a0)) * unit;
		const uint64_t exefsSize = uint64_t(le32(header.data() + 0x1a4)) * unit;
		if (exefs < 0x200 || exefsSize < header.size() || !within(exefs, exefsSize, partitionSize) ||
			!readAt(f, partition + exefs, header.data(), header.size())) return {};

		for (int i = 0; i < 8; i++)
		{
			const uint8_t* entry = header.data() + i * 16;
			if (std::memcmp(entry, "icon\0\0\0\0", 8)) continue;
			const uint64_t start = uint64_t(le32(entry + 8)) + 0x200;
			const uint64_t size = le32(entry + 12);
			if (size < 0x36c0 || !within(start, size, exefsSize)) return {};
			const uint64_t smdh = partition + exefs + start;
			std::array<uint8_t, 4> magic;
			std::array<uint8_t, 0x1200> pixels;
			if (!readAt(f, smdh, magic.data(), magic.size()) || std::memcmp(magic.data(), "SMDH", 4) ||
				!readAt(f, smdh + 0x24c0, pixels.data(), pixels.size())) return {};
			rnds::Bitmap result;
			result.w = result.h = 48;
			result.px.resize(48 * 48 * 4);
			for (int y = 0; y < 48; y++)
				for (int x = 0; x < 48; x++)
				{
					int morton = 0;
					for (int bit = 0; bit < 3; bit++)
						morton |= ((x >> bit) & 1) << (2 * bit) | ((y >> bit) & 1) << (2 * bit + 1);
					const int at = ((y / 8 * 6 + x / 8) * 64 + morton) * 2;
					const unsigned color = pixels[at] | unsigned(pixels[at + 1]) << 8;
					uint8_t* out = &result.px[(y * 48 + x) * 4];
					out[0] = ((color >> 11) & 31) * 255 / 31;
					out[1] = ((color >> 5) & 63) * 255 / 63;
					out[2] = (color & 31) * 255 / 31;
					out[3] = 255;
				}
			return result;
		}
		return {};
	}
}
