// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::identity
{
	// What the plugin is called, written the same on the screen, on the disk and in the DAWs. In plain letters: a VST3 hands its
	// name over one byte at a time. Its codes, its identifiers and its repository keep the name they were born with
	// (CMakeLists.txt): sessions find it by them.
	inline constexpr const char *NAME = "GRMi Monolith";
	inline constexpr const char *FORMER_NAME = "GRM Monolith"; // up to 0.6.4
	inline constexpr const char *POWERED_BY = "powered by Global Relational Model";
	constexpr const char *SIGNATURE = "#trucdezinzin"; // under the version
	inline constexpr const char *ORIGIN = "GRMi: Global Relational Model, with the i of innermost47. No tie with the Groupe de Recherches Musicales: "
										  "any resemblance is purely acousmatic.";
}
