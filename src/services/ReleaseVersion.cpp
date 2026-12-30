// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "services/ReleaseVersion.h"
#include <algorithm>
#include <vector>
#include "services/ServiceConstants.hpp"

namespace instrument
{
	namespace
	{
		// The numbers of a version, whatever surrounds them; "0-beta" keeps its leading number and ends the list.
		std::vector<int> numbers(const std::string &version)
		{
			std::vector<int> parts;
			const auto tokens = juce::StringArray::fromTokens(juce::String(version).trimCharactersAtStart("vV"), ".", "");
			for (const auto &token : tokens)
			{
				parts.push_back(token.getIntValue());
				if (!token.containsOnly("0123456789"))
					break;
			}
			return parts;
		}
	}

	bool ReleaseVersion::isNewer(const std::string &candidate, const std::string &current)
	{
		const auto a = numbers(candidate), b = numbers(current);
		for (size_t k = 0; k < std::max(a.size(), b.size()); ++k)
		{
			const int x = k < a.size() ? a[k] : 0, y = k < b.size() ? b[k] : 0;
			if (x != y)
				return x > y;
		}
		return false;
	}

	std::optional<Release> ReleaseVersion::parse(const juce::String &json)
	{
		const auto tag = juce::JSON::parse(json).getProperty("tag_name", {}).toString();
		if (tag.isEmpty())
			return std::nullopt;
		return Release{tag.toStdString(), RELEASES_PAGE};
	}
}
