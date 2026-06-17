#include <app/render/dx11_texture_manager.hpp>

#include <d3d11.h>
#include <wrl/client.h>
#include "stb/stb_image.h"

#include <memory>

using namespace overlay::renderer::dx11;

std::unique_ptr<texture_manager> overlay::renderer::dx11::texture_manager_;

texture_manager::texture_manager(ID3D11Device* device) : _device(device)
{
}

bool texture_manager::load_texture_from_rgba(const void* rgba, int image_width, int image_height, ID3D11ShaderResourceView** out_srv, ID3D11Texture2D** out_tex_resource)
{
    if (!rgba || !_device || !out_srv || image_width <= 0 || image_height <= 0)
        return false;

    *out_srv = nullptr;

    if (out_tex_resource)
        *out_tex_resource = nullptr;

    D3D11_TEXTURE2D_DESC tex_desc = {};
    tex_desc.Width = static_cast<UINT>(image_width);
    tex_desc.Height = static_cast<UINT>(image_height);
    tex_desc.MipLevels = 1;
    tex_desc.ArraySize = 1;
    tex_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    tex_desc.SampleDesc.Count = 1;
    tex_desc.SampleDesc.Quality = 0;
    tex_desc.Usage = D3D11_USAGE_DEFAULT;
    tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    tex_desc.CPUAccessFlags = 0;
    tex_desc.MiscFlags = 0;

    D3D11_SUBRESOURCE_DATA init_data = {};
    init_data.pSysMem = rgba;
    init_data.SysMemPitch = static_cast<UINT>(image_width * 4);
    init_data.SysMemSlicePitch = 0;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    HRESULT hr = _device->CreateTexture2D(&tex_desc, &init_data, texture.GetAddressOf());
    if (FAILED(hr))
        return false;

    D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
    srv_desc.Format = tex_desc.Format;
    srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srv_desc.Texture2D.MostDetailedMip = 0;
    srv_desc.Texture2D.MipLevels = 1;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
    hr = _device->CreateShaderResourceView(texture.Get(), &srv_desc, srv.GetAddressOf());
    if (FAILED(hr))
        return false;

    *out_srv = srv.Detach();

    if (out_tex_resource)
        *out_tex_resource = texture.Detach();

    return true;
}

bool texture_manager::load_texture_from_memory(const void* data, size_t data_size, ID3D11ShaderResourceView** out_srv, ID3D11Texture2D** out_tex_resource, int* out_width, int* out_height)
{
    if (!data || !_device || !out_srv || !out_width || !out_height)
        return false;

    *out_srv = nullptr;
    *out_width = 0;
    *out_height = 0;

    if (out_tex_resource)
        *out_tex_resource = nullptr;

    int image_width = 0;
    int image_height = 0;

    using stbi_image_ptr = std::unique_ptr<unsigned char, decltype(&stbi_image_free)>;
    stbi_image_ptr image_data(
        stbi_load_from_memory(
            static_cast<const unsigned char*>(data),
            static_cast<int>(data_size),
            &image_width,
            &image_height,
            nullptr,
            4),
        stbi_image_free);

    if (!image_data)
        return false;

    if (!load_texture_from_rgba(
        image_data.get(),
        image_width,
        image_height,
        out_srv,
        out_tex_resource))
    {
        return false;
    }

    *out_width = image_width;
    *out_height = image_height;
    return true;
}

void texture_manager::release_texture(ID3D11Texture2D*& texture)
{
    if (texture)
    {
        texture->Release();
        texture = nullptr;
    }
}

void texture_manager::release_srv(ID3D11ShaderResourceView*& srv)
{
    if (srv)
    {
        srv->Release();
        srv = nullptr;
    }
}
