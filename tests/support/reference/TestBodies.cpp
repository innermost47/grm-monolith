// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/reference/TestBodies.h"
#include "core/bodies/MaterialLibrary.h"

namespace grmtest
{
	instrument::BodyModuleParams TestBodies::make(int geom, int material, double shape)
	{
		instrument::BodyModuleParams p;
		p.geom = geom;
		p.material = material;
		p.shape = shape;
		const auto &m = instrument::MaterialLibrary::get(material);
		p.density = m.density;
		p.young = m.young;
		p.poisson = m.poisson;
		return p;
	}
}
