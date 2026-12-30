// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include "core/modules/ParameterSource.h"

namespace grmtest
{
	// Thread-safe in-memory ParameterSource initialised with every parameter's default value.
	class FakeParameterSource final : public instrument::ParameterSource
	{
	public:
		FakeParameterSource();

		float valueAt(std::size_t index) const override;
		void set(const std::string &id, float value);

	private:
		std::size_t count = 0;
		std::unique_ptr<std::atomic<float>[]> values;
	};
}
