// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include <random>
#include "models/model.hpp"

namespace instrument
{
	static constexpr double SQRT2 = 1.41421356237309504880;

	struct RawMode
	{
		double f, at_e, at_p;
	};

	struct StereoOutput
	{
		double left = 0.0;
		double right = 0.0;
	};

	inline double bar_shape(int n, double beta, double x)
	{
		double s = (n % 2 == 1) ? 1.0 : -1.0;
		return std::cos(beta * x) - std::sin(beta * x) + std::exp(-beta * x) + s * std::exp(-beta * (1.0 - x));
	}

	struct ResonatorBank
	{
		int count = 0;
		double a1[MODES_PER_MODULE], a2[MODES_PER_MODULE], b[MODES_PER_MODULE];
		double q[MODES_PER_MODULE], q1[MODES_PER_MODULE];
		double at_e[MODES_PER_MODULE], at_p[MODES_PER_MODULE];
		double at_p_cur[MODES_PER_MODULE];
		double mass = 1.0;

		void reset()
		{
			count = 0;
			for (int k = 0; k < MODES_PER_MODULE; ++k)
			{
				q[k] = q1[k] = 0.0;
				a1[k] = a2[k] = b[k] = 0.0;
				at_e[k] = at_p[k] = at_p_cur[k] = 0.0;
			}
		}

		void setup(const BodyModuleParams &p, double f0, double sr, bool keepState = false)
		{
			if (!keepState)
				reset();

			if (p.geom == GEOM_OFF)
			{
				count = 0;
				return;
			}

			double effectiveScale = juce::jmax(0.1, p.body_size);
			double noteFreq = (f0 * std::pow(2.0, p.pitchOffset / 12.0)) / effectiveScale;
			std::vector<RawMode> raw;

			if (p.geom == GEOM_STRING)
			{
				double r = p.thickness, T = p.tension;
				double mu = p.density * PI * r * r, c = std::sqrt(T / mu);
				double L = (c / (2.0 * noteFreq)) * effectiveScale;
				mass = mu * L;
				for (int n = 1; n <= MODES_PER_MODULE; ++n)
				{
					double f = (n * c / (2.0 * L)) * (1.0 + p.shape_z * 0.05 * n + 0.02 * p.shape_x - 0.02 * p.shape_y);
					raw.push_back({f, SQRT2 * std::sin(n * PI * (p.pos + 0.03 * p.shape_x)), SQRT2 * std::sin(n * PI * (p.pickup + 0.03 * p.shape_y))});
				}
			}
			else if (p.geom == GEOM_BAR)
			{
				static const double BETA[4] = {4.73, 7.85, 11.0, 14.14};
				double K = std::sqrt(p.young * p.thickness * p.thickness / (12.0 * p.density));
				double L = std::sqrt(BETA[0] * BETA[0] * K / (2.0 * PI * noteFreq));
				mass = p.density * p.thickness * p.thickness * 1.5 * L * effectiveScale;
				for (int n = 1; n <= MODES_PER_MODULE; ++n)
				{
					double beta = n <= 4 ? BETA[n - 1] : (2 * n + 1) * PI / 2.0;
					double arch = (n == 2) ? (1.0 - 0.25 * p.shape_z + 0.1 * p.shape_x) : (1.0 + 0.05 * p.shape_y);
					double f = (beta * beta * K / (2.0 * PI * L * L)) * arch;
					raw.push_back({f, bar_shape(n, beta, p.pos + 0.05 * p.shape_x), bar_shape(n, beta, p.pickup + 0.05 * p.shape_y)});
				}
			}
			else if (p.geom == GEOM_MEMBRANE)
			{
				double sigma = p.density * p.thickness;
				double c = std::sqrt(p.tension / sigma);
				double R = (2.4048 * c / (2.0 * PI * noteFreq)) * effectiveScale;
				mass = sigma * PI * R * R;
				for (int n = 1; n <= MODES_PER_MODULE; ++n)
				{
					double f = noteFreq * std::sqrt((double)n) * (1.0 + 0.03 * p.shape_x - 0.03 * p.shape_y);
					raw.push_back({f, std::sin(n * PI * (p.pos + p.shape_z * 0.1)), std::sin(n * PI * (p.pickup + p.shape_z * 0.1))});
				}
			}
			else if (p.geom == GEOM_DISC)
			{
				double h = p.thickness;
				double K = std::sqrt(p.young * h * h / (12.0 * p.density));
				double R = std::sqrt(2.0 * PI * K / noteFreq) * effectiveScale;
				mass = juce::jmax(0.001, p.density * PI * R * R * h * 0.1);
				double domeShift = p.shape_z * 800.0 / effectiveScale;
				for (int m_d = 0; m_d <= 5; ++m_d)
				{
					for (int n_c = 0; n_c <= 3; ++n_c)
					{
						if (m_d == 0 && n_c == 0)
							continue;
						double beta = (2.0 * n_c + m_d) * (1.0 + 0.08 * p.shape_x * m_d - 0.08 * p.shape_y * n_c);
						double f = std::sqrt(std::pow((beta * beta * PI / (2.0 * R * R)) * K, 2.0) + domeShift * domeShift);
						raw.push_back({f, SQRT2 * std::cos(m_d * PI * p.pos), SQRT2 * std::cos(m_d * PI * p.pickup)});
					}
				}
			}
			else
			{
				double c = 343.0;
				double L = (c / (2.0 * noteFreq)) * effectiveScale;
				mass = 0.01 * effectiveScale;
				for (int n = 1; n <= MODES_PER_MODULE; ++n)
				{
					double f = (n * noteFreq / effectiveScale) * (1.0 + p.shape_z * 0.08 * n + 0.03 * p.shape_x);
					raw.push_back({f, SQRT2 * std::sin(n * PI * p.pos), SQRT2 * std::sin(n * PI * p.pickup)});
				}
			}

			std::sort(raw.begin(), raw.end(), [](const RawMode &a, const RawMode &b)
					  { return a.f < b.f; });
			double dt = 1.0 / sr;

			int newCount = 0;
			for (const auto &r : raw)
			{
				if (newCount >= MODES_PER_MODULE || r.f >= 0.45 * sr)
					break;
				int k = newCount++;
				at_e[k] = r.at_e;
				at_p[k] = r.at_p;
				if (!keepState)
					at_p_cur[k] = r.at_p;

				double bodyLossMultiplier = 1.0;
				if (p.body == 1)
					bodyLossMultiplier = (k <= 3) ? 0.75 : 1.1;
				else if (p.body == 2)
					bodyLossMultiplier = (k <= 2) ? 1.3 : 0.95;
				else if (p.body == 3)
					bodyLossMultiplier = 0.85;
				else if (p.body == 4)
					bodyLossMultiplier = 1.05;

				double sigma = PI * r.f * p.loss * bodyLossMultiplier + 1.0;
				double w = 2.0 * PI * r.f;
				double wd = std::sqrt(std::max(w * w - sigma * sigma, 1e-6));
				double radius = std::exp(-sigma * dt);

				a1[k] = 2.0 * radius * std::cos(wd * dt);
				a2[k] = radius * radius;
				b[k] = (dt * dt) / mass;
			}
			count = newCount;
		}

