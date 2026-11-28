/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#define STBI_ONLY_PNG
#define STBI_WINDOWS_UTF8
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

struct Vec3 {
    float x, y, z;

    Vec3 operator+(Vec3 other) const { return {x + other.x, y + other.y, z + other.z}; }
    Vec3 operator*(float scale) const { return {x * scale, y * scale, z * scale}; }
};

float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 normalize(Vec3 v) { return v * (1.0f / std::sqrt(dot(v, v))); }

struct Face {
    const char* filename;
    Vec3 forward;
    Vec3 right;
    Vec3 down;
};

// Image rows follow the Cubemap upload order used by Ceto.
constexpr std::array<Face, 6> faces{{
    {"skyX.png",  { 1,  0,  0}, { 0, 0, -1}, {0, -1,  0}},
    {"skyNX.png", {-1,  0,  0}, { 0, 0,  1}, {0, -1,  0}},
    {"skyY.png",  { 0,  1,  0}, { 1, 0,  0}, {0,  0,  1}},
    {"skyNY.png", { 0, -1,  0}, { 1, 0,  0}, {0,  0, -1}},
    {"skyZ.png",  { 0,  0,  1}, { 1, 0,  0}, {0, -1,  0}},
    {"skyNZ.png", { 0,  0, -1}, {-1, 0,  0}, {0, -1,  0}},
}};

Vec3 texelDirection(int face, int x, int y, int size) {
    const float u = 2.0f * (x + 0.5f) / size - 1.0f;
    const float v = 2.0f * (y + 0.5f) / size - 1.0f;
    return faces[face].forward + faces[face].right * u + faces[face].down * v;
}

struct CubeCoordinates {
    int face;
    float x;
    float y;
};

CubeCoordinates projectToFace(Vec3 direction, int size) {
    const float x = std::abs(direction.x);
    const float y = std::abs(direction.y);
    const float z = std::abs(direction.z);
    const int face = x >= y && x >= z ? (direction.x >= 0 ? 0 : 1)
                   : y >= z ? (direction.y >= 0 ? 2 : 3)
                            : (direction.z >= 0 ? 4 : 5);
    const auto& basis = faces[face];
    const float scale = 1.0f / dot(direction, basis.forward);
    return {face, (dot(direction, basis.right) * scale + 1.0f) * size * 0.5f - 0.5f,
                  (dot(direction, basis.down) * scale + 1.0f) * size * 0.5f - 0.5f};
}

struct CubeMap {
    int size = 0;
    std::array<std::vector<Vec3>, 6> pixels;

    Vec3 texel(int face, int x, int y) const {
        if (x < 0 || x >= size || y < 0 || y >= size) {
            const auto neighbor = projectToFace(texelDirection(face, x, y, size), size);
            face = neighbor.face;
            x = std::clamp(static_cast<int>(std::lround(neighbor.x)), 0, size - 1);
            y = std::clamp(static_cast<int>(std::lround(neighbor.y)), 0, size - 1);
        }
        return pixels[face][static_cast<std::size_t>(y) * size + x];
    }

    Vec3 sample(Vec3 direction) const {
        const auto uv = projectToFace(direction, size);
        const int x = static_cast<int>(std::floor(uv.x));
        const int y = static_cast<int>(std::floor(uv.y));
        const float u = uv.x - x;
        const float v = uv.y - y;
        const Vec3 row0 = texel(uv.face, x, y) * (1.0f - u) + texel(uv.face, x + 1, y) * u;
        const Vec3 row1 = texel(uv.face, x, y + 1) * (1.0f - u) + texel(uv.face, x + 1, y + 1) * u;
        return row0 * (1.0f - v) + row1 * v;
    }
};

enum class Encoding { Srgb, Linear };

float decode(std::uint16_t channel, Encoding encoding) {
    const float value = channel / 65535.0f;
    if (encoding == Encoding::Linear)
        return value;
    return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
}

CubeMap loadCubeMap(const fs::path& directory, Encoding encoding) {
    CubeMap cube;
    for (std::size_t face = 0; face < faces.size(); ++face) {
        const auto path = directory / faces[face].filename;
        int width, height, channels;
        std::unique_ptr<stbi_us, decltype(&stbi_image_free)> image(
            stbi_load_16(path.u8string().c_str(), &width, &height, &channels, 3), stbi_image_free);
        if (!image)
            throw std::runtime_error("Cannot read " + path.u8string());
        if (width != height || (cube.size != 0 && width != cube.size))
            throw std::runtime_error("Expected six equal square faces: " + path.u8string());

        cube.size = width;
        auto& pixels = cube.pixels[face];
        pixels.resize(static_cast<std::size_t>(width) * height);
        for (std::size_t i = 0; i < pixels.size(); ++i) {
            const auto* rgb = image.get() + i * 3;
            pixels[i] = {decode(rgb[0], encoding), decode(rgb[1], encoding), decode(rgb[2], encoding)};
        }
    }
    return cube;
}

