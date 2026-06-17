#ifndef KAINE_RENDER_DX11_HPP
#define KAINE_RENDER_DX11_HPP

#include <d3d11.h>
#include <dxgi.h>

#include <wrl/client.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace overlay::platform
{
	class window;
}

namespace overlay::renderer::dx11
{
	class renderer
	{
	public:
		explicit renderer(overlay::platform::window& window) :
			window_(window)
		{
			init();
		}

		bool init();
		void shutdown();

		bool begin_scene();
		void end_scene();
		void present();

		bool handle_device_lost();
		void reset();

		ID3D11Device* get_device()
		{
			return device_.Get();
		}

		ID3D11DeviceContext* get_context()
		{
			return context_.Get();
		}

		IDXGISwapChain* get_swap_chain()
		{
			return swap_chain_.Get();
		}

		ID3D11RenderTargetView* get_render_target_view()
		{
			return render_target_view_.Get();
		}

		bool is_device_lost() const
		{
			return is_device_lost_;
		}

	private:
		bool create_device_d3d();
		bool create_render_target();
		void release_render_target();

	private:
		overlay::platform::window& window_;

		Microsoft::WRL::ComPtr<ID3D11Device> device_ = nullptr;
		Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_ = nullptr;
		Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain_ = nullptr;
		Microsoft::WRL::ComPtr<ID3D11RenderTargetView> render_target_view_ = nullptr;

		DXGI_SWAP_CHAIN_DESC swap_chain_desc_ = {};
		D3D_FEATURE_LEVEL feature_level_ = D3D_FEATURE_LEVEL_11_0;

		bool is_device_lost_ = false;
	};
}

#endif // KAINE_RENDER_DX11_HPP