		double tick(double inputForce, double dt)
		{
			if (count == 0)
				return 0.0;

			double v_p = 0.0;
			for (int k = 0; k < count; ++k)
			{
				double free = a1[k] * q[k] - a2[k] * q1[k];
				double q_next = free + b[k] * at_e[k] * inputForce;
				double v_k = (q_next - q[k]) / dt;
				q1[k] = q[k];
				q[k] = q_next;

				at_p_cur[k] += 0.005 * (at_p[k] - at_p_cur[k]);
				v_p += at_p_cur[k] * v_k;
			}

			return std::clamp(v_p, -8.0, 8.0);
		}
	};

	class LfoGenerator
	{
	public:
		void reset()
		{
			phase = 0.0;
			chaosVal = 0.0;
		}

		double tick(const LfoParams &p, double dt)
		{
			if (p.target == 0 || p.depth <= 0.001)
				return 0.0;

			phase += p.rate * dt;
			if (phase >= 1.0)
				phase -= 1.0;

			double val = 0.0;
			if (p.wave == 0)
			{
				val = std::sin(phase * 2.0 * PI);
			}
			else if (p.wave == 1)
			{
				val = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0;
			}
			else if (p.wave == 2)
			{
				val = 2.0 * (phase - 0.5);
			}
			else if (p.wave == 3)
			{
				val = (phase < 0.5) ? 1.0 : -1.0;
			}
			else if (p.wave == 4)
			{
				static std::mt19937 rng(1337);
				static std::uniform_real_distribution<double> dist(-1.0, 1.0);
				if (phase < p.rate * dt)
					chaosVal = dist(rng);
				val = chaosVal;
			}

			return val * p.depth;
		}

	private:
		double phase = 0.0;
		double chaosVal = 0.0;
	};

