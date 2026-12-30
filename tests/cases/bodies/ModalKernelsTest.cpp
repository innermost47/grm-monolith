// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/bodies/ModalKernelsTest.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include "core/simd/ModalKernels.h"

namespace grmtest
{
	namespace
	{
		using instrument::ModalKernels;
		constexpr int MOST = 67;

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// Everything the kernels return for one bank, end to end.
		std::vector<double> all(const ModalKernels &kernels, int count)
		{
			std::mt19937 dice(static_cast<unsigned>(count + 1));
			std::uniform_real_distribution<double> any(-1.0, 1.0);
			const auto row = [&](int size) { std::vector<double> r(static_cast<std::size_t>(size)); for (auto &x : r) x = any(dice); return r; };
			const auto a1 = row(MOST), a2 = row(MOST), b = row(MOST), radius = row(MOST), at = row(MOST), aim = row(MOST), extra = row(MOST), rows = row(6 * MOST), coefficients = row(5 * 68);
			auto q = row(MOST), before = row(MOST), heard = row(MOST), x = row(MOST), v = row(MOST), y = std::vector<double>(68);
			std::vector<double> out(6);
			kernels.dots(6, MOST, count, rows.data(), q.data(), out.data());
			out.push_back(kernels.dot(count, at.data(), q.data()));
			for (const int steps : {1, 3})
			{
				const auto point = kernels.look({count, steps, a1.data(), a2.data(), b.data(), radius.data(), at.data(), q.data(), before.data(), heard.data(), 0.3});
				out.insert(out.end(), {point.moved, point.yields, point.displacement, point.came});
			}
			out.push_back(kernels.step({count, a1.data(), a2.data(), b.data(), radius.data(), at.data(), aim.data(), nullptr, q.data(), before.data(), heard.data(), 0.7, -0.2, 0.005}));
			out.push_back(kernels.step({count, a1.data(), a2.data(), b.data(), radius.data(), at.data(), aim.data(), extra.data(), q.data(), before.data(), heard.data(), 0.7, -0.2, 0.005}));
			out.push_back(kernels.push(count, at.data(), 0.4, q.data(), heard.data()));
			kernels.shift(count, b.data(), 0.1, q.data(), before.data());
			double sound = 0.25;
			out.push_back(kernels.turn({count, a1.data(), a2.data(), b.data(), at.data(), x.data(), v.data()}, sound));
			out.push_back(sound);
			const auto s = row(5 * 68);
			kernels.biquads(68, coefficients.data(), 68, s.data(), s.data() + 68, s.data() + 136, s.data() + 204, s.data() + 272, y.data());
			for (const auto *part : {&q, &before, &heard, &x, &v, &y})
				out.insert(out.end(), part->begin(), part->end());
			return out;
		}
	}

	bool ModalKernelsTest::run()
	{
		bool ok = true, same = true;
		if (const auto *wide = ModalKernels::wide(); wide != nullptr && &ModalKernels::get() == wide)
		{
			for (int count = 0; count <= MOST; ++count)
			{
				const auto narrow = all(ModalKernels::narrow(), count), broad = all(*wide, count);
				same &= narrow.size() == broad.size() && std::memcmp(narrow.data(), broad.data(), narrow.size() * sizeof(double)) == 0;
			}
			ok &= expect(same, "two or four at once, the same bits, for any number of modes");
		}
		else
			std::printf("    this processor has one width only\n");

		// One mode, by hand.
		double a1 = 1.9, a2 = 0.95, b = 0.5, radius = 0.99, at = 0.8, aim = 1.0, q = 0.3, before = 0.2, heard = 0.6;
		const double next = radius * (a1 * q - radius * a2 * before) + b * (at * 2.0 + heard * -1.0);
		const auto look = ModalKernels::get().look({1, 1, &a1, &a2, &b, &radius, &at, &q, &before, &heard, -1.0});
		ok &= expect(std::abs(look.moved + look.yields * 2.0 - at * (next - q)) < 1e-15, "what an exciter feels is what its force then does");
		const double travel = ModalKernels::get().step({1, &a1, &a2, &b, &radius, &at, &aim, nullptr, &q, &before, &heard, 2.0, -1.0, 0.5});
		ok &= expect(std::abs(q - next) < 1e-15 && before == 0.3 && heard == 0.8 && std::abs(travel - 0.8 * (next - 0.3)) < 1e-15, "a mode steps as its equation says");
		return ok;
	}
}
