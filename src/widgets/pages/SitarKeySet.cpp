// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/SitarKeySet.h"
#include "core/engine/CoreConstants.hpp"

using namespace instrument;

SitarKeySet::SitarKeySet(UiContext &context, const juce::String &prefix, std::function<void()> onChange)
{
	for (int i = 0; i < COUNT; ++i)
	{
		const auto at = static_cast<std::size_t>(i);
		links[at] = std::make_unique<juce::ParameterAttachment>(*context.state.getParameter(prefix + juce::String(sitar::id(i))), [this, at, onChange](float value)
		{
			keys[at] = juce::roundToInt(value);
			onChange();
		});
	}
	for (auto &link : links)
		link->sendInitialUpdate();
}

bool SitarKeySet::shared(int gesture) const { return std::count(keys.begin(), keys.end(), key(gesture)) > 1; }

void SitarKeySet::assign(int gesture, int wanted)
{
	const int left = key(gesture);
	if (wanted < MIDI_NOTE_MIN || wanted > MIDI_NOTE_MAX || left == wanted)
		return;
	if (const auto owner = std::find(keys.begin(), keys.end(), wanted); owner != keys.end())
		links[static_cast<std::size_t>(owner - keys.begin())]->setValueAsCompleteGesture(static_cast<float>(left));
	links[static_cast<std::size_t>(gesture)]->setValueAsCompleteGesture(static_cast<float>(wanted));
}

void SitarKeySet::reset(int first, int end)
{
	for (int i = first; i < end; ++i)
		assign(i, sitar::defaultKey(i));
}
