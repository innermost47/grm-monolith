// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/SessionState.h"
#include "core/engine/CoreConstants.hpp"
#include "core/midi/MidiRouteConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *ROOT_TAG = "GRM_MONOLITH_STATE";
		constexpr const char *SEQUENCER_TAG = "SEQUENCER";
		constexpr const char *MIDI_LEARN_TAG = "MIDI_LEARN";
		constexpr const char *VIEW_TAG = "VIEW";
		constexpr int FORMAT_VERSION = 2;

		std::unique_ptr<juce::XmlElement> copyOf(const juce::XmlElement *element)
		{
			return element != nullptr ? std::make_unique<juce::XmlElement>(*element) : nullptr;
		}

		const juce::XmlElement *lastChildNamed(const juce::XmlElement &parent, const juce::String &tag)
		{
			const juce::XmlElement *last = nullptr;
			for (auto *child : parent.getChildIterator())
			{
				if (child->hasTagName(tag))
					last = child;
			}
			return last;
		}

		// The parameter tree without any session part a version 1 state appended to it.
		std::unique_ptr<juce::XmlElement> strippedParameters(const juce::XmlElement &parameters)
		{
			auto copy = std::make_unique<juce::XmlElement>(parameters);
			copy->deleteAllChildElementsWithTagName(SEQUENCER_TAG);
			copy->deleteAllChildElementsWithTagName(MIDI_LEARN_TAG);
			return copy;
		}
	}

	std::unique_ptr<juce::XmlElement> SessionState::compose(const juce::XmlElement &parameters, const juce::XmlElement &sequencer,
														 const juce::XmlElement &midiLearn, const juce::XmlElement &view, const juce::String &preset, bool dirty,
														 const juce::XmlElement *midiRoutes)
	{
		auto root = std::make_unique<juce::XmlElement>(ROOT_TAG);
		root->setAttribute("version", FORMAT_VERSION);
		root->setAttribute(PRESET_NAME_ATTRIBUTE, preset);
		root->setAttribute(PRESET_DIRTY_ATTRIBUTE, dirty);
		root->addChildElement(strippedParameters(parameters).release());
		root->addChildElement(new juce::XmlElement(sequencer));
		root->addChildElement(new juce::XmlElement(midiLearn));
		root->addChildElement(new juce::XmlElement(view));
		if (midiRoutes != nullptr)
			root->addChildElement(new juce::XmlElement(*midiRoutes));
		return root;
	}

	void SessionState::forgetView(juce::XmlElement &root) { root.deleteAllChildElementsWithTagName(VIEW_TAG); }

	SessionState::Parts SessionState::decompose(const juce::XmlElement &root, const juce::String &parametersTag)
	{
		Parts parts;
		if (root.hasTagName(ROOT_TAG))
		{
			if (root.hasAttribute(PRESET_NAME_ATTRIBUTE))
				parts.preset = root.getStringAttribute(PRESET_NAME_ATTRIBUTE);
			parts.presetDirty = root.getBoolAttribute(PRESET_DIRTY_ATTRIBUTE);
			if (const auto *params = root.getChildByName(parametersTag))
				parts.parameters = strippedParameters(*params);
			parts.sequencer = copyOf(root.getChildByName(SEQUENCER_TAG));
			parts.midiLearn = copyOf(root.getChildByName(MIDI_LEARN_TAG));
			parts.view = copyOf(root.getChildByName(VIEW_TAG));
			parts.midiRoutes = copyOf(root.getChildByName(midiroute::SESSION_TAG));
		}
		else if (root.hasTagName(parametersTag))
		{
			parts.parameters = strippedParameters(root);
			parts.sequencer = copyOf(lastChildNamed(root, SEQUENCER_TAG));
			parts.midiLearn = copyOf(lastChildNamed(root, MIDI_LEARN_TAG));
		}
		return parts;
	}
}
