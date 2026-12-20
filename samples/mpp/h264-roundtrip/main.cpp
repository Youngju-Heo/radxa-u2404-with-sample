#include <rockchip/rk_mpi.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
constexpr int width = 640, height = 384, frames = 8;

bool checkFrame(MppFrame frame, int index) {
    const int stride = mpp_frame_get_hor_stride(frame);
    const int rows = mpp_frame_get_ver_stride(frame);
    MppBuffer buffer = mpp_frame_get_buffer(frame);
    if (!buffer || index >= frames || mpp_frame_get_width(frame) != width ||
        mpp_frame_get_height(frame) != height || mpp_frame_get_fmt(frame) != MPP_FMT_YUV420SP ||
        stride < width || rows < height || mpp_buffer_get_size(buffer) < size_t(stride) * rows * 3 / 2)
        return false;

    auto data = static_cast<const unsigned char*>(mpp_buffer_get_ptr(buffer));
    if (!data || mpp_buffer_sync_ro_begin(buffer) != MPP_OK) return false;
    const auto uv = data + size_t(stride) * rows;
    bool valid = true;
    for (int side = 0; side < 2; ++side) {
        const int expected[] = {32 + 24 * index, side ? 176 : 80, side ? 80 : 176};
        int sum[3] = {}, pixels = 0;
        for (int y = 8; y < height - 8; ++y) {
            for (int x = side * width / 2 + 8; x < (side + 1) * width / 2 - 8; ++x) {
                sum[0] += data[y * stride + x];
                if (y % 2 == 0 && x % 2 == 0) {
                    sum[1] += uv[y / 2 * stride + x];
                    sum[2] += uv[y / 2 * stride + x + 1];
                }
                ++pixels;
            }
        }
        for (int c = 0; c < 3; ++c) {
            const double mean = double(sum[c]) / (c ? pixels / 4 : pixels);
            if (std::abs(mean - expected[c]) > 8) {
                std::fprintf(stderr, "Frame %d side %d %c: expected %d, got %.2f\n",
                             index, side, "YUV"[c], expected[c], mean);
                valid = false;
            }
        }
    }
    return mpp_buffer_sync_ro_end(buffer) == MPP_OK && valid;
}

bool complete(int count, bool encoderEos, bool decoderEos) {
    if (count == frames && encoderEos && decoderEos) return true;
    std::fprintf(stderr, "Incomplete round trip: frames=%d, encoder EOS=%d, decoder EOS=%d\n",
                 count, encoderEos, decoderEos);
    return false;
}

void check(MPP_RET status, const char* operation) {
    if (status != MPP_OK) {
        std::fprintf(stderr, "MPP status %d: ", status);
        throw std::runtime_error(operation);
    }
}

struct Codec {
    MppCtx ctx = nullptr;
    MppApi* api = nullptr;
    MppFrame frame = nullptr;
    MppPacket packet = nullptr;
    MppBuffer buffer = nullptr;
    MppBufferGroup group = nullptr;
    MppEncCfg cfg = nullptr;

    ~Codec() {
        if (packet) mpp_packet_deinit(&packet);
        if (frame) mpp_frame_deinit(&frame);
        if (ctx) mpp_destroy(ctx);
        if (buffer) mpp_buffer_put(buffer);
        if (group) mpp_buffer_group_put(group);
        if (cfg) mpp_enc_cfg_deinit(cfg);
    }

    void init(MppCtxType type) {
        check(mpp_create(&ctx, &api), "Create codec");
        RK_S64 input = type == MPP_CTX_ENC ? 1000 : 0;
        RK_S64 output = type == MPP_CTX_ENC ? 1000 : 10;
        check(api->control(ctx, MPP_SET_INPUT_TIMEOUT, &input), "Set input timeout");
        check(api->control(ctx, MPP_SET_OUTPUT_TIMEOUT, &output), "Set output timeout");
        check(mpp_init(ctx, type, MPP_VIDEO_CodingAVC), "Initialize H.264");
    }
};

using Bytes = std::vector<unsigned char>;

void setupEncoder(Codec& enc) {
    enc.init(MPP_CTX_ENC);
    check(mpp_buffer_group_get_internal(&enc.group, MPP_BUFFER_TYPE_DRM), "Create buffer group");
    check(mpp_enc_cfg_init(&enc.cfg), "Allocate encoder configuration");
    check(enc.api->control(enc.ctx, MPP_ENC_GET_CFG, enc.cfg), "Get encoder configuration");
    auto set = [&](const char* key, int value) {
        check(mpp_enc_cfg_set_s32(enc.cfg, key, value), key);
    };
    set("prep:width", width);
    set("prep:height", height);
    set("prep:hor_stride", width);
    set("prep:ver_stride", height);
    set("prep:format", MPP_FMT_YUV420SP);
    set("rc:mode", MPP_ENC_RC_MODE_FIXQP);
    set("rc:qp_init", 24);
    set("rc:gop", frames);
    check(enc.api->control(enc.ctx, MPP_ENC_SET_CFG, enc.cfg), "Set encoder configuration");
}

