#include "rga-buffer.h"
#include <im2d.h>

#include <cstdint>
#include <cstdio>

int main() {
    // Little-endian RGBA bytes: red, green, blue, white.
    const uint32_t colors[] = {0xff0000ff, 0xff00ff00, 0xffff0000, 0xffffffff};
    uint32_t src[64][128], dst[32][64] = {};
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 128; ++x)
            src[y][x] = colors[2 * (y >= 32) + (x >= 64)];

    RgaBuffer input(sizeof(src)), output(sizeof(dst));
    if (input.fd() < 0 || output.fd() < 0 || !input.write(src)) return 1;

    auto from = wrapbuffer_fd(input.fd(), 128, 64, RK_FORMAT_RGBA_8888);
    auto to = wrapbuffer_fd(output.fd(), 64, 32, RK_FORMAT_RGBA_8888);
    im_rect rect = {};
    IM_STATUS status = imcheck(from, to, rect, rect);
    if (status != IM_STATUS_NOERROR) {
        std::fprintf(stderr, "imcheck failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    status = imresize(from, to);
    if (status != IM_STATUS_SUCCESS) {
        std::fprintf(stderr, "imresize failed (%d): %s\n", status, imStrError(status));
        return 1;
    }
    if (!output.read(dst)) return 1;

    // Exclude two pixels at each edge of every quadrant.
    int checked = 0;
    for (int y = 2; y < 30; ++y) {
        for (int x = 2; x < 62; ++x) {
            if ((x >= 30 && x < 34) || (y >= 14 && y < 18)) continue;
            const uint32_t expected = colors[2 * (y >= 16) + (x >= 32)];
            if (dst[y][x] != expected) {
                std::fprintf(stderr, "Resize mismatch at (%d,%d): expected %08x, got %08x\n",
                             x, y, expected, dst[y][x]);
                return 1;
            }
            ++checked;
        }
    }
    if (checked != 1344) {
        std::fprintf(stderr, "Resize: expected 1344 pixels, checked %d\n", checked);
        return 1;
    }
    std::printf("Resize OK, %d pixels verified\n", checked);
    return 0;
}
