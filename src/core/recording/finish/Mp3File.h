// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/recording/finish/SoundFile.h"

struct lame_global_struct;

namespace instrument
{
	// MP3, by LAME (https://lame.sourceforge.io), at a constant rate. It says how long it really is: a player that listens leaves no hole
	// at its ends.
	class Mp3File final : public SoundFile
	{
	public:
		Mp3File(const juce::File &target, const Look &look);
		~Mp3File() override;
		bool isOpen() const { return open; }
		bool write(const juce::AudioBuffer<float> &sound, int frames) override;
		bool finish() override;

	private:
		void entitle(const juce::String &title);

		lame_global_struct *encoder;
		std::unique_ptr<juce::FileOutputStream> stream;
		std::vector<unsigned char> bytes;
		juce::int64 sound = 0; // where it begins, after the title
		bool open = false;
	};
}
