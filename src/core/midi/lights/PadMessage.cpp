// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/lights/PadMessage.h"

namespace instrument
{
	namespace
	{
		constexpr int SYSEX = 0xf0, SYSEX_END = 0xf7, NOTE_ON = 0x90, CONTROLLER = 0xb0, MOST = 128; // bytes

		std::optional<int> byteOf(const juce::String &word, const PadMessage::Pad &pad, int value)
		{
			int sum = 0;
			const auto parts = juce::StringArray::fromTokens(word, "+", {});
			for (const auto &part : parts)
			{
				if (part == "S")
					sum += (pad.control ? CONTROLLER : NOTE_ON) | (pad.channel - 1);
				else if (part == "N")
					sum += pad.number;
				else if (part == "H")
					sum += pad.channel - 1;
				else if (part == "P")
					sum += pad.place;
				else if (part == "V")
					sum += value;
				else if (part.isNotEmpty() && part.length() <= 2 && part.containsOnly("0123456789ABCDEF"))
					sum += part.getHexValue32();
				else
					return std::nullopt;
			}
			return sum;
		}
	}

	std::optional<juce::MidiMessage> PadMessage::of(const std::string &text, const Pad &pad, int value)
	{
		const auto words = juce::StringArray::fromTokens(juce::String(text).toUpperCase(), " ,", {});
		std::vector<juce::uint8> bytes;
		for (const auto &word : words)
		{
			if (word.isEmpty())
				continue;
			const auto byte = byteOf(word, pad, value);
			const bool status = bytes.empty(), end = byte == SYSEX_END && !status && bytes.front() == SYSEX && &word == &words.getReference(words.size() - 1);
			if (!byte || (!end && (status ? *byte < 0x80 || *byte > SYSEX : *byte < 0 || *byte > 0x7f)) || static_cast<int>(bytes.size()) == MOST)
				return std::nullopt;
			bytes.push_back(static_cast<juce::uint8>(*byte));
		}
		if (bytes.empty() || (bytes.front() == SYSEX ? bytes.back() != SYSEX_END : static_cast<int>(bytes.size()) != juce::MidiMessage::getMessageLengthFromFirstByte(bytes.front())))
			return std::nullopt;
		return juce::MidiMessage(bytes.data(), static_cast<int>(bytes.size()));
	}

	bool PadMessage::isSound(const std::string &text) { return of(text, {}, 127).has_value(); }
}
