#define STB_IMAGE_IMPLEMENTATION
#define STBI_FAILURE_USERMSG
#include <stb_image.h>

#include "engine/assets/image_decoder.hpp"

#include <limits>

namespace sumy {

bool decodeImageRgba8(const std::vector<std::uint8_t>& encoded,
                      DecodedImage& image, std::string& error) {
    image = {};
    if (encoded.empty()) {
        error = "Image payload is empty";
        return false;
    }
    if (encoded.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        error = "Encoded image exceeds decoder input limits";
        return false;
    }

    int width = 0;
    int height = 0;
    int sourceChannels = 0;
    stbi_uc* pixels = stbi_load_from_memory(
        encoded.data(), static_cast<int>(encoded.size()),
        &width, &height, &sourceChannels, STBI_rgb_alpha);
    if (pixels == nullptr) {
        const char* reason = stbi_failure_reason();
        error = reason != nullptr ? reason : "Unsupported or malformed image data";
        return false;
    }

    constexpr int maxDimension = 16384;
    if (width <= 0 || height <= 0 || width > maxDimension || height > maxDimension) {
        stbi_image_free(pixels);
        error = "Decoded image dimensions are outside the supported range";
        return false;
    }

    const std::size_t pixelCount = static_cast<std::size_t>(width) *
                                   static_cast<std::size_t>(height);
    if (pixelCount > std::numeric_limits<std::size_t>::max() / 4U) {
        stbi_image_free(pixels);
        error = "Decoded image byte size overflows addressable memory";
        return false;
    }

    image.width = static_cast<std::uint32_t>(width);
    image.height = static_cast<std::uint32_t>(height);
    image.rgba.assign(pixels, pixels + pixelCount * 4U);
    stbi_image_free(pixels);
    return true;
}

} // namespace sumy
