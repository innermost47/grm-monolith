// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "Modal.h"
#include "SingerMenu.h"
#include "core/VocalConstants.hpp"
#include "models/ModuleGeom.hpp"

// The source of the Voice exciter. The harmonic it focuses on the vocal
// tract is a BODY knob next to Vowel, so it can be played and modulated.
class VoiceDialog final : public Modal
{
public:
	VoiceDialog(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const juce::String &module)
		: Modal(module + " / Voice"), style(addParameterMenu(state, prefix + instrument::vocal::STYLE_ID)),
		  air(addParameterMenu(state, prefix + instrument::vocal::AIR_ID)),
		  throat(addParameterMenu(state, prefix + instrument::vocal::THROAT_ID)),
		  styleBinding(*state.getParameter(prefix + instrument::vocal::STYLE_ID), [this](float value)
		  {
			  mode = juce::roundToInt(value);
			  refresh();
		  }),
		  bodyBinding(*state.getParameter(prefix + "geom"), [this](float value)
		  {
			  tract = juce::roundToInt(value) == instrument::GEOM_VOCAL_TRACT;
			  refresh();
		  })
	{
		style.setTooltip("Choose a choir, a single singer or an overtone drone.");
		air.setTooltip("Source harmonics-to-noise ratio. Lower values add more air.");
		throat.setTooltip("The folds above the vocal folds. Squeezed: they beat with them, as in Mongolian singing. Kargyraa: once every two periods, an octave below the key. Pressed sets how hard.");
		addControl(std::make_unique<SingerMenu>(state, prefix));
		addButton("Done");
		bodyBinding.sendInitialUpdate();
		styleBinding.sendInitialUpdate();
	}

private:
	void refresh()
	{
		const bool classic = mode == instrument::vocal::Legacy;
		const bool focused = mode == instrument::vocal::Overtone;
		air.setEnabled(!classic);
		throat.setEnabled(!classic);
		if (classic)
			setMessage("Original 0.6.0 choir with fixed breath noise. Select Choir for a clean pad.");
		else if (focused && tract)
			setMessage("Hold a low note and turn Harmonic, next to Vowel. Try A at 110 Hz with a 0.17 m tract. Lower HNR adds air.");
		else if (focused)
			setMessage("Select Vocal Tract to focus a harmonic. Other bodies hear a steady solo voice. Lower HNR adds air.");
		else
			setMessage("Choir layers three singers. Solo holds one steady voice. Lower HNR adds air. For a second pitch, select Overtone with Vocal Tract.");
	}

	juce::ComboBox &style, &air, &throat;
	int mode = instrument::vocal::Choir;
	bool tract = false;
	juce::ParameterAttachment styleBinding, bodyBinding;
};
