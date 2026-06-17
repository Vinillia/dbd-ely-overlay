#ifndef _DX11_RENDER_TEXTURE_MANAGER_H
#define _DX11_RENDER_TEXTURE_MANAGER_H

#include <d3d11.h>
#include <wrl\client.h>

#include <memory>

namespace overlay::renderer::dx11
{
    struct texture_handle
    {
        ID3D11Texture2D* texture = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;
        int width = 0;
        int height = 0;
    };

    class texture_manager
    {
    public:
        texture_manager(ID3D11Device* device);

        bool load_texture_from_rgba(
            const void* rgba,
            int image_width,
            int image_height,
            ID3D11ShaderResourceView** out_srv,
            ID3D11Texture2D** out_tex_resource = nullptr);

        bool load_texture_from_memory(
            const void* data,
            size_t data_size,
            ID3D11ShaderResourceView** out_srv,
            ID3D11Texture2D** out_tex_resource,
            int* out_width,
            int* out_height);

        void release_texture(ID3D11Texture2D*& texture);
        void release_srv(ID3D11ShaderResourceView*& srv);

    private:
        Microsoft::WRL::ComPtr<ID3D11Device> _device;
    };

    extern std::unique_ptr<texture_manager> texture_manager_;
}
#endif // !_DX11_RENDER_TEXTURE_MANAGER_H
