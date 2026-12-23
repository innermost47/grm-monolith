// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>

// What the parts of the window may ask of it.
struct WindowSize
{
	std::function<float()> scale; // 1: as it is drawn
	std::function<void(float)> setScale;
	std::function<float()> largest; // that the screen can hold
	std::function<bool()> isFullScreen; // none inside a DAW
	std::function<void()> toggleFullScreen;
};