	class ModularVoice
	{
	public:
		bool active = false;
		bool held = true;
		int note = -1;
		double age = 0.0;
		ResonatorBank bodies[NUM_MODULES];
		LfoGenerator lfos[NUM_MODULES];
		double moduleF0[NUM_MODULES] = {440.0, 440.0, 440.0, 440.0};

		double strikeForces[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		int activeExciterType[NUM_MODULES] = {0, 0, 0, 0};
		int bowActiveSamples[NUM_MODULES] = {0, 0, 0, 0};
		double bowForce[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};
		double modOut[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

		void start(const Model &m, int n, double vel, double sr)
		{
			note = n;
			age = 0.0;
			active = true;
			held = true;
			dt = 1.0 / sr;
			velocity = vel;

			double f0 = 440.0 * std::pow(2.0, (n - 69) / 12.0);
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				moduleF0[i] = f0;
				bodies[i].setup(m.modules[i], f0, sr, false);
				strikeForces[i] = 0.0;
				bowActiveSamples[i] = 0;
				activeExciterType[i] = 0;
				lfos[i].reset();

				if (m.modules[i].geom != GEOM_OFF)
					strikeForces[i] = m.modules[i].strike_f * velocity * 2.5;
			}
		}

		void updateLiveParams(const Model &m, double sr)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				bodies[i].setup(m.modules[i], moduleF0[i], sr, true);
			}
		}

		void triggerModule(int moduleIdx, int exciterType, int noteNum, double vel, const Model &m, double sr)
		{
			if (moduleIdx < 0 || moduleIdx >= NUM_MODULES)
				return;

			active = true;
			held = true;
			age = 0.0;
			dt = 1.0 / sr;

			double f0 = 440.0 * std::pow(2.0, (noteNum - 69) / 12.0);
			moduleF0[moduleIdx] = f0;
			bodies[moduleIdx].setup(m.modules[moduleIdx], f0, sr, true);

			activeExciterType[moduleIdx] = exciterType;
			const auto &mod = m.modules[moduleIdx];

			if (exciterType == 0)
			{
				strikeForces[moduleIdx] += mod.strike_f * vel * 2.5;
			}
			else if (exciterType == 1)
			{
				strikeForces[moduleIdx] += mod.pluck_f * vel * 1.2;
			}
			else if (exciterType == 2)
			{
				bowActiveSamples[moduleIdx] = static_cast<int>(0.070 / dt);
				bowForce[moduleIdx] = mod.bow_f * vel * 5.0;
			}
			else if (exciterType == 3)
			{
				bowActiveSamples[moduleIdx] = static_cast<int>(0.150 / dt);
				bowForce[moduleIdx] = mod.blow_f * vel * 4.0;
			}
			else if (exciterType == 4)
			{
				strikeForces[moduleIdx] += mod.break_f * vel * 4.0;
				bowActiveSamples[moduleIdx] = static_cast<int>(0.025 / dt);
				bowForce[moduleIdx] = mod.break_f * vel * 8.0;
			}
		}

		void release()
		{
			held = false;
		}

