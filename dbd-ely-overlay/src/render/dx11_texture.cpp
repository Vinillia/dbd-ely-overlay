#include <app/render/dx11_texture.hpp>
#include <app/render/dx11_texture_manager.hpp>

using namespace overlay::renderer::dx11;

texture::texture(const void* rgba, int size)
{
	init(rgba, size);
}

texture::texture(const void* rgba, int width, int height)
{
	init(rgba, width, height);
}

bool texture::init(const void* rgba, int size)
{
	return texture_manager_->load_texture_from_memory(rgba, size, _shader_rv.GetAddressOf(), _texture.GetAddressOf(), &_width, &_height);
}

bool texture::init(const void* rgba, int width, int height)
{
	bool ok = texture_manager_->load_texture_from_rgba(rgba, width, height, _shader_rv.GetAddressOf(), _texture.GetAddressOf());
	
	if (ok)
	{
		_width = width;
		_height = height;
	}

	return ok;
}

texture::texture(texture&& other)
{
	if (this == &other)
		return;

	_shader_rv = std::move(other._shader_rv);
	_texture = std::move(other._texture);

	_height = other._height;
	_width = other._width;
}

texture& texture::operator=(texture&& other)
{
	if (this == &other)
		return *this;

	_shader_rv = std::move(other._shader_rv);
	_texture = std::move(other._texture);

	_height = other._height;
	_width = other._width;
	return *this;
}

ID3D11ShaderResourceView* texture::get_shader_view() const
{
	return _shader_rv.Get();
}
