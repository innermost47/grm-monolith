// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/HostTailTest.h"
#include <cmath>
#include <cstdio>
#include "core/engine/CoreConstants.hpp"

namespace grmtest
{
	bool HostTailTest::run()
	{
		const bool endless = std::isinf(instrument::HOST_TAIL_SECONDS) && instrument::HOST_TAIL_SECONDS > 0.0;
		std::printf("    [%s] tail told to the host: %g s (need infinite)\n", endless ? "ok" : "FAIL", instrument::HOST_TAIL_SECONDS);
		return endless;
	}
}
