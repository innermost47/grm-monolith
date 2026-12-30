// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/EarlyReflectionDesign.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/room/DirectPathDesign.h"
#include "core/room/GraphicEqualizerDesign.h"
#include "core/mix/PanLaw.h"
#include "core/room/RoomLossDesign.h"

namespace instrument
{
	namespace
	{
		// Where an image lies on one axis of length L, the source at s: the source itself, mirrored by the near
		// surface (at 0: the left wall, the back wall, the floor), by the far one (at L), or by both in turn
		// (Allen & Berkley 1979: -s, 2L - s, 2L + s, s - 2L).
		enum AxisImage
		{
			AXIS_SOURCE,
			AXIS_NEAR,
			AXIS_FAR,
			AXIS_NEAR_THEN_FAR,
			AXIS_FAR_THEN_NEAR,
			AXIS_IMAGE_COUNT
		};

		constexpr int reflections(int image) { return image == AXIS_SOURCE ? 0 : image <= AXIS_FAR ? 1 : 2; }

		double coordinate(int image, double s, double extent)
		{
			switch (image)
			{
			case AXIS_NEAR:
				return -s;
			case AXIS_FAR:
				return 2.0 * extent - s;
			case AXIS_NEAR_THEN_FAR:
				return 2.0 * extent + s;
			case AXIS_FAR_THEN_NEAR:
				return s - 2.0 * extent;
			default:
				return s;
			}
		}

		constexpr bool isEarly(int x, int y, int z)
		{
			const int order = reflections(x) + reflections(y) + reflections(z);
			return order >= 1 && order <= ROOM_REFLECTION_ORDER;
		}

		constexpr int imageCount()
		{
			int count = 0;
			for (int x = 0; x < AXIS_IMAGE_COUNT; ++x)
				for (int y = 0; y < AXIS_IMAGE_COUNT; ++y)
					for (int z = 0; z < AXIS_IMAGE_COUNT; ++z)
						count += isEarly(x, y, z) ? 1 : 0;
			return count;
		}
		static_assert(imageCount() == ROOM_IMAGE_SOURCES, "ROOM_IMAGE_SOURCES must count the images up to ROOM_REFLECTION_ORDER");

		// How many times a class meets a surface.
		constexpr int meets(const ReflectionSurfaces &surfaces, RoomSurface surface)
		{
			return (surfaces.last == surface ? 1 : 0) + (surfaces.before == surface ? 1 : 0);
		}

		ReflectionClass classOf(int x, int y, int z)
		{
			const bool both = reflections(z) == 2;
			const int met[ROOM_SURFACE_COUNT] = {reflections(x) + reflections(y), z == AXIS_NEAR || both ? 1 : 0, z == AXIS_FAR || both ? 1 : 0};
			for (int c = 0; c < REFLECTION_CLASS_COUNT; ++c)
			{
				bool same = true;
				for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
					same &= meets(REFLECTION_SURFACES[c], static_cast<RoomSurface>(s)) == met[s];
				if (same)
					return static_cast<ReflectionClass>(c);
			}
			return REFLECTION_WALL; // unreachable: every early image is one of the classes
		}
	}

	void EarlyReflectionDesign::designSurfaces(const RoomAcoustics &acoustics, const RoomAbsorption::SurfaceAbsorption &surfaceAlpha,
											   double sampleRate, RoomConfig &room)
	{
		for (int s = 0; s < ROOM_SURFACE_COUNT; ++s)
			designSurfaceLoss(surfaceAlpha[s], sampleRate, room.surface_loss[s]);
		RoomLossDesign::designLateFeed(acoustics, sampleRate, room.late_loss);
	}

	void EarlyReflectionDesign::designImages(const RoomGeometry &geometry, const RoomStands &stands, double sampleRate, RoomConfig &room)
	{
		const RoomPoint head = geometry.listener();

		for (int m = 0; m < stands.count; ++m)
		{
			const auto &stand = stands.at[static_cast<std::size_t>(m)];
			const double azimuth = DirectPathDesign::azimuth(stand.pan);
			const RoomPoint source = geometry.source(DirectPathDesign::distance(geometry, stand.distance, stand.pan), azimuth);
			int image = 0;
			for (int x = 0; x < AXIS_IMAGE_COUNT; ++x)
			{
				for (int y = 0; y < AXIS_IMAGE_COUNT; ++y)
				{
					for (int z = 0; z < AXIS_IMAGE_COUNT; ++z)
					{
						if (!isEarly(x, y, z))
							continue;
						const double dx = coordinate(x, source.x, geometry.width()) - head.x;
						const double dy = coordinate(y, source.y, geometry.depth()) - head.y;
						const double dz = coordinate(z, source.z, geometry.height()) - head.z;
						const double path = std::sqrt(dx * dx + dy * dy + dz * dz);

						ImageTap &tap = room.images[m][image++];
						tap.reflection = classOf(x, y, z);
						tap.length = path / SPEED_OF_SOUND * sampleRate;
						double airGain, left, right;
						RoomLossDesign::designAirTap(path, sampleRate, airGain, tap.airPole);
						PanLaw::gains(DirectPathDesign::pan(std::atan2(dx, dy)), left, right);
						tap.gainLeft = airGain / path * left;
						tap.gainRight = airGain / path * right;
					}
				}
			}
		}
	}

	void EarlyReflectionDesign::designSurfaceLoss(const BandAbsorption &alpha, double sampleRate, LineLoss &out)
	{
		out = LineLoss{};
		double amplitude[ROOM_BANDS];
		for (int b = 0; b < ROOM_BANDS; ++b)
			amplitude[b] = std::sqrt(std::clamp(1.0 - alpha[b], 0.0, 1.0));
		const double peak = *std::max_element(std::begin(amplitude), std::end(amplitude));
		if (peak <= 0.0)
			return; // every band absorbed: silent
		// A band more than the reverberation's own range below the strongest is held there: it is inaudible
		// against the rest, and the equalizer stays within what it can meet.
		const double floor = std::pow(10.0, -ROOM_RT60_DECADES);
		GraphicEqualizerDesign::BandGains targetDb;
		for (int b = 0; b < ROOM_BANDS; ++b)
			targetDb[b] = DB_PER_AMPLITUDE_DECADE * std::log10(std::max(amplitude[b] / peak, floor));
		GraphicEqualizerDesign::design(targetDb, sampleRate, out.eq);
		out.gain = peak;
	}

	int EarlyReflectionDesign::capacity(double sampleRate)
	{
		// On each axis an image of order 2 or less lies within 3 L of the listener (s + 2L - l with s, l in [0, L]).
		const RoomGeometry largest(ROOM_SIZE_MAX);
		const double diagonal = std::sqrt(largest.width() * largest.width() + largest.depth() * largest.depth() +
										  largest.height() * largest.height());
		const int images = static_cast<int>(std::ceil(3.0 * diagonal / SPEED_OF_SOUND * sampleRate)) + 1;
		return std::max(images, DirectPathDesign::capacity(sampleRate));
	}
}
