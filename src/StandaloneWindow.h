// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "PluginEditor.h"
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

class StandaloneWindow final : public juce::StandaloneFilterWindow
{
public:
	using juce::StandaloneFilterWindow::StandaloneFilterWindow;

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
