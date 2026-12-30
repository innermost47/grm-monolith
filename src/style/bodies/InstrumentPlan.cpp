// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/InstrumentPlan.h"
#include <algorithm>
#include "core/bodies/BodyConstants.hpp"

using namespace sketch;

namespace
{
	// A gourd opened by its table, which runs up into the neck.
	std::vector<InstrumentPlan::Bend> gourd(float neck)
	{
		return {{{-neck - 0.02f, -1.14f}, {-0.54f, -1.04f}, {-0.78f, -0.66f}}, {{-1.0f, -0.32f}, {-1.06f, 0.1f}, {-0.92f, 0.44f}}, {{-0.78f, 0.79f}, {-0.42f, 1.0f}, {0.0f, 1.0f}}};
	}

	constexpr float SADDLE = 0.080f; // m, of a guitar

	float freeLength(int kind) { return static_cast<float>(instrument::body::SHAPES[kind].length); }
	float bridgeOf(int kind)
	{
		return static_cast<float>(instrument::body::bridgeOf(kind, instrument::BridgeAsBuilt).width / instrument::body::SHAPES[kind].width);
	}

	std::vector<InstrumentPlan> plans()
	{
		using namespace instrument;
		std::vector<InstrumentPlan> all(BodyKindCount);
		all[BodySitar] = {{-0.26f, -1.32f}, gourd(0.26f), freeLength(BodySitar), 0.26f, 0.2f, 15, true, bridgeOf(BodySitar), bridgeOf(BodySitar), -0.55f, false, 38.0f, 74.0f};
		all[BodyTanpura] = {{-0.24f, -1.3f}, gourd(0.24f), freeLength(BodyTanpura), 0.24f, 0.2f, 0, false, bridgeOf(BodyTanpura), bridgeOf(BodyTanpura), -0.55f, false, 38.0f, 78.0f};
		// The skin, then the waist, then a neck of steel.
		all[BodySarod] = {{-0.44f, -1.62f},
						  {{{-0.46f, -1.3f}, {-0.52f, -1.16f}, {-0.74f, -0.78f}}, {{-1.02f, -0.36f}, {-1.05f, 0.12f}, {-0.91f, 0.44f}}, {{-0.76f, 0.78f}, {-0.4f, 0.97f}, {0.0f, 0.97f}}},
						  freeLength(BodySarod), 0.44f, 0.15f, 0, false, bridgeOf(BodySarod), bridgeOf(BodySarod), -0.55f, false, 36.0f, 68.0f};
		all[BodyGuitar] = {{-0.17f, -1.98f},
						   {{{-0.42f, -2.02f}, {-0.76f, -1.9f}, {-0.77f, -1.48f}}, {{-0.77f, -1.2f}, {-0.64f, -1.14f}, {-0.64f, -0.92f}},
							{{-0.66f, -0.66f}, {-1.0f, -0.5f}, {-1.0f, -0.02f}}, {{-1.0f, 0.46f}, {-0.56f, 0.74f}, {0.0f, 0.74f}}},
						   freeLength(BodyGuitar), 0.17f, 0.15f, 14, false, SADDLE / static_cast<float>(instrument::body::SHAPES[BodyGuitar].width), bridgeOf(BodyGuitar), -0.98f, true, 32.0f, 60.0f};
		// Four times longer than drawn. Every string has its own bridge.
		all[BodyGuzheng] = {{-0.9f, -2.0f},
							{{{-0.97f, -2.0f}, {-1.0f, -1.97f}, {-1.0f, -1.88f}}, {{-1.0f, -0.6f}, {-1.0f, 0.6f}, {-1.0f, 1.7f}}, {{-1.0f, 1.8f}, {-0.97f, 1.84f}, {-0.9f, 1.84f}}, {{-0.5f, 1.88f}, {-0.2f, 1.88f}, {0.0f, 1.88f}}},
							1.8f, 0.0f, 0.0f, 0, false, 0.86f, 0.05f, -1.2f, true, 34.0f, 60.0f};
		return all;
	}
}

const InstrumentPlan &InstrumentPlan::of(int kind)
{
	static const auto all = plans();
	return all[static_cast<std::size_t>(std::clamp(kind, 1, static_cast<int>(all.size()) - 1))];
}

Path InstrumentPlan::outline(float scale) const
{
	const auto left = [scale](Spot p) { return p * scale; };
	const auto right = [scale](Spot p) { return Spot(-p.x, p.y) * scale; };
	Path path;
	path.startNewSubPath(left(shoulder));
	for (const auto &b : bends)
		path.cubicTo(left(b.from), left(b.to), left(b.end));
	for (std::size_t i = bends.size(); i-- > 0;)
		path.cubicTo(right(bends[i].to), right(bends[i].from), right(i > 0 ? bends[i - 1].end : shoulder));
	path.closeSubPath();
	return path;
}
