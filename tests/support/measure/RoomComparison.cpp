// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/RoomComparison.h"

namespace grmtest
{
	bool RoomComparison::same(const instrument::RoomConfig &a, const instrument::RoomConfig &b)
	{
		for (int i = 0; i < instrument::ROOM_LINES; ++i)
		{
			if (a.line_lens[i] != b.line_lens[i] || a.decay_lens[i] != b.decay_lens[i] || !sameLoss(a.loss[i], b.loss[i]) ||
				!sameLoss(a.decay_loss[i], b.decay_loss[i]))
				return false;
		}
		for (int d = 0; d < instrument::ROOM_DIFFUSERS; ++d)
		{
			if (a.diffuser_gain[d] != b.diffuser_gain[d])
				return false;
		}
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
		{
			if (a.direct_len[m] != b.direct_len[m] || a.direct_gain[m] != b.direct_gain[m] || !sameLoss(a.direct_loss[m], b.direct_loss[m]))
				return false;
			for (int i = 0; i < instrument::ROOM_IMAGE_SOURCES; ++i)
			{
				if (!sameTap(a.images[m][i], b.images[m][i]))
					return false;
			}
		}
		for (int s = 0; s < instrument::ROOM_SURFACE_COUNT; ++s)
		{
			if (!sameLoss(a.surface_loss[s], b.surface_loss[s]))
				return false;
		}
		return sameLoss(a.late_loss, b.late_loss) && a.wet == b.wet;
	}

	bool RoomComparison::sameLoss(const instrument::LineLoss &a, const instrument::LineLoss &b)
	{
		if (a.gain != b.gain || a.pole != b.pole)
			return false;
		for (int k = 0; k < instrument::ROOM_EQ_SECTIONS; ++k)
		{
			const auto &x = a.eq[k];
			const auto &y = b.eq[k];
			if (x.b0 != y.b0 || x.b1 != y.b1 || x.b2 != y.b2 || x.a1 != y.a1 || x.a2 != y.a2)
				return false;
		}
		return true;
	}

	bool RoomComparison::sameTap(const instrument::ImageTap &a, const instrument::ImageTap &b)
	{
		return a.length == b.length && a.gainLeft == b.gainLeft && a.gainRight == b.gainRight && a.airPole == b.airPole &&
			   a.reflection == b.reflection;
	}
}
