// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace instrument
{
	// Several streams of MIDI read as one, in the order of time, each message with the stream it comes from. At the same sample the
	// first stream goes first. Audio thread.
	template <int STREAMS>
	class MidiMerge
	{
	public:
		juce::MidiBuffer &operator[](int stream) { return streams[static_cast<std::size_t>(stream)]; }

		void prepare(std::size_t bytes)
		{
			for (auto &stream : streams)
			{
				stream.clear();
				stream.ensureSize(bytes);
			}
		}

		// visit(int stream, const juce::MidiMessageMetadata &) for each.
		template <class Visit>
		void forEach(Visit visit) const
		{
			std::array<juce::MidiBufferIterator, STREAMS> next, end;
			for (std::size_t s = 0; s < streams.size(); ++s)
			{
				next[s] = streams[s].begin();
				end[s] = streams[s].end();
			}
			for (;;)
			{
				int first = -1, when = 0;
				for (int s = 0; s < STREAMS; ++s)
					if (const auto i = static_cast<std::size_t>(s); next[i] != end[i])
						if (const int at = (*next[i]).samplePosition; first < 0 || at < when)
						{
							first = s;
							when = at;
						}
				if (first < 0)
					return;
				visit(first, *next[static_cast<std::size_t>(first)]);
				++next[static_cast<std::size_t>(first)];
			}
		}

	private:
		std::array<juce::MidiBuffer, STREAMS> streams;
	};
}
