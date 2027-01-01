// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/windows/WindowEye.h"
#include <algorithm>
#include <dwmapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Foundation.Metadata.h>
#include "core/video/VideoConstants.hpp"

namespace instrument
{
	namespace capture = winrt::Windows::Graphics::Capture;
	namespace graphics = winrt::Windows::Graphics::DirectX;

	namespace
	{
		constexpr int POOL = 2; // pictures the system keeps ready
		constexpr auto PIXELS = graphics::DirectXPixelFormat::B8G8R8A8UIntNormalized;

		bool has(const wchar_t *property)
		{
			return winrt::Windows::Foundation::Metadata::ApiInformation::IsPropertyPresent(L"Windows.Graphics.Capture.GraphicsCaptureSession", property);
		}
	}

	bool WindowEye::possible()
	{
		try
		{
			return capture::GraphicsCaptureSession::IsSupported();
		}
		catch (...) // an older Windows does not know the question
		{
			return false;
		}
	}

	WindowEye::WindowEye(HWND wanted) : window(wanted)
	{
		winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT | D3D11_CREATE_DEVICE_VIDEO_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
			card.put(), nullptr, context.put()));
		card.as<ID3D11Multithread>()->SetMultithreadProtected(TRUE);
		films = card.as<ID3D11VideoDevice>();
		filming = context.as<ID3D11VideoContext>();
		winrt::com_ptr<::IInspectable> wrapped;
		winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(card.as<IDXGIDevice>().get(), wrapped.put()));
		shared = wrapped.as<graphics::Direct3D11::IDirect3DDevice>();

		const auto factory = winrt::get_activation_factory<capture::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
		winrt::check_hresult(factory->CreateForWindow(window, winrt::guid_of<ABI::Windows::Graphics::Capture::IGraphicsCaptureItem>(), winrt::put_abi(item)));
		held = item.Size();
		pool = capture::Direct3D11CaptureFramePool::CreateFreeThreaded(shared, PIXELS, POOL, held);
		session = pool.CreateCaptureSession(item);
		try // the coloured edge that Windows draws round what is filmed: it is not in the film, and may have to stay
		{
			if (has(L"IsBorderRequired"))
				session.IsBorderRequired(false);
		}
		catch (...)
		{
		}
		session.StartCapture();
	}

	WindowEye::~WindowEye()
	{
		try
		{
			if (session)
				session.Close();
			if (pool)
				pool.Close();
		}
		catch (...) // the card or the window went first
		{
		}
	}

	RECT WindowEye::inner(PictureSize whole) const
	{
		RECT outer{}, client{};
		POINT corner{};
		if (FAILED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &outer, sizeof outer)) || !GetClientRect(window, &client) || !ClientToScreen(window, &corner) || client.right <= 0 || client.bottom <= 0)
			return {0, 0, whole.width, whole.height};
		RECT found;
		found.left = std::clamp<LONG>(corner.x - outer.left, 0, whole.width - 1);
		found.top = std::clamp<LONG>(corner.y - outer.top, 0, whole.height - 1);
		found.right = std::clamp<LONG>(found.left + client.right, found.left + 1, whole.width);
		found.bottom = std::clamp<LONG>(found.top + client.bottom, found.top + 1, whole.height);
		return found;
	}

	bool WindowEye::look()
	{
		capture::Direct3D11CaptureFrame newest{nullptr};
		while (const auto next = pool.TryGetNextFrame())
			newest = next;
		if (newest == nullptr)
			return last != nullptr;
		const auto now = newest.ContentSize();
		winrt::com_ptr<ID3D11Texture2D> seen;
		winrt::check_hresult(newest.Surface().as<::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>()->GetInterface(IID_PPV_ARGS(seen.put())));
		D3D11_TEXTURE2D_DESC look{};
		seen->GetDesc(&look);
		const PictureSize whole{static_cast<int>(look.Width), static_cast<int>(look.Height)}, shown{std::min<int>(now.Width, whole.width), std::min<int>(now.Height, whole.height)};
		if (last == nullptr || source != whole)
		{
			look.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
			look.MiscFlags = 0;
			look.Usage = D3D11_USAGE_DEFAULT;
			look.CPUAccessFlags = 0;
			last = nullptr;
			winrt::check_hresult(card->CreateTexture2D(&look, nullptr, last.put()));
			source = whole;
			maker = nullptr;
		}
		context->CopyResource(last.get(), seen.get());
		if (!shown.empty() && !IsIconic(window))
		{
			part = inner(shown);
			inside = {static_cast<int>(part.right - part.left), static_cast<int>(part.bottom - part.top)};
		}
		if (now != held && now.Width > 0 && now.Height > 0) // the window was pulled: the next pictures have its new size
		{
			held = now;
			newest = nullptr;
			pool.Recreate(shared, PIXELS, POOL, held);
		}
		return true;
	}

	void WindowEye::prepare(PictureSize wanted)
	{
		if (maker != nullptr && canvas == wanted)
			return;
		canvas = wanted;
		D3D11_VIDEO_PROCESSOR_CONTENT_DESC content{};
		content.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
		content.InputFrameRate = content.OutputFrameRate = {video::PICTURES, 1};
		content.InputWidth = static_cast<UINT>(source.width);
		content.InputHeight = static_cast<UINT>(source.height);
		content.OutputWidth = static_cast<UINT>(canvas.width);
		content.OutputHeight = static_cast<UINT>(canvas.height);
		content.Usage = D3D11_VIDEO_USAGE_OPTIMAL_QUALITY;
		ways = nullptr;
		maker = nullptr;
		winrt::check_hresult(films->CreateVideoProcessorEnumerator(&content, ways.put()));
		winrt::check_hresult(films->CreateVideoProcessor(ways.get(), 0, maker.put()));
		D3D11_VIDEO_PROCESSOR_COLOR_SPACE screen{}, film{};
		film.YCbCr_Matrix = 1; // BT.709
		film.Nominal_Range = D3D11_VIDEO_PROCESSOR_NOMINAL_RANGE_16_235;
		filming->VideoProcessorSetStreamColorSpace(maker.get(), 0, &screen);
		filming->VideoProcessorSetOutputColorSpace(maker.get(), &film);
		filming->VideoProcessorSetStreamAutoProcessingMode(maker.get(), 0, FALSE); // no driver embellishes it
		D3D11_VIDEO_COLOR black{};
		black.RGBA = {0.0f, 0.0f, 0.0f, 1.0f};
		filming->VideoProcessorSetOutputBackgroundColor(maker.get(), FALSE, &black);
	}

	void WindowEye::draw(ID3D11Texture2D *into, UINT slice, PictureSize wanted)
	{
		prepare(wanted);
		D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC from{};
		from.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;
		winrt::com_ptr<ID3D11VideoProcessorInputView> read;
		winrt::check_hresult(films->CreateVideoProcessorInputView(last.get(), ways.get(), &from, read.put()));
		D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC to{};
		D3D11_TEXTURE2D_DESC target{};
		into->GetDesc(&target);
		if (target.ArraySize > 1)
		{
			to.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2DARRAY;
			to.Texture2DArray.FirstArraySlice = slice;
			to.Texture2DArray.ArraySize = 1;
		}
		else
			to.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2D;
		winrt::com_ptr<ID3D11VideoProcessorOutputView> write;
		winrt::check_hresult(films->CreateVideoProcessorOutputView(into, ways.get(), &to, write.put()));

		const double scale = std::min({1.0 * canvas.width / inside.width, 1.0 * canvas.height / inside.height});
		const LONG width = std::min<LONG>(canvas.width, std::lround(inside.width * scale)), height = std::min<LONG>(canvas.height, std::lround(inside.height * scale));
		RECT place{(canvas.width - width) / 2, (canvas.height - height) / 2, 0, 0};
		place.right = place.left + width;
		place.bottom = place.top + height;
		filming->VideoProcessorSetStreamSourceRect(maker.get(), 0, TRUE, &part);
		filming->VideoProcessorSetStreamDestRect(maker.get(), 0, TRUE, &place);
		D3D11_VIDEO_PROCESSOR_STREAM stream{};
		stream.Enable = TRUE;
		stream.pInputSurface = read.get();
		winrt::check_hresult(filming->VideoProcessorBlt(maker.get(), write.get(), 0, 1, &stream));
	}
}
