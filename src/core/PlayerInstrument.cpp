// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PlayerInstrument.h"
#include "models/DrumId.hpp"
#include "models/ExciterType.hpp"
#include "models/FluteId.hpp"
#include "models/JingleId.hpp"
#include "models/ModuleGeom.hpp"
#include "models/StringSet.hpp"

namespace instrument
{
	ui::HeldInstrument PlayerInstrument::of(int geom, int exciter, int choice)
	{
		using ui::HeldInstrument;
		switch (geom)
		{
		case GEOM_STRING:
			if (exciter == ExciterBow)
				return HeldInstrument::Fiddle;
			return exciter == ExciterStrike || choice == Guzheng || choice == WireHarp ? HeldInstrument::Zither : HeldInstrument::Lute;
		case GEOM_BAR: return HeldInstrument::Bars;
		case GEOM_MEMBRANE: return choice == DrumDaf ? HeldInstrument::FrameDrum : HeldInstrument::Drum;
		case GEOM_BELL: return choice != JingleNone || exciter == ExciterShake ? HeldInstrument::Shaker : HeldInstrument::Bell;
		case GEOM_PLATE: return HeldInstrument::Plate;
		case GEOM_OPEN_TUBE:
		case GEOM_CLOSED_TUBE:
		case GEOM_CONE:
			if (exciter == ExciterLips)
				return HeldInstrument::LongTube;
			if (exciter == ExciterBlow && geom != GEOM_CONE && (choice == FluteConcert || choice == FluteBansuri || choice == FluteDizi))
				return HeldInstrument::SideFlute;
			return isImpulsive(exciter) || exciter == ExciterBow ? HeldInstrument::LongTube : HeldInstrument::EndFlute;
		default: return HeldInstrument::Nothing;
		}
	}
}
