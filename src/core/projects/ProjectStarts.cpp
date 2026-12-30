// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/ProjectStarts.h"

namespace instrument
{
	const std::vector<ProjectStart> &ProjectStarts::all()
	{
		static const std::vector<ProjectStart> starts{
			{"Empty", "First module on, three off", {}},
			{"Four bodies", "Didgeridoo, sitar, djembe, manjira", {{{"Didgeridoo", 0}, {"Sitar", 0}, {"Djembe", 0}, {"Manjira", 0}}}},
			{"Voices", "Man, woman, children, throat", {{{"Man Singer", 0}, {"Woman Singer", 0}, {"Children Choir", 0}, {"Mongolian Throat", 0}}}},
			{"Hand drums", "Djembe, darbouka, daf, tabla", {{{"Djembe", 0}, {"Darbouka", 0}, {"Daf", 0}, {"Tabla", 0}}}},
		};
		return starts;
	}
}
