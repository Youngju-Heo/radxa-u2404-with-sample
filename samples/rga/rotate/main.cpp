#include "rga-buffer.h"
#include <im2d.h>

#include <cstdint>
#include <cstdio>

int main() {
    constexpr int width = 128, height = 64;
    uint32_t src[height][width], dst[width][height] = {};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            // Encode the source coordinates in little-endian RGBA.
            src[y][x] = 0xff000000u | ((x ^ y) << 16) | (y << 8) | x;
        }
    }

    RgaBuffer input(sizeof(src)), output(sizeof(dst));
    if (input.fd() < 0 || output.fd() < 0 || !input.write(src)) return 1;

    auto from = wrapbuffer_fd(input.fd(), width, height, RK_FORMAT_RGBA_8888);
    auto to = wrapbuffer_fd(output.fd(), height, width, RK_FORMAT_RGBA_8888);
    im_rect rect = {};
    IM_STATUS status = imcheck(from, to, rect, rect, IM_HAL_TRANSFORM_ROT_90);
    if (status != IM_STATUS_NOERROR) {
        std::fprintf(stderr, "imcheck failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    status = imrotate(from, to, IM_HAL_TRANSFORM_ROT_90);
    if (status != IM_STATUS_SUCCESS) {
        std::fprintf(stderr, "imrotate failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    if (!output.read(dst)) return 1;

    int checked = 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int outX = height - 1 - y;
            const int outY = x;
            if (dst[outY][outX] != src[y][x]) {
                std::fprintf(stderr, "Rotation mismatch at (%d,%d): expected %08x, got %08x\n",
                             outX, outY, src[y][x], dst[outY][outX]);
                return 1;
            }
            ++checked;
        }
    }
    std::printf("Clockwise rotation OK, %d pixels verified\n", checked);
    return 0;
}
