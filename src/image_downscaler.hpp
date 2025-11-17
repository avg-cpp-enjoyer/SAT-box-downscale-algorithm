#pragma once

#include <vector>
#include <cstdint>

class ImageDownscaler {
public:
	static std::vector<uint8_t> DownscaleBox(
		const std::vector<uint8_t>& srcData, uint32_t srcWidth, uint32_t srcHeight, uint32_t bpp,
		uint32_t newWidth, uint32_t newHeight
	);
private:
	struct SatBuffer
	{
		std::vector<float> R, G, B, A;
		uint32_t width, height;
	};

	static float SRGBChannelToLinear(float c);
	static uint8_t LinearToSRGBChannel(float c);
	static SatBuffer BuildSATLinearPremultiplied(const std::vector<uint8_t>& srcData, uint32_t srcWidth, uint32_t srcHeight, uint32_t srcBpp);
	static float RectSum(const std::vector<float>& sat, uint32_t W, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1);
};