float radicalInverse(unsigned int bits) {
    float value = 0.0f;
    for (float scale = 0.5f; bits; scale *= 0.5f, bits >>= 1)
        value += (bits & 1u) * scale;
    return value;
}

struct WeightedDirection {
    Vec3 local;
    float weight;
};

std::vector<WeightedDirection> makeGgxSamples(float roughness, int sample_count) {
    std::vector<WeightedDirection> samples;
    if (roughness == 0.0f)
        return samples;
    samples.reserve(sample_count);
    const float alpha_squared = roughness * roughness * roughness * roughness;
    constexpr float tau = 6.28318530718f;
    for (int i = 0; i < sample_count; ++i) {
        const float u = radicalInverse(i);
        const float phi = tau * (static_cast<float>(i) / sample_count);
        const float denominator = 1.0f - u + alpha_squared * u;
        const float cos_theta = std::sqrt((1.0f - u) / denominator);
        const float sin_theta = std::sqrt(alpha_squared * u / denominator);
        // Reflect the local view direction (0, 0, 1) about the sampled half-vector.
        const float weight = 2.0f * cos_theta * cos_theta - 1.0f;
        if (weight > 0.0f) {
            const float xy = 2.0f * cos_theta * sin_theta;
            samples.push_back({{xy * std::cos(phi), xy * std::sin(phi), weight}, weight});
        }
    }
    return samples;
}

Vec3 filter(const CubeMap& source, Vec3 direction, const std::vector<WeightedDirection>& samples) {
    if (samples.empty())
        return source.sample(direction);

    const Vec3 up = std::abs(direction.z) < 0.999f ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    const Vec3 tangent = normalize(cross(up, direction));
    const Vec3 bitangent = cross(direction, tangent);

    Vec3 sum{};
    float weight_sum = 0.0f;
    for (const auto& sample : samples) {
        const Vec3 l = tangent * sample.local.x + bitangent * sample.local.y + direction * sample.local.z;
        sum = sum + source.sample(l) * sample.weight;
        weight_sum += sample.weight;
    }
    return sum * (1.0f / weight_sum);
}

void appendBigEndian(Bytes& bytes, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8)
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}

void appendChunk(Bytes& png, const char (&type)[5], const Bytes& data) {
    appendBigEndian(png, static_cast<std::uint32_t>(data.size()));
    const auto start = png.size();
    png.insert(png.end(), type, type + 4);
    png.insert(png.end(), data.begin(), data.end());

    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = start; i < png.size(); ++i) {
        crc ^= png[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    appendBigEndian(png, ~crc);
}

// Encode RGB8 scanlines as PNG with stored DEFLATE blocks.
void writePng(const fs::path& path, int size, const Bytes& scanlines) {
    Bytes zlib{0x78, 0x01};
    for (std::size_t offset = 0; offset < scanlines.size();) {
        const auto length = static_cast<std::uint16_t>(
            std::min<std::size_t>(65535, scanlines.size() - offset));
        const auto complement = static_cast<std::uint16_t>(~length);
        const std::size_t end = offset + length;
        zlib.insert(zlib.end(), {static_cast<std::uint8_t>(end == scanlines.size()),
                               static_cast<std::uint8_t>(length), static_cast<std::uint8_t>(length >> 8),
                               static_cast<std::uint8_t>(complement), static_cast<std::uint8_t>(complement >> 8)});
        zlib.insert(zlib.end(), scanlines.begin() + offset, scanlines.begin() + end);
        offset = end;
    }

    std::uint32_t a = 1, b = 0;
    for (const auto value : scanlines) {
        a = (a + value) % 65521u;
        b = (b + a) % 65521u;
    }
    appendBigEndian(zlib, (b << 16) | a);

    Bytes png{137, 80, 78, 71, 13, 10, 26, 10};
    Bytes header;
    appendBigEndian(header, size);
    appendBigEndian(header, size);
    header.insert(header.end(), {8, 2, 0, 0, 0});
    appendChunk(png, "IHDR", header);
    appendChunk(png, "gAMA", {0, 1, 134, 160}); // gamma = 1.0
    appendChunk(png, "IDAT", zlib);
    appendChunk(png, "IEND", {});

    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char*>(png.data()), png.size());
    output.close();
    if (!output)
        throw std::runtime_error("Cannot write " + path.u8string());
}