bool encode(Codec& enc, int index, Bytes& bytes) {
    constexpr size_t area = width * height;
    check(mpp_buffer_get(enc.group, &enc.buffer, area * 3 / 2), "Allocate NV12 buffer");
    auto data = static_cast<unsigned char*>(mpp_buffer_get_ptr(enc.buffer));
    if (!data) throw std::runtime_error("Map encoder buffer");
    check(mpp_buffer_sync_begin(enc.buffer), "Begin CPU write");
    std::memset(data, 32 + 24 * index, area);
    for (int i = 0; i < int(area / 2); i += 2) {
        const bool left = i % width < width / 2;
        data[area + i] = left ? 80 : 176;
        data[area + i + 1] = left ? 176 : 80;
    }
    check(mpp_buffer_sync_end(enc.buffer), "End CPU write");
    check(mpp_frame_init(&enc.frame), "Allocate input frame");
    mpp_frame_set_width(enc.frame, width);
    mpp_frame_set_height(enc.frame, height);
    mpp_frame_set_hor_stride(enc.frame, width);
    mpp_frame_set_ver_stride(enc.frame, height);
    mpp_frame_set_fmt(enc.frame, MPP_FMT_YUV420SP);
    mpp_frame_set_buffer(enc.frame, enc.buffer);
    mpp_frame_set_pts(enc.frame, index);
    mpp_frame_set_eos(enc.frame, index == frames - 1);
    check(enc.api->encode_put_frame(enc.ctx, enc.frame), "Submit input frame");
    check(enc.api->encode_get_packet(enc.ctx, &enc.packet), "Receive H.264 packet");
    if (!enc.packet || !mpp_packet_get_length(enc.packet))
        throw std::runtime_error("Empty H.264 packet");
    auto pos = static_cast<const unsigned char*>(mpp_packet_get_pos(enc.packet));
    bytes.insert(bytes.end(), pos, pos + mpp_packet_get_length(enc.packet));
    const bool eos = mpp_packet_get_eos(enc.packet);
    mpp_packet_deinit(&enc.packet);
    mpp_frame_deinit(&enc.frame);
    mpp_buffer_put(enc.buffer);
    enc.buffer = nullptr;
    return eos;
}

bool roundTrip() {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    Bytes stream[frames];
    Codec enc, dec;
    setupEncoder(enc);
    // Prepend SPS/PPS to the first complete access unit.
    stream[0].resize(4096);
    check(mpp_packet_init(&enc.packet, stream[0].data(), stream[0].size()), "Create header packet");
    mpp_packet_set_length(enc.packet, 0);
    check(enc.api->control(enc.ctx, MPP_ENC_GET_HDR_SYNC, enc.packet), "Get SPS/PPS");
    stream[0].resize(mpp_packet_get_length(enc.packet));
    mpp_packet_deinit(&enc.packet);

    bool encoderEos = false, decoderEos = false;
    for (int i = 0; i < frames && !encoderEos; ++i) {
        encoderEos = encode(enc, i, stream[i]);
        if (encoderEos != (i == frames - 1))
            throw std::runtime_error("Unexpected encoder EOS");
    }

    dec.init(MPP_CTX_DEC);
    int sent = 0, count = 0;
    while (!decoderEos && std::chrono::steady_clock::now() < deadline) {
        if (sent < frames) {
            if (!dec.packet) {
                check(mpp_packet_init(&dec.packet, stream[sent].data(), stream[sent].size()),
                      "Create decoder packet");
                if (sent == frames - 1) check(mpp_packet_set_eos(dec.packet), "Set decoder EOS");
            }
            const auto status = dec.api->decode_put_packet(dec.ctx, dec.packet);
            if (status == MPP_OK) {
                mpp_packet_deinit(&dec.packet);
                ++sent;
            } else if (status != MPP_ERR_BUFFER_FULL && status != MPP_ERR_TIMEOUT) {
                check(status, "Submit H.264 packet");
            }
        }
        const auto status = dec.api->decode_get_frame(dec.ctx, &dec.frame);
        if (status == MPP_ERR_TIMEOUT) continue;
        check(status, "Receive decoder frame");
        if (!dec.frame) continue;
        if (mpp_frame_get_errinfo(dec.frame) || mpp_frame_get_discard(dec.frame))
            throw std::runtime_error("Decoder reported a damaged or discarded frame");
        if (mpp_frame_get_info_change(dec.frame)) {
            check(dec.api->control(dec.ctx, MPP_DEC_SET_INFO_CHANGE_READY, nullptr),
                  "Accept decoder format");
        } else {
            decoderEos = mpp_frame_get_eos(dec.frame);
            if (mpp_frame_get_buffer(dec.frame)) {
                if (!checkFrame(dec.frame, count)) throw std::runtime_error("Invalid decoded frame");
                ++count;
            } else if (!decoderEos) {
                throw std::runtime_error("Missing decoder buffer");
            }
        }
        mpp_frame_deinit(&dec.frame);
    }
    return complete(count, encoderEos, decoderEos);
}
} // namespace

int main() {
    try {
        if (!roundTrip()) return 1;
        std::puts("H.264 round trip OK, 8 frames, 48 channel means, encoder and decoder EOS");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
