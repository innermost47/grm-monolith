// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace instrument
{
	// A small square matrix, row by row.
	class SquareMatrix
	{
	public:
		explicit SquareMatrix(int size = 0) : n(size), cells(static_cast<std::size_t>(size) * static_cast<std::size_t>(size)) {}
		int size() const { return n; }
		double &operator()(int row, int column) { return cells[static_cast<std::size_t>(row * n + column)]; }
		double operator()(int row, int column) const { return cells[static_cast<std::size_t>(row * n + column)]; }

	private:
		int n;
		std::vector<double> cells;
	};

	// The modes of K u = w^2 M u, both symmetric and M positive: u' M u = 1. Throws when M is not positive.
	class SymmetricModes
	{
	public:
		SymmetricModes(const SquareMatrix &stiffness, const SquareMatrix &mass);
		int count() const { return shapes.size(); }
		double squared(int mode) const { return values[static_cast<std::size_t>(mode)]; } // w^2, from the lowest
		double part(int mode, int coordinate) const { return shapes(mode, coordinate); }

		// Adds B' C^-1 B to `stiffness`, C symmetric and positive: what B gains by leaning on the hidden coordinates of C.
		static void lean(SquareMatrix &stiffness, const SquareMatrix &hidden, const SquareMatrix &link);

	private:
		static SquareMatrix lower(const SquareMatrix &positive); // Cholesky
		std::vector<double> values;
		SquareMatrix shapes;
	};
}
