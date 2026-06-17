#pragma once

#include <app/render/dx11_texture.hpp>

#include <memory>
#include <vector>
#include <string_view>

namespace overlay::renderer
{
    class image
    {
        using render_texture = dx11::texture;

    public:
        struct image_data
        {
            int width = 0;
            int height = 0;

            std::unique_ptr<render_texture> texture;
        };

    public:
        image();
        explicit image(std::string_view filename);
        ~image();

        bool load(std::string_view filename);
        bool load(const unsigned char* raw, int size);

        render_texture* get_texture() const;

        int width() const;
        int height() const;

        bool empty() const;

    private:
        std::vector<unsigned char> _bytes;
        image_data _data;
    };
}