// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "grm.hpp"
#include "models/model.hpp"

namespace instrument
{

	static constexpr double PI = 3.14159265358979323846;

	inline void solve_network(const grm::Settings& s, double sampleRate, Model& outModel)
	{
		grm::Network globalNet;
		const double one_percent = 0.01 / grm::LN10;
		std::map<std::string, grm::Measurement> measurements;

		auto pos_or = [](double v, double fallback) -> double
			{
				return (std::isfinite(v) && v > 0.0) ? v : fallback;
			};

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			std::string p = "m" + std::to_string(i + 1) + "_";
			auto& m = outModel.modules[i];

			m.geom = (int)std::lround(s[p + "geom"]);
			m.body = (int)std::lround(s[p + "body"]);
			m.body_size = pos_or(s[p + "body_size"], 1.0);
			m.pitchOffset = s[p + "pitch"];
			m.shape_z = s[p + "shape_z"];
			m.shape_x = s[p + "shape_x"];
			m.shape_y = s[p + "shape_y"];
			m.thickness = s[p + "thickness"];
			m.density = s[p + "density"];
			m.young = s[p + "young"];
			m.loss = s[p + "loss"];
			m.pos = s[p + "pos"];
			m.pickup = s[p + "pickup"];
			m.outMix = s[p + "out_mix"];
			m.pan = s[p + "pan"];

			m.strike_f = pos_or(s[p + "strike_f"], 3.0);
			m.pluck_f = pos_or(s[p + "pluck_f"], 5.0);
			m.bow_f = pos_or(s[p + "bow_f"], 0.5);
			m.blow_f = pos_or(s[p + "blow_f"], 0.5);
			m.break_f = pos_or(s[p + "break_f"], 2.0);

			m.lfo.wave = static_cast<int>(std::lround(s[p + "lfo_wave"]));
			m.lfo.target = static_cast<int>(std::lround(s[p + "lfo_target"]));
			m.lfo.rate = s[p + "lfo_rate"];
			m.lfo.depth = s[p + "lfo_depth"];

			double rawUserParam = s[p + "tension"];

			if (m.geom != GEOM_OFF && m.thickness > 0.0 && m.density > 0.0)
			{
				std::string id = std::to_string(i);

				const double young_val = pos_or(m.young, 1e8);
				const double tension_val = pos_or(rawUserParam, 5.0);
				const double loss_val = pos_or(m.loss, 1e-5);
				const double pitch_hz = 440.0 * std::pow(2.0, m.pitchOffset / 12.0);
				const double shape_factor = 1.0 + std::max(0.0, m.shape_z);
				const double approx_impedance = std::max(1.0, std::sqrt(young_val * m.density) * m.thickness);

				globalNet.add_node("thick_" + id, m.thickness);
				globalNet.add_node("dens_" + id, m.density);
				globalNet.add_node("young_" + id, young_val);
				globalNet.add_node("force_param_" + id, tension_val);
				globalNet.add_node("pitch_hz_" + id, pitch_hz);
				globalNet.add_node("shape_z_" + id, shape_factor);
				globalNet.add_node("loss_" + id, loss_val);
				globalNet.add_node("impedance_" + id, approx_impedance);

				if (m.geom == GEOM_STRING || m.geom == GEOM_MEMBRANE)
				{
					globalNet.add_log("tension_law_" + id,
						{ { "young_" + id, 0 }, { "dens_" + id, 1 }, { "thick_" + id, 1 }, { "force_param_" + id, -1 } },
						0.0, 1e-9);
				}
				else
				{
					globalNet.add_log("flexion_law_" + id,
						{ { "young_" + id, 1 }, { "thick_" + id, 3 }, { "force_param_" + id, -1 } },
						0.0, 1e-9);
				}

				globalNet.add_log("pitch_shape_link_" + id,
					{ { "pitch_hz_" + id, 1.0 }, { "shape_z_" + id, 0.25 } },
					std::log10(pitch_hz * std::pow(shape_factor, 0.25)),
					1e-1);

				globalNet.add_log("loss_stiffness_link_" + id,
					{ { "loss_" + id, 1.0 }, { "young_" + id, 0.05 }, { "thick_" + id, 0.05 } },
					std::log10(loss_val * std::pow(young_val, 0.05) * std::pow(m.thickness, 0.05)),
					1e-1);

				globalNet.add_node("auto_gain_" + id, 1.0);
				globalNet.add_log("auto_gain_law_" + id,
					{ { "auto_gain_" + id, 1.0 }, { "impedance_" + id, 0.5 }, { "pitch_hz_" + id, 0.5 } },
					4.0, 1e-1);

				measurements["dens_" + id] = { m.density, one_percent };
				measurements["thick_" + id] = { m.thickness, one_percent };
				measurements["young_" + id] = { young_val, one_percent };
				measurements["pitch_hz_" + id] = { pitch_hz, one_percent };
				measurements["shape_z_" + id] = { shape_factor, one_percent };
				measurements["loss_" + id] = { loss_val, one_percent * 10.0 };
				measurements["impedance_" + id] = { approx_impedance, one_percent * 10.0 };
			}
		}

		outModel.coupling.c12 = s["coup_1_2"];
		outModel.coupling.c23 = s["coup_2_3"];
		outModel.coupling.c34 = s["coup_3_4"];
		outModel.coupling.c13 = s["coup_1_3"];

