#include <app/render/dx11.hpp>
#include <app/common/window.hpp>

#include <app/common/log/log.h>

using namespace overlay::renderer::dx11;

bool renderer::init()
{
	return create_device_d3d();
}

void renderer::shutdown()
{
	release_render_target();

	swap_chain_ = nullptr;
	context_ = nullptr;
	device_ = nullptr;

	is_device_lost_ = false;
}

bool renderer::begin_scene()
{
	if (!context_ || !render_target_view_)
		return false;

	ID3D11RenderTargetView* render_target = render_target_view_.Get();
	context_->OMSetRenderTargets(1, &render_target, nullptr);

	const float clear_color[4] =
	{
		0.0f,
		0.0f,
		0.0f,
		0.0f 
	};

	context_->ClearRenderTargetView(render_target_view_.Get(), clear_color);

	return true;
}

void renderer::end_scene()
{
}

void renderer::present()
{
	if (!swap_chain_)
		return;

	HRESULT hr = swap_chain_->Present(0, 0);

	if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
	{
		is_device_lost_ = true;
		return;
	}

	if (FAILED(hr))
	{
		logger::error("failed to present dx11 swap chain: 0x{:X}"), static_cast<unsigned int>(hr);
	}
}

bool renderer::handle_device_lost()
{
	if (!is_device_lost_)
		return true;

	HRESULT reason = S_OK;

	if (device_)
		reason = device_->GetDeviceRemovedReason();

	logger::error("dx11 device lost, reason: 0x{:X}"), static_cast<unsigned int>(reason);

	shutdown();

	return init();
}

void renderer::reset()
{
	if (!swap_chain_)
		return;

	release_render_target();

	HRESULT hr = swap_chain_->ResizeBuffers(
		0,
		0,
		0,
		DXGI_FORMAT_UNKNOWN,
		0
	);

	if (FAILED(hr))
	{
		logger::error("failed to resize dx11 swap chain buffers: 0x{:X}", static_cast<unsigned int>(hr));
		is_device_lost_ = true;
		return;
	}

	if (!create_render_target())
	{
		logger::error("failed to recreate dx11 render target");
		is_device_lost_ = true;
		return;
	}

	is_device_lost_ = false;
}

bool renderer::create_device_d3d()
{
	RECT rect = {};
	GetClientRect(window_.get_window_handle(), &rect);

	const UINT width = static_cast<UINT>(rect.right - rect.left);
	const UINT height = static_cast<UINT>(rect.bottom - rect.top);

	swap_chain_desc_ = {};
	swap_chain_desc_.BufferCount = 1;
	swap_chain_desc_.BufferDesc.Width = width;
	swap_chain_desc_.BufferDesc.Height = height;
	swap_chain_desc_.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swap_chain_desc_.BufferDesc.RefreshRate.Numerator = 60;
	swap_chain_desc_.BufferDesc.RefreshRate.Denominator = 1;
	swap_chain_desc_.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swap_chain_desc_.OutputWindow = window_.get_window_handle();
	swap_chain_desc_.SampleDesc.Count = 1;
	swap_chain_desc_.SampleDesc.Quality = 0;
	swap_chain_desc_.Windowed = TRUE;
	swap_chain_desc_.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	UINT create_device_flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;

	const D3D_FEATURE_LEVEL feature_levels[] =
	{
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
		D3D_FEATURE_LEVEL_10_1,
		D3D_FEATURE_LEVEL_10_0
	};

	HRESULT hr = D3D11CreateDeviceAndSwapChain(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		create_device_flags,
		feature_levels,
		ARRAYSIZE(feature_levels),
		D3D11_SDK_VERSION,
		&swap_chain_desc_,
		swap_chain_.GetAddressOf(),
		device_.GetAddressOf(),
		&feature_level_,
		context_.GetAddressOf()
	);

	if (FAILED(hr))
	{
		hr = D3D11CreateDeviceAndSwapChain(
			nullptr,
			D3D_DRIVER_TYPE_WARP,
			nullptr,
			create_device_flags,
			feature_levels,
			ARRAYSIZE(feature_levels),
			D3D11_SDK_VERSION,
			&swap_chain_desc_,
			swap_chain_.GetAddressOf(),
			device_.GetAddressOf(),
			&feature_level_,
			context_.GetAddressOf()
		);
	}

	if (FAILED(hr))
	{
		logger::error("failed to create dx11 device and swap chain: 0x{:X}", static_cast<unsigned int>(hr));
		return false;
	}

	if (!create_render_target())
	{
		logger::error("failed to create dx11 render target");
		return false;
	}

	is_device_lost_ = false;

	return true;
}

bool renderer::create_render_target()
{
	if (!device_ || !swap_chain_)
		return false;

	Microsoft::WRL::ComPtr<ID3D11Texture2D> back_buffer;

	HRESULT hr = swap_chain_->GetBuffer(
		0,
		IID_PPV_ARGS(back_buffer.GetAddressOf())
	);

	if (FAILED(hr))
		return false;

	hr = device_->CreateRenderTargetView(
		back_buffer.Get(),
		nullptr,
		render_target_view_.GetAddressOf()
	);

	if (FAILED(hr))
		return false;

	return true;
}

void renderer::release_render_target()
{
	if (context_)
	{
		ID3D11RenderTargetView* null_render_target = nullptr;
		context_->OMSetRenderTargets(1, &null_render_target, nullptr);
	}

	render_target_view_ = nullptr;
}