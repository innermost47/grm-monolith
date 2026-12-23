// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "PluginEditor.h"
#include "WorkAreaWindow.h"
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

class StandaloneWindow final : public WorkAreaWindow<juce::StandaloneFilterWindow>
{
public:
	template <class... Args>
	explicit StandaloneWindow(Args &&...args) : WorkAreaWindow(std::forward<Args>(args)...)
	{
		// The home of the instrument does what this menu did.
		for (auto *child : getChildren())
			if (auto *button = dynamic_cast<juce::TextButton *>(child); button != nullptr && button->getButtonText() == "Options")
				button->setVisible(false);
	}

	void closeButtonPressed() override
	{
		auto finish = [safe = juce::Component::SafePointer<StandaloneWindow>(this)]
		{
			if (safe != nullptr)
				safe->juce::StandaloneFilterWindow::closeButtonPressed();
		};
		if (auto *editor = dynamic_cast<GrmMonolithPluginEditor *>(getAudioProcessor()->getActiveEditor()))
			editor->requestStandaloneClose(std::move(finish));
		else
			finish();
	}
};
