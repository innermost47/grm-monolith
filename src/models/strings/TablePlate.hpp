// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The free part of a table, glued along an ellipse, and the air behind it: what its modes depend on.
	struct TablePlate
	{
		double across = 0.0, along = 0.0; // m, half axes across and along the strings
		double surfaceMass = 0.0;		  // kg/m^2
		// N.m: bending across and along the strings, the coupling of both by Poisson's ratio, and twisting
		double bendAcross = 0.0, bendAlong = 0.0, bendBoth = 0.0, twist = 0.0;
		// m/N, the same four for stretching the table in its own plane
		double stretchAcross = 0.0, stretchAlong = 0.0, stretchBoth = 0.0, shear = 0.0;
		double curveAcross = 0.0, curveAlong = 0.0; // 1/m, of an arched table
		double tension = 0.0;						// N/m, of a skin
		double wall = 0.0;							// N, what the wall under the rim opposes to its turning (N.m per metre and radian)
		double airSpring = 0.0;						// Pa/m^3 of air pushed into the bowl
		double plugArea = 0.0, plugMass = 0.0;		// m^2 and kg of the air in the sound hole
	};
}
