// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/PitchColour.h"
#include <algorithm>
#include <array>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument::light
{
	namespace
	{
		constexpr double LIGHT_SPEED = 299792458.0; // m/s
		constexpr double OCTAVES_UP = 40.0;
		constexpr double VIOLET = 415.0, RED = 645.0; // nm: beyond them the spectrum only darkens, its hue no longer turns
		constexpr double LIGHTNESS = 0.70, MOST_CHROMA = 0.4; // of OKLCH
		constexpr int PER_OCTAVE = 96, HALVINGS = 18;
		struct Three { double x, y, z; };

		// The CIE 1931 colour matching functions, as Wyman, Sloan and Shirley fit them ("Simple analytic approximations to the
		// CIE XYZ color matching functions", JCGT 2(2), 2013).
		double lobe(double nm, double middle, double left, double right)
		{
			const double t = (nm - middle) * (nm < middle ? left : right);
			return std::exp(-0.5 * t * t);
		}
		Three eye(double nm)
		{
			return {0.362 * lobe(nm, 442.0, 0.0624, 0.0374) + 1.056 * lobe(nm, 599.8, 0.0264, 0.0323) - 0.065 * lobe(nm, 501.1, 0.0490, 0.0382),
				0.821 * lobe(nm, 568.8, 0.0213, 0.0247) + 0.286 * lobe(nm, 530.9, 0.0613, 0.0322),
				1.217 * lobe(nm, 437.0, 0.0845, 0.0278) + 0.681 * lobe(nm, 459.0, 0.0385, 0.0725)};
		}

		// CIE XYZ to linear sRGB, then to OKLab (Ottosson 2020), where colours of one lightness look equally light.
		Three screen(const Three &c)
		{
			return {3.2404542 * c.x - 1.5371385 * c.y - 0.4985314 * c.z, -0.9692660 * c.x + 1.8760108 * c.y + 0.0415560 * c.z,
				0.0556434 * c.x - 0.2040259 * c.y + 1.0572252 * c.z};
		}
		double spectralHue(double nm)
		{
			const auto rgb = screen(eye(nm));
			const double l = std::cbrt(0.4122214708 * rgb.x + 0.5363325363 * rgb.y + 0.0514459929 * rgb.z);
			const double m = std::cbrt(0.2119034982 * rgb.x + 0.6806995451 * rgb.y + 0.1073969566 * rgb.z);
			const double s = std::cbrt(0.0883024619 * rgb.x + 0.2817188376 * rgb.y + 0.6299787005 * rgb.z);
			return std::atan2(0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s, 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s);
		}
		Three fromOklab(double lightness, double a, double b)
		{
			const auto cube = [](double v) { return v * v * v; };
			const double l = cube(lightness + 0.3963377774 * a + 0.2158037573 * b), m = cube(lightness - 0.1055613458 * a - 0.0638541728 * b),
				s = cube(lightness - 0.0894841775 * a - 1.2914855480 * b);
			return {4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s, -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
				-0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s};
		}
		bool shown(const Three &c)
		{
			const auto in = [](double v) { return v > -1e-4 && v < 1.0001; };
			return in(c.x) && in(c.y) && in(c.z);
		}

		double turned(double angle) { return angle - 2.0 * PI * std::floor(angle / (2.0 * PI)); }

		using Wheel = std::array<LinearColour, PER_OCTAVE>;
		const Wheel &wheel()
		{
			static const Wheel colours = []
			{
				Wheel all;
				for (int i = 0; i < PER_OCTAVE; ++i)
				{
					const double hue = PitchColour::hueOf(std::exp2(static_cast<double>(i) / PER_OCTAVE));
					double low = 0.0, high = MOST_CHROMA;
					for (int k = 0; k < HALVINGS; ++k)
					{
						const double chroma = 0.5 * (low + high);
						(shown(fromOklab(LIGHTNESS, chroma * std::cos(hue), chroma * std::sin(hue))) ? low : high) = chroma;
					}
					const auto c = fromOklab(LIGHTNESS, low * std::cos(hue), low * std::sin(hue));
					all[static_cast<std::size_t>(i)] = {static_cast<float>(std::clamp(c.x, 0.0, 1.0)), static_cast<float>(std::clamp(c.y, 0.0, 1.0)), static_cast<float>(std::clamp(c.z, 0.0, 1.0))};
				}
				return all;
			}();
			return colours;
		}
	}

	double PitchColour::hueOf(double hz)
	{
		double nm = LIGHT_SPEED / (hz * std::exp2(OCTAVES_UP)) * 1e9;
		nm *= std::exp2(-std::floor(std::log2(nm / VIOLET)));
		if (nm <= RED)
			return turned(spectralHue(nm));
		// Purples are in no rainbow: they close the circle from red to violet.
		const double red = turned(spectralHue(RED)), violet = turned(spectralHue(VIOLET));
		return turned(red - std::log2(nm / RED) / std::log2(2.0 * VIOLET / RED) * turned(red - violet));
	}

	LinearColour PitchColour::of(double hz)
	{
		const double octaves = std::log2(std::max(hz, 1e-3)), at = (octaves - std::floor(octaves)) * PER_OCTAVE;
		const int from = std::min(static_cast<int>(at), PER_OCTAVE - 1);
		const auto &all = wheel();
		const auto &a = all[static_cast<std::size_t>(from)], &b = all[static_cast<std::size_t>((from + 1) % PER_OCTAVE)];
		const auto part = static_cast<float>(at - from);
		LinearColour colour = a * (1.0f - part);
		return colour += b * part;
	}

	float PitchColour::encoded(float linear)
	{
		return linear <= 0.0031308f ? 12.92f * std::max(linear, 0.0f) : 1.055f * std::pow(std::min(linear, 1.0f), 1.0f / 2.4f) - 0.055f;
	}

	// As film does: twice the light is never twice as bright, and only a great deal of it turns white.
	LinearColour PitchColour::developed(LinearColour light, float exposure)
	{
		const auto film = [exposure](float v) { return -std::expm1(-exposure * std::max(v, 0.0f)); };
		return {film(light.r), film(light.g), film(light.b)};
	}
}
