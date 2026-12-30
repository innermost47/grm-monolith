// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	enum class Voicing { Poly, Mono, MonoLegato, PerWire, WireLegato };
	constexpr bool legato(Voicing mode)
	{
		return mode == Voicing::MonoLegato || mode == Voicing::WireLegato;
	}
}
