#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace sumy {

struct DecodedImage {
    std::uint32_t width{};
    std::uint32_t height{};
    std::vector<std::uint8_t> rgba;
};

// Decodes common glTF raster images to tightly packed, 8-bit RGBA pixels.
// The encoded input is not modified.
bool decodeImageRgba8(const std::vector<std::uint8_t>& encoded,
                      DecodedImage& image, std::string& error);

} // namespace sumy