		StereoOutput tick(const Model &m)
		{
			if (!active)
				return {0.0, 0.0};
			age += dt;

			double f_mod[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

			for (int i = 0; i < NUM_MODULES; ++i)
			{
				f_mod[i] += strikeForces[i];
				strikeForces[i] *= 0.88;

				if (bowActiveSamples[i] > 0)
				{
					bowActiveSamples[i]--;

					if (activeExciterType[i] == 2)
					{
						double targetV = 0.25;
						double curV = (bodies[i].count > 0) ? ((bodies[i].q[0] - bodies[i].q1[0]) / dt) : 0.0;
						double dv = targetV - curV;
						double fric = bowForce[i] * (dv / (0.1 + std::fabs(dv))) * std::exp(-2.0 * dv * dv);
						f_mod[i] += fric;
					}
					else if (activeExciterType[i] == 3)
					{
						static std::mt19937 noiseRng(1337 + i);
						std::uniform_real_distribution<double> noiseDist(-1.0, 1.0);
						double breath = noiseDist(noiseRng) * bowForce[i] * 0.4;
						f_mod[i] += breath;
					}
					else if (activeExciterType[i] == 4)
					{
						static std::mt19937 breakRng(777 + i);
						std::uniform_real_distribution<double> bDist(-1.0, 1.0);
						double snap = bDist(breakRng) * bowForce[i] * std::exp(-(0.025 - bowActiveSamples[i] * dt) * 80.0);
						f_mod[i] += snap;
					}
				}

				double lfoVal = lfos[i].tick(m.modules[i].lfo, dt);
				bool needsResonatorUpdate = false;
				BodyModuleParams modParams = m.modules[i];

				if (m.modules[i].lfo.target != 0 && std::abs(lfoVal) > 0.0001)
				{
					switch (m.modules[i].lfo.target)
					{
					case 1:
						modParams.tension = std::clamp(modParams.tension * (1.0 + lfoVal * 0.5), 5.0, 5000.0);
						needsResonatorUpdate = true;
						break;
					case 2:
						modParams.loss = std::clamp(modParams.loss * (1.0 + lfoVal), 1e-5, 0.05);
						needsResonatorUpdate = true;
						break;
					case 3:
						modParams.shape_z = std::clamp(modParams.shape_z + lfoVal * 0.5, 0.0, 1.0);
						needsResonatorUpdate = true;
						break;
					case 4:
						modParams.pickup = std::clamp(modParams.pickup + lfoVal * 0.3, 0.01, 0.99);
						needsResonatorUpdate = true;
						break;
					case 5:
						modParams.pitchOffset = std::clamp(modParams.pitchOffset + lfoVal * 12.0, -24.0, 24.0);
						needsResonatorUpdate = true;
						break;
					case 6:
						modParams.body_size = std::clamp(modParams.body_size * (1.0 + lfoVal * 0.35), 0.5, 2.0);
						needsResonatorUpdate = true;
						break;
					case 7:
						modParams.shape_x = std::clamp(modParams.shape_x + lfoVal * 0.5, -1.0, 1.0);
						needsResonatorUpdate = true;
						break;
					case 8:
						modParams.shape_y = std::clamp(modParams.shape_y + lfoVal * 0.5, -1.0, 1.0);
						needsResonatorUpdate = true;
						break;
					case 9:
						modParams.pos = std::clamp(modParams.pos + lfoVal * 0.3, 0.01, 0.99);
						needsResonatorUpdate = true;
						break;
					case 10:
						modParams.pan = std::clamp(modParams.pan + lfoVal * 0.8, -1.0, 1.0);
						break;
					case 11:
						f_mod[i] += lfoVal * modParams.strike_f * velocity * 0.5;
						break;
					default:
						break;
					}

					if (needsResonatorUpdate)
					{
						bodies[i].setup(modParams, moduleF0[i], 1.0 / dt, true);
					}
				}
			}

			double v[NUM_MODULES] = {0.0, 0.0, 0.0, 0.0};

			v[0] = bodies[0].tick(f_mod[0], dt) * (held ? 1.0 : 0.85);

			f_mod[1] += v[0] * m.coupling.c12 * 3.0;
			v[1] = bodies[1].tick(f_mod[1], dt) * (held ? 1.0 : 0.85);

			f_mod[2] += v[1] * m.coupling.c23 * 3.0 + v[0] * m.coupling.c13 * 3.0;
			v[2] = bodies[2].tick(f_mod[2], dt) * (held ? 1.0 : 0.85);

			f_mod[3] += v[2] * m.coupling.c34 * 3.0;
			v[3] = bodies[3].tick(f_mod[3], dt) * (held ? 1.0 : 0.85);

			StereoOutput out{0.0, 0.0};
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				double panClamped = std::clamp(m.modules[i].pan, -1.0, 1.0);
				double angle = (panClamped + 1.0) * (PI * 0.25);
				double gainL = std::cos(angle);
				double gainR = std::sin(angle);

				double sig = v[i] * m.modules[i].outMix * m.modules[i].autoGain;

				modOut[i] = sig;

				out.left += sig * gainL;
				out.right += sig * gainR;
			}

			if (age > 30.0 || (!held && age > 0.1 && (std::fabs(out.left) + std::fabs(out.right)) < 1e-5))
				active = false;

			return out;
		}

