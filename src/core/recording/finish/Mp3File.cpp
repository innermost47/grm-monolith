// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/Mp3File.h"
#include <lame.h>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr int CARE = 2;		   // of its search, from 0 (the slowest) to 9
		constexpr int LAST = 7200;	   // bytes: what it may still hold, as it asks
		constexpr int FRAME = 1 << 12; // bytes: more than the longest frame
	}

	Mp3File::Mp3File(const juce::File &target, const Look &look) : encoder(lame_init()), stream(std::make_unique<juce::FileOutputStream>(target))
	{
		if (encoder == nullptr || !stream->openedOk())
			return;
		for (const auto silence : {lame_set_errorf, lame_set_debugf, lame_set_msgf})
			silence(encoder, [](const char *, va_list) {});
		lame_set_num_channels(encoder, recording::CHANNELS);
		lame_set_in_samplerate(encoder, juce::roundToInt(look.rate));
		lame_set_out_samplerate(encoder, juce::roundToInt(look.rate));
		lame_set_brate(encoder, look.format.its().rate);
		lame_set_mode(encoder, JOINT_STEREO);
		lame_set_quality(encoder, CARE);
		lame_set_bWriteVbrTag(encoder, 1);
		lame_set_write_id3tag_automatic(encoder, 0);
		entitle(look.title);
		if (lame_init_params(encoder) < 0)
			return;
		bytes.resize(FRAME);
		if (const auto size = lame_get_id3v2_tag(encoder, nullptr, 0); size > 0)
		{
			bytes.resize(juce::jmax(bytes.size(), size));
			stream->write(bytes.data(), lame_get_id3v2_tag(encoder, bytes.data(), bytes.size()));
		}
		sound = stream->getPosition();
		open = true;
	}

	Mp3File::~Mp3File()
	{
		if (encoder != nullptr)
			lame_close(encoder);
	}

	void Mp3File::entitle(const juce::String &title)
	{
		id3tag_init(encoder);
		id3tag_v2_only(encoder);
		std::vector<unsigned short> text{0xFEFF}; // which byte comes first
		for (const auto *at = title.toUTF16().getAddress(); *at != 0; ++at)
			text.push_back(static_cast<unsigned short>(*at));
		text.push_back(0);
		id3tag_set_textinfo_utf16(encoder, "TIT2", text.data());
	}

	bool Mp3File::write(const juce::AudioBuffer<float> &sounds, int frames)
	{
		bytes.resize(juce::jmax(bytes.size(), static_cast<std::size_t>(frames + frames / 4 + LAST))); // the most it can make of them
		const int made = lame_encode_buffer_ieee_float(encoder, sounds.getReadPointer(0), sounds.getReadPointer(1), frames, bytes.data(), static_cast<int>(bytes.size()));
		return made >= 0 && stream->write(bytes.data(), static_cast<std::size_t>(made)) && stream->getStatus().wasOk();
	}

	bool Mp3File::finish()
	{
		bytes.resize(juce::jmax<std::size_t>(bytes.size(), LAST));
		const int made = lame_encode_flush(encoder, bytes.data(), static_cast<int>(bytes.size()));
		if (made < 0 || !stream->write(bytes.data(), static_cast<std::size_t>(made)))
			return false;
		// Its first frame was left empty: how long it is and what to leave out at both ends is known now.
		if (const auto size = lame_get_lametag_frame(encoder, bytes.data(), bytes.size()); size > 0 && size <= bytes.size())
			if (!stream->setPosition(sound) || !stream->write(bytes.data(), size))
				return false;
		stream->flush();
		const bool well = stream->getStatus().wasOk();
		stream.reset();
		return well;
	}
}
