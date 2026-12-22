// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>

// Windows stretches a maximised window over the taskbar unless its style can be maximised. The style is
// declared here for a window whose title bar shows no such button.
template <class Base>
class WorkAreaWindow : public Base
{
public:
	template <class... Args>
	explicit WorkAreaWindow(Args &&...args) : Base(std::forward<Args>(args)...)
	{
		// The base constructor opened its peer before this class could answer for the style.
		this->recreateDesktopWindow();
	}

	int getDesktopWindowStyleFlags() const override
	{
		return Base::getDesktopWindowStyleFlags() | juce::ComponentPeer::windowHasMaximiseButton;
	}
};
