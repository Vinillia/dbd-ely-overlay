#include <app/common/image.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"

#include <fstream>
#include <vector>
#include <string>
#include <memory>
#include <string_view>
#include <utility>

using namespace overlay::renderer;

static std::vector<unsigned char> read_file_binary(std::string_view path)
{
    std::ifstream file(std::string(path), std::ios::binary);

    if (!file)
        return {};

    file.seekg(0, std::ios::end);
    size_t size = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> data(size);
    file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size));

    return data;
}

image::image()
{}

image::image(std::string_view filename)
{
    load(filename);
}

image::~image()
{}

bool image::load(std::string_view filename)
{
    _bytes = read_file_binary(filename);

    if (_bytes.empty())
        return false;

    return load(_bytes.data(), static_cast<int>(_bytes.size()));
}

bool image::load(const unsigned char* raw, int size)
{
    if (!raw || size <= 0)
        return false;

    int width = 0;
    int height = 0;
    int comp = 0;

    unsigned char* pixels = stbi_load_from_memory(
        raw,
        size,
        &width,
        &height,
        &comp,
        4
    );

    if (!pixels || width <= 0 || height <= 0)
    {
        if (pixels)
            stbi_image_free(pixels);

        return false;
    }

    image_data result = {};
    result.width = width;
    result.height = height;
    result.texture = std::make_unique<render_texture>(pixels, width, height);

    stbi_image_free(pixels);

    _data = std::move(result);

    return true;
}

image::render_texture* image::get_texture() const
{
    return _data.texture.get();
}

int image::width() const
{
    return _data.width;
}

int image::height() const
{
    return _data.height;
}

bool image::empty() const
{
    return _data.texture == nullptr;
}