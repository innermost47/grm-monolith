// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/ReleaseVersionTest.h"
#include <cstdio>
#include "services/ReleaseVersion.h"

namespace grmtest
{
	namespace
	{
		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}
	}

	bool ReleaseVersionTest::run()
	{
		using instrument::ReleaseVersion;
		bool ok = true;

		ok &= expect(ReleaseVersion::isNewer("v0.3.0", "0.2.0") && ReleaseVersion::isNewer("0.2.1", "0.2") &&
						 ReleaseVersion::isNewer("v1.0", "0.9.9"),
					 "a later version is newer, whatever its form");
		ok &= expect(!ReleaseVersion::isNewer("v0.2.0", "0.2.0") && !ReleaseVersion::isNewer("0.1.9", "0.2.0") &&
						 !ReleaseVersion::isNewer("0.2", "0.2.0"),
					 "the same version, or an older one, is not");
		ok &= expect(ReleaseVersion::isNewer("0.3.0-beta", "0.2.0") && !ReleaseVersion::isNewer("0.2.0-beta", "0.2.0"),
					 "a pre-release counts by its numbers");

		const auto release = ReleaseVersion::parse(R"({"tag_name": "v0.3.0", "name": "GRM Monolith 0.3.0"})");
		ok &= expect(release.has_value() && release->version == "v0.3.0" &&
						 release->url.find("grm-monolith/releases") != std::string::npos,
					 "GitHub's answer read: its tag, the release page");
		ok &= expect(!ReleaseVersion::parse("{}").has_value() && !ReleaseVersion::parse("not json").has_value(),
					 "an answer without a tag gives nothing");
		return ok;
	}
}
