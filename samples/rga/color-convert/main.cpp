#include "rga-buffer.h"
#include <im2d.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>

int main() {
    constexpr int width = 128, height = 64;
    // BT.601 limited range: black, white, red, blue.
    const uint8_t yuv[4][3] = {{16, 128, 128}, {235, 128, 128},
                               {81, 90, 240}, {41, 240, 110}};
    const int rgb[4][3] = {{0, 0, 0}, {255, 255, 255}, {255, 0, 0}, {0, 0, 255}};
    uint8_t src[height * width * 3 / 2], dst[height][width][3] = {};

    // NV12 has one interleaved UV pair per 2x2 block after the Y plane.
    uint8_t* uv = src + width * height;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto& band = yuv[x / 32];
            src[y * width + x] = band[0];
            if (y % 2 == 0 && x % 2 == 0) {
                uv[y / 2 * width + x] = band[1];
                uv[y / 2 * width + x + 1] = band[2];
            }
        }
    }

    RgaBuffer input(sizeof(src)), output(sizeof(dst));
    if (input.fd() < 0 || output.fd() < 0 || !input.write(src)) return 1;

    auto from = wrapbuffer_fd(input.fd(), width, height, RK_FORMAT_YCbCr_420_SP);
    auto to = wrapbuffer_fd(output.fd(), width, height, RK_FORMAT_RGB_888);
    im_rect rect = {};
    IM_STATUS status = imcheck(from, to, rect, rect);
    if (status != IM_STATUS_NOERROR) {
        std::fprintf(stderr, "imcheck failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    status = imcvtcolor(from, to, RK_FORMAT_YCbCr_420_SP, RK_FORMAT_RGB_888,
                        IM_YUV_TO_RGB_BT601_LIMIT);
    if (status != IM_STATUS_SUCCESS) {
        std::fprintf(stderr, "imcvtcolor failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    if (!output.read(dst)) return 1;

    int checked = 0;
    for (int y = 2; y < height - 2; ++y) {
        for (int x = 0; x < width; ++x) {
            if (x % 32 < 2 || x % 32 >= 30) continue;
            for (int c = 0; c < 3; ++c) {
                const int expected = rgb[x / 32][c];
                const int actual = dst[y][x][c];
                if (std::abs(actual - expected) > 3) {
                    std::fprintf(stderr, "Color mismatch at (%d,%d) %c: expected %d, got %d\n",
                                 x, y, "RGB"[c], expected, actual);
                    return 1;
                }
            }
            ++checked;
        }
    }
    if (checked != 6720) {
        std::fprintf(stderr, "Color conversion: expected 6720 pixels, checked %d\n", checked);
        return 1;
    }
    std::printf("NV12 to RGB888 OK, %d pixels verified\n", checked);
    return 0;
}