void bakeLevel(const CubeMap& source, const fs::path& directory, int size, float roughness, int sample_count) {
    fs::create_directories(directory);
    const auto samples = makeGgxSamples(roughness, sample_count);
    Bytes scanlines;
    scanlines.reserve(static_cast<std::size_t>(size) * (1 + 3 * static_cast<std::size_t>(size)));
    for (int face = 0; face < static_cast<int>(faces.size()); ++face) {
        scanlines.clear();
        for (int y = 0; y < size; ++y) {
            scanlines.push_back(0); // PNG filter type: None.
            for (int x = 0; x < size; ++x) {
                const Vec3 direction = normalize(texelDirection(face, x, y, size));
                const Vec3 color = filter(source, direction, samples);
                for (float channel : {color.x, color.y, color.z})
                    scanlines.push_back(static_cast<std::uint8_t>(std::lround(std::clamp(channel, 0.0f, 1.0f) * 255)));
            }
        }
        writePng(directory / faces[face].filename, size, scanlines);
    }
    std::cout << directory.u8string() << ": " << size << "x" << size << ", roughness " << roughness << '\n';
}

struct Options {
    fs::path input;
    fs::path output;
    int size = 128;
    int sample_count = 1024;
    int levels = 0;
    float roughness = 0.5f;
    Encoding encoding = Encoding::Srgb;
};

int positiveInteger(const std::string& value) {
    std::size_t consumed;
    const int result = std::stoi(value, &consumed);
    if (consumed != value.size() || result < 1)
        throw std::runtime_error("Expected a positive integer: " + value);
    return result;
}

Options parseOptions(int argc, char** argv) {
    Options options;
    bool has_roughness = false;
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (i + 1 == argc)
            throw std::runtime_error("Missing value for " + key);
        const std::string value = argv[++i];
        if (key == "--input")
            options.input = fs::u8path(value);
        else if (key == "--output")
            options.output = fs::u8path(value);
        else if (key == "--size")
            options.size = positiveInteger(value);
        else if (key == "--samples")
            options.sample_count = positiveInteger(value);
        else if (key == "--levels")
            options.levels = positiveInteger(value);
        else if (key == "--roughness") {
            std::size_t consumed;
            options.roughness = std::stof(value, &consumed);
            if (consumed != value.size() || !std::isfinite(options.roughness)
                || options.roughness < 0.0f || options.roughness > 1.0f)
                throw std::runtime_error("Roughness must be between 0 and 1");
            has_roughness = true;
        } else if (key == "--input-color-space" && (value == "srgb" || value == "linear"))
            options.encoding = value == "srgb" ? Encoding::Srgb : Encoding::Linear;
        else
            throw std::runtime_error("Unknown option or invalid value: " + key + " " + value);
    }

    if (options.input.empty() || options.output.empty())
        throw std::runtime_error("--input and --output are required");
    if (options.levels && has_roughness)
        throw std::runtime_error("Choose either --levels or --roughness");

    int max_levels = 1;
    for (int size = options.size; size > 1; size /= 2)
        ++max_levels;
    if (options.levels > max_levels)
        throw std::runtime_error("Too many mip levels for --size");
    // A stored PNG IDAT chunk must fit the PNG chunk length limit.
    const auto size = static_cast<std::uint64_t>(options.size);
    if (size * (1 + 3 * size) > 0x7fff0000u)
        throw std::runtime_error("--size is too large for the PNG writer");
    return options;
}

void printUsage() {
    std::cout << "Usage: ceto-prefilter-env --input DIR --output DIR\n"
                 "    [--size 128] [--samples 1024] [--roughness 0.5 | --levels N]\n"
                 "    [--input-color-space srgb|linear]\n"
                 "Writes six linear RGB8 PNG faces per level. --levels writes mip0, mip1, etc.\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        printUsage();
        return EXIT_SUCCESS;
    }

    try {
        const auto options = parseOptions(argc, argv);
        const auto source = loadCubeMap(options.input, options.encoding);
        const int levels = std::max(1, options.levels);
        int size = options.size;
        for (int level = 0; level < levels; ++level) {
            const auto directory = options.levels
                ? options.output / ("mip" + std::to_string(level)) : options.output;
            if (fs::exists(directory) && fs::equivalent(options.input, directory))
                throw std::runtime_error("The output cannot overwrite the input faces");
            const float roughness = options.levels
                ? static_cast<float>(level) / std::max(1, levels - 1) : options.roughness;
            bakeLevel(source, directory, size, roughness, options.sample_count);
            size /= 2;
        }
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        printUsage();
        return EXIT_FAILURE;
    }
}
