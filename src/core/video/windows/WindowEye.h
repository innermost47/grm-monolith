// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/video/windows/WindowsMedia.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include "models/video/PictureSize.hpp"

namespace instrument
{
	// Looks at one window, even behind others, without its title bar. All of it happens on the graphics card: neither the window nor the
	// processor waits. Throws winrt::hresult_error.
	class WindowEye
	{
	public:
		explicit WindowEye(HWND window);
		~WindowEye();
		WindowEye(const WindowEye &) = delete;
		WindowEye &operator=(const WindowEye &) = delete;

		static bool possible();
		ID3D11Device *device() const { return card.get(); }
		PictureSize size() const { return inside; } // of the last look
		bool look();								// takes what is there now; false as long as nothing was ever seen
		void draw(ID3D11Texture2D *into, UINT slice, PictureSize canvas); // whole, in the middle, as a film keeps its colours

	private:
		void prepare(PictureSize canvas);
		RECT inner(PictureSize whole) const; // where the window is in its picture, without its frame

		const HWND window;
		winrt::com_ptr<ID3D11Device> card;
		winrt::com_ptr<ID3D11DeviceContext> context;
		winrt::com_ptr<ID3D11VideoDevice> films;
		winrt::com_ptr<ID3D11VideoContext> filming;
		winrt::com_ptr<ID3D11VideoProcessorEnumerator> ways;
		winrt::com_ptr<ID3D11VideoProcessor> maker;
		winrt::com_ptr<ID3D11Texture2D> last; // the picture that is kept until the next one
		winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice shared{nullptr};
		winrt::Windows::Graphics::Capture::GraphicsCaptureItem item{nullptr};
		winrt::Windows::Graphics::Capture::Direct3D11CaptureFramePool pool{nullptr};
		winrt::Windows::Graphics::Capture::GraphicsCaptureSession session{nullptr};
		winrt::Windows::Graphics::SizeInt32 held{};
		PictureSize inside, source, canvas;
		RECT part{};
	};
}
