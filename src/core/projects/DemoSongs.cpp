// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/DemoSongs.h"
#include <BinaryData.h>
#include <algorithm>

namespace instrument
{
	const std::vector<DemoSong> &DemoSongs::all()
	{
		static const auto songs = []
		{
			std::vector<DemoSong> found;
			for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
			{
				if (!juce::String(BinaryData::originalFilenames[i]).endsWith(".grmdemo"))
					continue;
				DemoSong song;
				song.data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], song.bytes);
				if (const auto xml = read(song))
				{
					song.name = xml->getStringAttribute("name");
					song.tells = xml->getStringAttribute("tells");
					song.look = xml->getStringAttribute("look");
					song.source = xml->getStringAttribute("source");
					if (const auto *sequencer = xml->getChildByName("SEQUENCER"))
						song.bpm = sequencer->getDoubleAttribute("bpm");
					song.rank = xml->getIntAttribute("rank");
					found.push_back(std::move(song));
				}
			}
			std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.rank < b.rank; });
			return found;
		}();
		return songs;
	}

	std::unique_ptr<juce::XmlElement> DemoSongs::read(const DemoSong &song)
	{
		return juce::parseXMLIfTagMatches(juce::String::fromUTF8(song.data, song.bytes), "DEMO");
	}
}
