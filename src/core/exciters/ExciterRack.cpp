// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/ExciterRack.h"
#include "core/CoreConstants.hpp"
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
		finger.stop();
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
		finger.stop();
		if (current != nullptr)
			current->stop();
	}

	void ExciterRack::hammerOn(const ExcitationContext &context)
	{
		stop();
		// Half an oscillation of the GRM fingertip spring, from contact to separation.
		finger.trigger(context.force * context.velocity * STRIKE_IMPULSE_SECONDS,
			2.0 * context.pick.release, 1.0 / context.sampleRate);
	}

	double ExciterRack::next(const DrivePoint &point)
	{
		return (current != nullptr) ? current->next(point) : finger.next();
	}

	bool ExciterRack::isActive() const
	{
		return current != nullptr ? current->isActive() : finger.isActive();
	}
}
