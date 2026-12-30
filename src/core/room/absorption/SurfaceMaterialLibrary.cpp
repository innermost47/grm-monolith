// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/absorption/SurfaceMaterialLibrary.h"
#include <algorithm>

namespace instrument
{
	namespace
	{
		// Random-incidence absorption coefficients at 125, 250, 500, 1000, 2000, 4000 and 8000 Hz, from the annex of
		// M. Vorlaender, "Auralization: Fundamentals of Acoustics, Modelling, Simulation, Algorithms and Acoustic
		// Virtual Reality", Springer, 2008, as transcribed by pyroomacoustics (pyroomacoustics/data/materials.json,
		// the source named in pyroomacoustics/parameters.py; read on 09/12/2026). The book's own description of each
		// material follows its name. Materials published without the 8 kHz band hold their 4 kHz value.
		const SurfaceMaterial MATERIALS[SURFACE_MATERIAL_COUNT] = {
			{"Concrete", {0.02, 0.03, 0.03, 0.03, 0.04, 0.07, 0.07}, 7},			// rough concrete
			{"Concrete", {0.01, 0.03, 0.05, 0.02, 0.02, 0.02, 0.02}, 7},			// concrete floor
			{"Brick", {0.01, 0.02, 0.02, 0.03, 0.03, 0.04, 0.04}, 7},				// walls, rendered brickwork
			{"Limestone", {0.02, 0.02, 0.03, 0.04, 0.05, 0.05, 0.05}, 7},			// limestone walls
			{"Tiles", {0.01, 0.01, 0.01, 0.02, 0.02, 0.02, 0.02}, 7},				// ceramic tiles with a smooth surface
			{"Marble", {0.01, 0.01, 0.01, 0.02, 0.02, 0.02, 0.02}, 7},				// marble floor
			{"Plaster", {0.02, 0.02, 0.03, 0.03, 0.04, 0.05, 0.05}, 7},			// hard surfaces average (brick, plaster...)
			{"Plasterboard", {0.15, 0.10, 0.06, 0.04, 0.04, 0.05, 0.05}, 7},		// 2 x 13 mm on steel frame, 50 mm mineral wool in cavity
			{"Plasterboard", {0.20, 0.15, 0.10, 0.08, 0.04, 0.02, 0.0}, 6},		// ceiling on battens, large air-space above
			{"Wood", {0.27, 0.23, 0.22, 0.15, 0.10, 0.07, 0.06}, 7},				// wooden lining, 12 mm fixed on frame
			{"Wood", {0.18, 0.12, 0.10, 0.09, 0.08, 0.07, 0.07}, 7},				// 16 mm wood on 40 mm studs
			{"Linoleum", {0.02, 0.03, 0.03, 0.03, 0.03, 0.02, 0.0}, 6},			// linoleum, asphalt, rubber or cork tile on concrete
			{"Glass", {0.10, 0.05, 0.04, 0.03, 0.03, 0.03, 0.03}, 7},				// glass window, 0.68 kg/m2
			{"Carpet", {0.08, 0.08, 0.30, 0.60, 0.75, 0.80, 0.80}, 7},				// 9 mm tufted pile carpet on felt underlay
			{"Curtains", {0.30, 0.45, 0.65, 0.56, 0.59, 0.71, 0.71}, 7},			// cotton (0.5 kg/m2), draped to 3/4 area, 130 mm from wall
			{"Absorber panels", {0.22, 0.60, 0.92, 0.90, 0.88, 0.88, 0.88}, 7},	// rockwool, 50 mm, 80 kg/m3
			{"Acoustic tiles", {0.49, 0.53, 0.53, 0.75, 0.92, 0.99, 0.0}, 6},		// fissured ceiling tile
			{"Absorber", {0.48, 0.97, 1.00, 0.97, 1.00, 1.00, 1.00}, 7},			// fibre absorber on perforated sheet metal, 200 mm cavity
			{"Upholstered seats", {0.44, 0.60, 0.77, 0.89, 0.82, 0.70, 0.70}, 7}, // empty chairs upholstered with cloth cover (seating area)
		};

		struct SurfaceChoices
		{
			std::vector<int> materials;
			int defaultChoice;
		};

		// Each surface offers what it is built from, from the most reflective to the most absorbing. Lists are stored
		// in sessions by index: append only, never reorder.
		const SurfaceChoices CHOICES[ROOM_SURFACE_COUNT] = {
			{{SURFACE_TILES, SURFACE_BRICK, SURFACE_CONCRETE, SURFACE_LIMESTONE, SURFACE_GLASS, SURFACE_PLASTERBOARD,
			  SURFACE_WOOD_LINING, SURFACE_CURTAINS, SURFACE_ABSORBER_PANELS},
			 5},
			{{SURFACE_MARBLE, SURFACE_LINOLEUM, SURFACE_CONCRETE_FLOOR, SURFACE_WOOD_FLOOR, SURFACE_CARPET}, 4},
			{{SURFACE_HARD_PLASTER, SURFACE_CONCRETE, SURFACE_PLASTERBOARD_CEILING, SURFACE_WOOD_LINING,
			  SURFACE_ACOUSTIC_TILES, SURFACE_CEILING_ABSORBER},
			 0},
		};

		const SurfaceChoices &choicesOf(RoomSurface surface)
		{
			return CHOICES[std::clamp(static_cast<int>(surface), 0, ROOM_SURFACE_COUNT - 1)];
		}
	}

	const SurfaceMaterial &SurfaceMaterialLibrary::get(int materialId)
	{
		return MATERIALS[std::clamp(materialId, 0, SURFACE_MATERIAL_COUNT - 1)];
	}

	int SurfaceMaterialLibrary::materialOf(RoomSurface surface, int choice)
	{
		const auto &list = choicesOf(surface).materials;
		return list[static_cast<size_t>(std::clamp(choice, 0, static_cast<int>(list.size()) - 1))];
	}

	int SurfaceMaterialLibrary::choiceOf(RoomSurface surface, int materialId)
	{
		const auto &list = choicesOf(surface).materials;
		const auto it = std::find(list.begin(), list.end(), materialId);
		return it == list.end() ? -1 : static_cast<int>(it - list.begin());
	}

	int SurfaceMaterialLibrary::choiceCount(RoomSurface surface)
	{
		return static_cast<int>(choicesOf(surface).materials.size());
	}

	int SurfaceMaterialLibrary::defaultChoice(RoomSurface surface)
	{
		return choicesOf(surface).defaultChoice;
	}

	std::vector<std::string> SurfaceMaterialLibrary::names(RoomSurface surface)
	{
		std::vector<std::string> list;
		for (int id : choicesOf(surface).materials)
			list.emplace_back(get(id).name);
		return list;
	}

	void SurfaceMaterialLibrary::bandAbsorption(int materialId, BandAbsorption &out)
	{
		const auto &material = get(materialId);
		for (int b = 0; b < ROOM_BANDS; ++b)
		{
			const int column = std::clamp(b - SURFACE_TABLE_FIRST_ROOM_BAND, 0, material.measuredBands - 1);
			out[b] = material.alpha[column];
		}
	}
}
