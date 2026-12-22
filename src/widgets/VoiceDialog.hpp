// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "Modal.h"
#include "SingerMenu.h"
#include "core/VocalConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "models/Breathing.hpp"
#include "models/ModuleGeom.hpp"

// The source of the Voice exciter. The harmonic it focuses on the vocal
// tract is a BODY knob, so it can be played and modulated.
class VoiceDialog final : public Modal
{
public:
	VoiceDialog(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const juce::String &module)
		: Modal(module + " / Voice"), style(addParameterMenu(state, prefix + instrument::vocal::STYLE_ID)),
		  air(addParameterMenu(state, prefix + instrument::vocal::AIR_ID)),
		  throat(addParameterMenu(state, prefix + instrument::vocal::THROAT_ID)),
		  breathing(addParameterMenu(state, prefix + instrument::breath::PARAMETER)),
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
		air.setTooltip("How much air leaks behind the closed folds, from a clean voice to a whisper.");
		throat.setTooltip("The folds above the vocal folds. Squeezed: they narrow the way out, as in Mongolian singing. Kargyraa: slack and close, they beat once for two pulses, an octave below the key.");
		breathing.setTooltip("Runs out of breath: the lungs empty as the note lasts, the voice weakens, then the singer breathes in. In time: a short breath through the nose that ends on a bar or on a beat, as often as the air they spend asks.");
		breathing.changeItemText(1 + instrument::CircularBreath, instrument::breath::SUNG_IN_TIME); // nobody sings with their cheeks
		if (static_cast<int>(state.getRawParameterValue(prefix + instrument::breath::PARAMETER)->load()) == instrument::CircularBreath)
			breathing.setSelectedId(1 + instrument::CircularBreath, juce::dontSendNotification); // shows its new text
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
		breathing.setEnabled(!classic);
		if (classic)
			setMessage("Original 0.6.0 choir with fixed breath noise. Select Choir for a clean pad.");
		else if (focused && tract)
			setMessage("Hold a low note and turn Harmonic, in the BODY section. Try A at 110 Hz with a 0.17 m tract.");
		else if (focused)
			setMessage("Select Vocal Tract to focus a harmonic. Other bodies hear a steady solo voice.");
		else
			setMessage("Choir layers three singers. Solo holds one steady voice. For a second pitch, select Overtone with Vocal Tract.");
	}

	juce::ComboBox &style, &air, &throat, &breathing;
	int mode = instrument::vocal::Choir;
	bool tract = false;
	juce::ParameterAttachment styleBinding, bodyBinding;
};
