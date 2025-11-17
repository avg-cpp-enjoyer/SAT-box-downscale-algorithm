#include "image_downscaler.hpp"

#include <cstdint>
#include <vector>
#include <cmath>
#include <algorithm>
#include <stdexcept>

std::vector<uint8_t> ImageDownscaler::DownscaleBox(const std::vector<uint8_t>& srcData, uint32_t srcWidth, 
	uint32_t srcHeight, uint32_t bpp, uint32_t newWidth, uint32_t newHeight) {

	if (srcWidth <= 1 || srcHeight <= 1)
		throw std::runtime_error("Cannot downscale image with size <= 1");
	if (srcWidth == newWidth && srcHeight == newHeight)
		throw std::runtime_error("Target size is the same as source");
	if (newWidth > srcWidth || newHeight > srcHeight)
		throw std::runtime_error("Target size must be smaller than source");

	std::vector<uint8_t> resized_data(newWidth * newHeight * bpp);
	SatBuffer sat = BuildSATLinearPremultiplied(srcData, srcWidth, srcHeight, bpp);
	float w_step = static_cast<float>(srcWidth) / static_cast<float>(newWidth);
	float h_step = static_cast<float>(srcHeight) / static_cast<float>(newHeight);

	for (uint32_t y = 0; y < newHeight; y++) {
		uint32_t src_y0 = static_cast<uint32_t>(y * h_step);
		uint32_t src_y1 = std::min(static_cast<uint32_t>((y + 1) * h_step), srcHeight);

		for (uint32_t x = 0; x < newWidth; x++) {
			uint32_t src_x0 = static_cast<uint32_t>(x * w_step);
			uint32_t src_x1 = std::min(static_cast<uint32_t>((x + 1) * w_step), srcWidth);

			float sum_r = RectSum(sat.R, srcWidth, src_x0, src_y0, src_x1, src_y1);
			float sum_g = RectSum(sat.G, srcWidth, src_x0, src_y0, src_x1, src_y1);
			float sum_b = RectSum(sat.B, srcWidth, src_x0, src_y0, src_x1, src_y1);
			float sum_a = RectSum(sat.A, srcWidth, src_x0, src_y0, src_x1, src_y1);

			uint32_t count = (src_x1 - src_x0) * (src_y1 - src_y0);
			uint8_t* dst_px = &resized_data[(y * newWidth + x) * bpp];

			if (sum_a > 0.0f) {
				float inv_a = 1.0f / sum_a;
				dst_px[0] = LinearToSRGBChannel(std::pow(sum_r * inv_a, 0.95f));
				dst_px[1] = LinearToSRGBChannel(std::pow(sum_g * inv_a, 0.95f));
				dst_px[2] = LinearToSRGBChannel(std::pow(sum_b * inv_a, 0.95f));
				dst_px[3] = static_cast<uint8_t>(std::clamp((sum_a / count) * 255.0f, 0.0f, 255.0f));
			} else {
				dst_px[0] = dst_px[1] = dst_px[2] = dst_px[3] = 0;
			}
		}
	}

	return resized_data;
}

float ImageDownscaler::SRGBChannelToLinear(float c) {
	c /= 255.0f;

	if (c <= 0.04045f) {
		return c / 12.92f;
	} else {
		return std::pow((c + 0.055f) / 1.055f, 2.4f);
	}
}

uint8_t ImageDownscaler::LinearToSRGBChannel(float c) {
	if (c <= 0.0031308f) {
		c = c * 12.92f;
	} else {
		c = 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
	}

	return static_cast<uint8_t>(std::clamp(c * 255.0f, 0.0f, 255.0f));
}

ImageDownscaler::SatBuffer ImageDownscaler::BuildSATLinearPremultiplied(const std::vector<uint8_t>& srcData, 
	uint32_t srcWidth, uint32_t srcHeight, uint32_t srcBpp) {

	SatBuffer sat;
	sat.width = srcWidth;
	sat.height = srcHeight;
	sat.R.resize((srcWidth + 1) * (srcHeight + 1), 0.0);
	sat.G.resize((srcWidth + 1) * (srcHeight + 1), 0.0);
	sat.B.resize((srcWidth + 1) * (srcHeight + 1), 0.0);
	sat.A.resize((srcWidth + 1) * (srcHeight + 1), 0.0);

	for (uint32_t y = 1; y <= srcHeight; y++) {
		for (uint32_t x = 1; x <= srcWidth; x++) {
			const uint8_t* src_px = &srcData[((y - 1) * srcWidth + (x - 1)) * srcBpp];
			float a = src_px[3] / 255.0f;
			float r = SRGBChannelToLinear(src_px[0]) * a;
			float g = SRGBChannelToLinear(src_px[1]) * a;
			float b = SRGBChannelToLinear(src_px[2]) * a;

			uint32_t index = y * (srcWidth + 1) + x;

			sat.R[index] = r + sat.R[index - 1] + sat.R[index - (srcWidth + 1)] - sat.R[index - (srcWidth + 2)];
			sat.G[index] = g + sat.G[index - 1] + sat.G[index - (srcWidth + 1)] - sat.G[index - (srcWidth + 2)];
			sat.B[index] = b + sat.B[index - 1] + sat.B[index - (srcWidth + 1)] - sat.B[index - (srcWidth + 2)];
			sat.A[index] = a + sat.A[index - 1] + sat.A[index - (srcWidth + 1)] - sat.A[index - (srcWidth + 2)];
		}
	}

	return sat;
}

float ImageDownscaler::RectSum(const std::vector<float>& sat, uint32_t w, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1) {
	return sat[y1 * (w + 1) + x1] - sat[y0 * (w + 1) + x1] - sat[y1 * (w + 1) + x0] + sat[y0 * (w + 1) + x0];
}
