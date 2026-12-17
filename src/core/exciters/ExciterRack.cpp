// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ExciterRack.h"
#include "models/ExciterType.hpp"

namespace instrument
{
	Exciter *ExciterRack::select(int exciterType)
	{
		switch (exciterType)
		{
		case ExciterPluck:
			return &pluck;
		case ExciterBow:
			return &bow;
		case ExciterBlow:
			return &jet;
		case ExciterReed:
			return &reed;
		case ExciterVoice:
			return &voice;
		case ExciterShake:
			return &shake;
		case ExciterLips:
			return &lips;
		default:
			return &strike;
		}
	}

	void ExciterRack::noteOn(int exciterType, const ExcitationContext &context)
	{
		Exciter *next = select(exciterType);
		if (current != nullptr && current != next)
			current->stop();
		current = next;
		current->noteOn(context);
	}

	void ExciterRack::noteOff()
	{
		if (current != nullptr)
			current->noteOff();
	}

	void ExciterRack::update(const ExcitationContext &context)
	{
		if (current != nullptr)
			current->update(context);
	}

	void ExciterRack::stop()
	{
		if (current != nullptr)
			current->stop();
	}

	double ExciterRack::next(const DrivePoint &point)
	{
		return (current != nullptr) ? current->next(point) : 0.0;
	}

	bool ExciterRack::isActive() const
	{
		return current != nullptr && current->isActive();
	}
}