		auto add_pair_coupling = [&](const std::string& coup_name, double raw_coup, int idx_a, int idx_b, bool& enabled_flag)
			{
				enabled_flag = false;
				if (idx_a >= NUM_MODULES || idx_b >= NUM_MODULES)
					return;
				const auto& ma = outModel.modules[idx_a];
				const auto& mb = outModel.modules[idx_b];
				if (ma.geom == GEOM_OFF || ma.thickness <= 0.0 || ma.density <= 0.0)
					return;
				if (mb.geom == GEOM_OFF || mb.thickness <= 0.0 || mb.density <= 0.0)
					return;

				enabled_flag = true;
				const std::string sa = std::to_string(idx_a);
				const std::string sb = std::to_string(idx_b);
				const double coup_init = std::max(std::abs(raw_coup), 1e-3);

				globalNet.add_node(coup_name, coup_init);
				measurements[coup_name] = { coup_init, 0.5 };

				globalNet.add_fn(coup_name + "_pitch_affinity", { coup_name, "pitch_hz_" + sa, "pitch_hz_" + sb },
					[coup_init](const grm::Values& v)
					{
						const double c_cur = std::max(v[0], 1e-6);
						const double fa = std::max(v[1], 1e-6);
						const double fb = std::max(v[2], 1e-6);
						const double oct_diff = std::abs(std::log2(fa / fb));
						const double affinity = std::exp(-0.5 * oct_diff);
						const double target_c = std::clamp(coup_init * (0.25 + 0.75 * affinity), 1e-4, 1.0);
						return std::log10(c_cur) - std::log10(target_c);
					}, 2e-2);
			};

		bool has_c12 = false, has_c23 = false, has_c34 = false, has_c13 = false;
		add_pair_coupling("coup_1_2", outModel.coupling.c12, 0, 1, has_c12);
		add_pair_coupling("coup_2_3", outModel.coupling.c23, 1, 2, has_c23);
		add_pair_coupling("coup_3_4", outModel.coupling.c34, 2, 3, has_c34);
		add_pair_coupling("coup_1_3", outModel.coupling.c13, 0, 2, has_c13);

		auto solvedResult = globalNet.solve(measurements);

		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (outModel.modules[i].geom != GEOM_OFF && outModel.modules[i].thickness > 0.0 && outModel.modules[i].density > 0.0)
			{
				std::string id = std::to_string(i);
				outModel.modules[i].tension = solvedResult["force_param_" + id];
				outModel.modules[i].loss = solvedResult["loss_" + id];

				double relational_gain = solvedResult["auto_gain_" + id];
				if (std::isfinite(relational_gain) && relational_gain > 0.0)
				{
					outModel.modules[i].autoGain = std::clamp(relational_gain, 0.2, 5.0);
				}
			}
			else
			{
				outModel.modules[i].tension = s["m" + std::to_string(i + 1) + "_tension"];
				outModel.modules[i].autoGain = 1.0;
			}
		}

		if (has_c12)
			outModel.coupling.c12 = std::clamp(solvedResult["coup_1_2"], 0.0, 1.0);
		if (has_c23)
			outModel.coupling.c23 = std::clamp(solvedResult["coup_2_3"], 0.0, 1.0);
		if (has_c34)
			outModel.coupling.c34 = std::clamp(solvedResult["coup_3_4"], 0.0, 1.0);
		if (has_c13)
			outModel.coupling.c13 = std::clamp(solvedResult["coup_1_3"], 0.0, 1.0);

		double rSize = s["coup_room"];
		double rAbs = s["coup_absorp"];
		outModel.masterLevel = s["coup_level"];

		double c = 343.0;
		double W = rSize, D = 0.75 * W, H = std::max(2.4, 0.35 * W);
		double V = W * D * H, S = 2.0 * (W * D + W * H + D * H);
		double rt60 = 0.161 * V / (S * rAbs);
		double mean_free_path = 4.0 * V / S;
		static const double SPREAD[grmg::RoomConfig::LINES] = { 1.0, 1.31, 1.71, 2.13 };

		for (int i = 0; i < grmg::RoomConfig::LINES; ++i)
		{
			int len = std::max(17, (int)(mean_free_path / c * sampleRate * SPREAD[i])) | 1;
			outModel.room.line_lens[i] = len;
			outModel.room.g[i] = std::pow(10.0, -3.0 * len / (rt60 * sampleRate));
		}

		double dist = 2.0;
		outModel.room.ddelay = std::max(1, (int)(dist / c * sampleRate));
		outModel.room.direct_gain = 1.0 / dist;
		double critical = 0.057 * std::sqrt(V / rt60);
		double g_mean = 0.25 * (outModel.room.g[0] + outModel.room.g[1] + outModel.room.g[2] + outModel.room.g[3]);
		outModel.room.wet = std::sqrt(std::max(1.0 - g_mean * g_mean, 1e-6)) / critical;
		outModel.room.air_a = std::exp(-2.0 * PI * 10000.0 / sampleRate);

		double total_energy_factor = 0.0;
		int active_mods = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			if (outModel.modules[i].geom != GEOM_OFF)
			{
				total_energy_factor += outModel.modules[i].autoGain;
				active_mods++;
			}
		}

		outModel.masterAutoGain = active_mods > 0 ? std::clamp(1.0 / std::sqrt(static_cast<double>(active_mods) * 0.75 + 0.25), 0.4, 1.0) : 1.0;
	}

} // namespace instrument