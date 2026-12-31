// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <functional>
#include <vector>

// The parts of the window that use the letters of the computer for themselves, as the brushes of Paint do: while one of them does, the
// letters play no note.
class LetterOwners
{
public:
	// Holds its place as long as it lives.
	class Owner
	{
	public:
		Owner(LetterOwners &all, const char *itsName, std::function<bool()> usesThem) : name(itsName), uses(std::move(usesThem)), owners(all) { owners.all.push_back(this); }
		~Owner() { owners.all.erase(std::remove(owners.all.begin(), owners.all.end(), this), owners.all.end()); }
		Owner(const Owner &) = delete;
		Owner &operator=(const Owner &) = delete;

		const char *const name;
		const std::function<bool()> uses;

	private:
		LetterOwners &owners;
	};

	// The one that has them, nullptr when they are free.
	const char *taken() const
	{
		const auto found = std::find_if(all.begin(), all.end(), [](const Owner *one) { return one->uses(); });
		return found == all.end() ? nullptr : (*found)->name;
	}

private:
	std::vector<Owner *> all;
};
