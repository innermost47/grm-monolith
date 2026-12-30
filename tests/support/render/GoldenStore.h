// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace grmtest
{
	// Reads and writes reference renders as raw little-endian float files.
	class GoldenStore
	{
	public:
		explicit GoldenStore(std::filesystem::path directory);

		void write(const std::string &name, const std::vector<float> &samples) const;
		bool read(const std::string &name, std::vector<float> &samples) const;

	private:
		std::filesystem::path pathFor(const std::string &name) const;

		std::filesystem::path directory;
	};
}
