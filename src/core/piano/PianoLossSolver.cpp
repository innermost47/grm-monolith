// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/piano/PianoLossSolver.h"
#include <cmath>
#include <memory>
#include <mutex>
#include "core/bodies/MaterialLibrary.h"
#include "core/piano/PianoScaleSolver.h"
#include "core/strings/WireLossSolver.h"

namespace instrument
{
	WireGauge PianoLossSolver::gauge(int key, int matter)
	{
		using namespace piano;
		const auto &wire = WIRES[static_cast<std::size_t>(key)];
		const double core = wire.coreMm * MILLI * (matter == MATERIAL_STEEL ? 1.0 : std::sqrt(STEEL_DENSITY / MaterialLibrary::get(matter).density));
		return {core, core + 2.0 * (wire.innerMm + wire.outerMm) * MILLI};
	}

	const PianoLossSolver::Losses &PianoLossSolver::of(int matter)
	{
		static std::array<std::once_flag, MATERIAL_COUNT> solved;
		static std::array<std::unique_ptr<const Losses>, MATERIAL_COUNT> kept;
		const auto at = static_cast<std::size_t>(matter);
		std::call_once(solved.at(at), [matter, at]
		{
			auto losses = std::make_unique<Losses>();
			const auto &scale = PianoScaleSolver::reference();
			for (int key = 0; key < piano::KEY_COUNT; ++key)
			{
				const auto k = static_cast<std::size_t>(key);
				(*losses)[k] = WireLossSolver::solve(gauge(key, matter), scale[k].linearDensity, MaterialLibrary::get(matter), scale[k].tension);
			}
			kept[at] = std::move(losses);
		});
		return *kept[at];
	}
}
