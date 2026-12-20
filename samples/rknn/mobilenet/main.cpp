#include <algorithm>
#include <cmath>
#include <csetjmp>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

#include <jpeglib.h>
#include <rknn_api.h>

namespace {
bool checkScores(const float* scores, size_t count) {
    if (!scores || count < 5) {
        std::fprintf(stderr, "Missing classification scores\n");
        return false;
    }
    for (size_t i = 0; i < count; ++i) {
        if (!std::isfinite(scores[i])) {
            std::fprintf(stderr, "Non-finite score at index %zu\n", i);
            return false;
        }
    }

    std::vector<size_t> top(count);
    std::iota(top.begin(), top.end(), 0);
    std::partial_sort(top.begin(), top.begin() + 5, top.end(), [scores](size_t a, size_t b) {
        return scores[a] == scores[b] ? a < b : scores[a] > scores[b];
    });
    for (int i = 0; i < 5; ++i) std::printf("%zu %.6f\n", top[i], scores[top[i]]);

    const bool first = top[0] == 156;
    std::sort(top.begin(), top.begin() + 5);
    const size_t expected[] = {155, 156, 205, 284, 285};
    if (!first || !std::equal(top.begin(), top.begin() + 5, expected)) {
        std::fprintf(stderr, "Expected top class 156 and top five {155,156,205,284,285}\n");
        return false;
    }
    return true;
}

constexpr int side = 224;
using Bytes = std::vector<unsigned char>;

Bytes readFile(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = file.tellg();
    if (length <= 0 || length > UINT32_MAX)
        throw std::runtime_error(std::string("Missing or invalid file: ") + path);
    Bytes data(static_cast<size_t>(length));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(data.data()), length))
        throw std::runtime_error(std::string("Cannot read file: ") + path);
    return data;
}

// Keep the decompressor and output storage in the caller across libjpeg's error jump.
bool decodeJpeg(jpeg_decompress_struct& jpeg, const Bytes& file, Bytes& rgb) {
    jpeg_error_mgr errors;
    std::jmp_buf recovery;
    jpeg.err = jpeg_std_error(&errors);
    jpeg.client_data = &recovery;
    errors.error_exit = [](j_common_ptr info) {
        info->err->output_message(info);
        std::longjmp(*static_cast<std::jmp_buf*>(info->client_data), 1);
    };
    if (setjmp(recovery)) {
        jpeg_destroy_decompress(&jpeg);
        return false;
    }
    jpeg_create_decompress(&jpeg);
    jpeg_mem_src(&jpeg, file.data(), file.size());
    jpeg_read_header(&jpeg, TRUE);
    if (jpeg.image_width != side || jpeg.image_height != side) {
        jpeg_destroy_decompress(&jpeg);
        return false;
    }
    jpeg.out_color_space = JCS_RGB;
    jpeg_start_decompress(&jpeg);
    while (jpeg.output_scanline < side) {
        JSAMPROW row = rgb.data() + jpeg.output_scanline * side * 3;
        if (jpeg_read_scanlines(&jpeg, &row, 1) != 1) {
            jpeg_destroy_decompress(&jpeg);
            return false;
        }
    }
    const bool ok = jpeg_finish_decompress(&jpeg) && errors.num_warnings == 0;
    jpeg_destroy_decompress(&jpeg);
    return ok;
}

void check(int result, const char* stage) {
    if (result != RKNN_SUCC) {
        std::fprintf(stderr, "RKNN status %d: ", result);
        throw std::runtime_error(stage);
    }
}

struct Network {
    rknn_context ctx = 0;
    rknn_output output = {};
    bool acquired = false;

    ~Network() {
        if (acquired) rknn_outputs_release(ctx, 1, &output);
        if (ctx) rknn_destroy(ctx);
    }
};

bool infer(Bytes& model, Bytes& rgb) {
    Network net;
    check(rknn_init(&net.ctx, model.data(), model.size(), 0, nullptr), "Initialize MobileNet");
    rknn_input_output_num counts = {};
    check(rknn_query(net.ctx, RKNN_QUERY_IN_OUT_NUM, &counts, sizeof(counts)), "Query tensors");
    if (counts.n_input != 1 || counts.n_output != 1)
        throw std::runtime_error("Expected one input and one output");

    rknn_tensor_attr in = {}, out = {};
    check(rknn_query(net.ctx, RKNN_QUERY_INPUT_ATTR, &in, sizeof(in)), "Query input");
    check(rknn_query(net.ctx, RKNN_QUERY_OUTPUT_ATTR, &out, sizeof(out)), "Query output");
    const auto d = in.dims;
    const bool nhwc = in.fmt == RKNN_TENSOR_NHWC && d[1] == side && d[2] == side && d[3] == 3;
    const bool nchw = in.fmt == RKNN_TENSOR_NCHW && d[1] == 3 && d[2] == side && d[3] == side;
    if (in.n_dims != 4 || d[0] != 1 || (!nhwc && !nchw) || in.n_elems != rgb.size())
        throw std::runtime_error("Expected a single 224x224 RGB input");
    std::printf("Output rank %u, elements %u\n", out.n_dims, out.n_elems);
    if (out.n_dims != 2 || out.dims[0] != 1 || out.dims[1] != 1001 || out.n_elems != 1001)
        throw std::runtime_error("Expected a 1x1001 classification vector");

    rknn_input input = {};
    input.buf = rgb.data();
    input.size = rgb.size();
    input.type = RKNN_TENSOR_UINT8;
    input.fmt = RKNN_TENSOR_NHWC;
    check(rknn_inputs_set(net.ctx, 1, &input), "Set RGB input");
    check(rknn_run(net.ctx, nullptr), "Run MobileNet");
    net.output.want_float = 1;
    check(rknn_outputs_get(net.ctx, 1, &net.output, nullptr), "Read scores");
    net.acquired = true;
    if (net.output.size != out.n_elems * sizeof(float))
        throw std::runtime_error("Unexpected output size");
    return checkScores(static_cast<const float*>(net.output.buf), out.n_elems);
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "Usage: rknn-mobilenet MODEL JPEG\n");
        return 1;
    }
    try {
        Bytes model = readFile(argv[1]);
        const Bytes image = readFile(argv[2]);
        Bytes rgb(side * side * 3);
        jpeg_decompress_struct jpeg = {};
        if (!decodeJpeg(jpeg, image, rgb))
            throw std::runtime_error(std::string("Expected a valid 224x224 JPEG: ") + argv[2]);
        if (!infer(model, rgb)) return 1;
        std::puts("MobileNet OK, top class 156 and top five verified");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
