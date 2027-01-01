// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/video/windows/WindowsMedia.h"
#include <cstdint>
#include <filesystem>
#include "models/video/PictureSize.hpp"

namespace instrument
{
	// A film on its way to its file: H.264 made by the graphics card when it can, AAC, in an MP4 that is written piece by piece, so that
	// what was filmed is never lost. Throws winrt::hresult_error.
	class Mp4Writer
	{
	public:
		Mp4Writer(const std::filesystem::path &target, ID3D11Device *card, PictureSize size, int soundRate);

		winrt::com_ptr<IMFSample> blank(winrt::com_ptr<ID3D11Texture2D> &canvas, UINT &slice); // null while every one is at work
		void picture(IMFSample *drawn, double at, double lasts);								// s
		void sound(const std::int16_t *frames, int count);
		void finish();

	private:
		const int rate;
		winrt::com_ptr<IMFDXGIDeviceManager> manager;
		winrt::com_ptr<IMFVideoSampleAllocatorEx> blanks;
		winrt::com_ptr<IMFSinkWriter> writer;
		DWORD pictures = 0, sounds = 0;
		std::int64_t heard = 0; // frames
	};
}
