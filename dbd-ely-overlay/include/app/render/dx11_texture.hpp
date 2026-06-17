#ifndef _DX11_TEXTURE_H
#define _DX11_TEXTURE_H

#include <d3d11.h>
#include <wrl\client.h>

namespace overlay::renderer::dx11
{
	class texture
	{
	public:
		texture() = default;
		texture(const void* rgba, int size);
		texture(const void* rgba, int width, int height);

		bool init(const void* rgba, int size);
		bool init(const void* rgba, int width, int height);

		void destroy();

		texture(const texture& other) = delete;
		texture& operator=(const texture& other) = delete;

		texture(texture&& other);
		texture& operator=(texture&& other);

		ID3D11ShaderResourceView* get_shader_view() const;

	private:
		Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> _shader_rv;
		Microsoft::WRL::ComPtr<ID3D11Texture2D> _texture;

		int _height = 0;
		int _width = 0;
	};

}
#endif // !_DX12_RENDER_TEXTURE_H
