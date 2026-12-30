// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The flutes of the world a blown tube can be. The order is saved in sessions: append only.
	enum FluteId : int
	{
		FluteFree = 0,
		FluteConcert,
		FluteRecorder,
		FluteNativeAmerican,
		FluteBansuri,
		FluteQuena,
		FluteShakuhachi,
		FluteNey,
		FluteXiao,
		FlutePan,
		FluteDizi,
		FluteCount
	};
}
