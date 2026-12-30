// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/GoldenStore.h"
#include <fstream>
#include <stdexcept>

namespace grmtest
{
	GoldenStore::GoldenStore(std::filesystem::path dir) : directory(std::move(dir)) {}

	std::filesystem::path GoldenStore::pathFor(const std::string &name) const
	{
		return directory / (name + ".f32");
	}

	void GoldenStore::write(const std::string &name, const std::vector<float> &samples) const
	{
		std::filesystem::create_directories(directory);
		std::ofstream file(pathFor(name), std::ios::binary | std::ios::trunc);
		if (!file)
			throw std::runtime_error("cannot write golden file for " + name);
		file.write(reinterpret_cast<const char *>(samples.data()), static_cast<std::streamsize>(samples.size() * sizeof(float)));
	}

	bool GoldenStore::read(const std::string &name, std::vector<float> &samples) const
	{
		std::ifstream file(pathFor(name), std::ios::binary | std::ios::ate);
		if (!file)
			return false;
		const auto bytes = static_cast<size_t>(file.tellg());
		samples.resize(bytes / sizeof(float));
		file.seekg(0);
		file.read(reinterpret_cast<char *>(samples.data()), static_cast<std::streamsize>(samples.size() * sizeof(float)));
		return static_cast<bool>(file);
	}
}