	private:
		double dt = 1.0 / 48000.0;
		double velocity = 1.0;
	};

	class Engine
	{
	public:
		float getModulePeakL(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksL[i].load() : 0.0f; }
		float getModulePeakR(int i) const { return (i >= 0 && i < NUM_MODULES) ? modulePeaksR[i].load() : 0.0f; }
		float getMasterPeakL() const { return masterPeakL.load(); }
		float getMasterPeakR() const { return masterPeakR.load(); }

		void prepare(double sr, int)
		{
			sampleRate = sr;
			room.prepare(sr);
			smoothGain = 1.0;
			peak = 0.0;
		}

		void updateModel(const Model &m)
		{
			model = m;
			room.applyConfig(m.room);

			for (auto &v : voices)
			{
				if (v.active)
					v.updateLiveParams(m, sampleRate);
			}
		}

		void triggerSequencerModule(int moduleIdx, int exciterType, int noteNum, float velocity)
		{
			int targetVoice = -1;
			for (int i = 0; i < MAX_VOICES; ++i)
			{
				if (voices[i].active)
				{
					targetVoice = i;
					break;
				}
			}

			if (targetVoice == -1)
			{
				targetVoice = 0;
				voices[0].start(model, noteNum, static_cast<double>(velocity), sampleRate);
			}

			voices[targetVoice].triggerModule(moduleIdx, exciterType, noteNum, static_cast<double>(velocity), model, sampleRate);
		}

		void noteOn(int note, float velocity)
		{
			int chosen = 0;
			for (int i = 0; i < MAX_VOICES; ++i)
			{
				if (!voices[i].active)
				{
					chosen = i;
					break;
				}
				if (voices[i].age > voices[chosen].age)
					chosen = i;
			}
			voices[chosen].start(model, note, (double)velocity, sampleRate);
		}

		void noteOff(int note)
		{
			for (int i = 0; i < MAX_VOICES; ++i)
			{
				if (voices[i].active && voices[i].note == note)
				{
					voices[i].release();
				}
			}
		}

		void render(juce::AudioBuffer<float> &buffer)
		{
			auto *left = buffer.getWritePointer(0);
			auto *right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
			const int frames = buffer.getNumSamples();

			double masterGain = std::pow(10.0, model.masterLevel / 20.0) * model.masterAutoGain;

			const double attack = 1.0 - std::exp(-1.0 / (0.0005 * sampleRate));
			const double release = 1.0 - std::exp(-1.0 / (0.100 * sampleRate));

			float maxModL[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
			float maxModR[NUM_MODULES] = {0.0f, 0.0f, 0.0f, 0.0f};
			float maxL = 0.0f, maxR = 0.0f;

			for (int i = 0; i < frames; ++i)
			{
				double s_left = 0.0;
				double s_right = 0.0;
				for (auto &v : voices)
				{
					if (v.active)
					{
						auto out = v.tick(model);
						s_left += out.left;
						s_right += out.right;

						for (int m = 0; m < NUM_MODULES; ++m)
						{
							double panClamped = std::clamp(model.modules[m].pan, -1.0, 1.0);
							double angle = (panClamped + 1.0) * (PI * 0.25);
							float gainL = static_cast<float>(std::cos(angle));
							float gainR = static_cast<float>(std::sin(angle));

							float sig = static_cast<float>(std::abs(v.modOut[m]));
							float sigL = sig * gainL;
							float sigR = sig * gainR;

							if (sigL > maxModL[m])
								maxModL[m] = sigL;
							if (sigR > maxModR[m])
								maxModR[m] = sigR;
						}
					}
				}

				double l, r;
				room.process(s_left, s_right, l, r);

				l *= masterGain;
				r *= masterGain;

				double currentPeak = std::max(std::fabs(l), std::fabs(r));
				double targetGain = (currentPeak > 0.95) ? (0.95 / currentPeak) : 1.0;

				double coeff = (targetGain < smoothGain) ? attack : release;
				smoothGain += coeff * (targetGain - smoothGain);

				double outL = l * smoothGain;
				double outR = r * smoothGain;

				float finalL = (float)(std::tanh(outL * 1.2) / std::tanh(1.2));
				float finalR = right ? (float)(std::tanh(outR * 1.2) / std::tanh(1.2)) : finalL;

				left[i] = finalL;
				if (right)
					right[i] = finalR;

				if (std::abs(finalL) > maxL)
					maxL = std::abs(finalL);
				if (std::abs(finalR) > maxR)
					maxR = std::abs(finalR);
			}

			for (int m = 0; m < NUM_MODULES; ++m)
			{
				modulePeaksL[m].store(maxModL[m]);
				modulePeaksR[m].store(maxModR[m]);
			}
			masterPeakL.store(maxL);
			masterPeakR.store(maxR);
		}

	private:
		double sampleRate = 48000.0;
		Model model;
		ModularVoice voices[MAX_VOICES];
		grmg::RoomDSP room;
		double smoothGain = 1.0;
		double peak = 0.0;

		std::atomic<float> modulePeaksL[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> modulePeaksR[NUM_MODULES]{0.0f, 0.0f, 0.0f, 0.0f};
		std::atomic<float> masterPeakL{0.0f};
		std::atomic<float> masterPeakR{0.0f};
	};

}