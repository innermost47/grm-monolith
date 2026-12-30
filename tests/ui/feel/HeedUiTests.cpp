// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The tablas follow the sitar without sticking to it: one firm note hardly moves them, a phrase that turns firm takes them along. The Influence
// of whoever leads says how much its playing moves the others, the Sensitivity of whoever follows how much it lets itself be moved.
#include <algorithm>
#include <cmath>
#include "support/stage/TablaDuo.hpp"
#include "core/feel/AttackField.h"
#include "core/feel/FeelConstants.hpp"
#include "widgets/feel/FeelModuleBlock.h"
#include "widgets/knobs/ParamKnob.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;
	constexpr double STROKE = 1.0 / 3.0, SOFT = 0.5, FIRM = 0.8; // seconds, forces of the keys
	constexpr int DRONE = 1;
	const juce::String INFLUENCE = juce::String("m1_") + feel::INFLUENCE_ID, DAYAN_HEED = juce::String("m3_") + feel::HEED_ID;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Heeded : TablaDuo
	{
		explicit Heeded(const juce::String &knob = INFLUENCE, float share = 1.0f)
		{
			sparse();
			set(state, knob, share);
			playing(true);
		}
		double lift() const { return data.feel.lift(DAYAN); }
		// The furthest the tablas go in one hundredth of a second while the sitar plays.
		double climb(double seconds, double force)
		{
			double most = 0.0, before = lift();
			for (double at = 0.0, next = 0.0; at < seconds; at += 0.01)
			{
				if (at >= next)
				{
					hands.down(62, static_cast<float>(force));
					next += STROKE;
				}
				wait(0.01);
				if (at >= next - STROKE + 0.1)
					hands.up(62);
				most = std::max(most, std::abs(lift() - before));
				before = lift();
			}
			hands.up(62);
			return most;
		}
	};

	void followsAPhrase()
	{
		Heeded s;
		s.climb(8.0, SOFT);
		const double before = s.lift();
		double jump = s.climb(STROKE, FIRM);
		const double one = s.lift();
		jump = std::max(jump, s.climb(1.0, SOFT));
		const double after = s.lift();
		s.climb(6.0, SOFT);
		const double calm = s.lift();
		jump = std::max(jump, s.climb(2.0, FIRM));
		const double soon = s.lift();
		jump = std::max(jump, s.climb(3.0, FIRM));
		const double late = s.lift();
		std::printf("    from %+.2f: one firm note %+.2f, a second later %+.2f. From %+.2f: a firm phrase %+.2f after two seconds, %+.2f after five. The furthest in 10 ms: %.3f\n", before, one, after, calm, soon, late, jump);
		check(std::max(one, after) - before < 0.4 * (late - calm), "one firm note hardly moves the tablas");
		check(late > calm + 0.4 && soon - calm > 0.4 * (late - calm), "a phrase that turns firm has them within two seconds");
		check(jump < 0.1, "and never at a stroke");
	}

	// The same phrase with that knob at 0, 100 and 200 %.
	void isHeeded(const juce::String &its)
	{
		const bool one = its == DAYAN_HEED;
		double went[3]{};
		for (int i = 0; i < 3; ++i)
		{
			Heeded s(its, static_cast<float>(i));
			s.climb(6.0, SOFT);
			const double calm = s.lift();
			s.climb(4.0, FIRM);
			went[i] = s.lift() - calm;
			if (i > 0)
				continue;
			check(s.data.feel.source(SITAR).presence() > 0.5 && std::abs(s.lift()) < 0.05, one ? "Sensitivity at 0 %: it hears the sitar and stays calm" : "Influence at 0 %: it plays and carries nobody");
			check((s.data.feel.lift(BAYAN) > 0.3) == one, one ? "the other drum goes along all the same: each its own" : "neither drum moves");
			// Turned back under the hand, the tablas glide there.
			set(s.state, its, 2.0f);
			const double jump = s.climb(3.0, FIRM);
			check(jump < 0.1 && s.lift() > 0.3, "turned up while it plays, they glide there");
		}
		std::printf("    %s: the same phrase moves it by %+.2f at 0 %%, %+.2f at 100 %%, %+.2f at 200 %%\n", its.toRawUTF8(), went[0], went[1], went[2]);
		check(std::abs(went[0]) < 0.05 && went[1] > 0.4 && went[2] > 1.2 * went[1], "the knob says how far it takes them");
	}

	void knob()
	{
		TablaDuo s;
		showView(*s.processor, *s.editor, MainView::Feel);
		s.wait(0.1);
		const auto find = [&](int module, const char *id) { return control<ParamKnob>(*s.editor, "m" + juce::String(module + 1) + "_" + id); };
		auto *mine = find(SITAR, feel::INFLUENCE_ID), *most = find(SITAR, feel::MOST_ID);
		const auto shows = [&](int module, bool follows)
		{
			const auto *seen = find(module, follows ? feel::HEED_ID : feel::INFLUENCE_ID);
			return seen != nullptr && seen->isEnabled() && find(module, follows ? feel::INFLUENCE_ID : feel::HEED_ID) == nullptr;
		};
		check(mine != nullptr && mine->isShowing() && mine->isEnabled() && !most->isEnabled(), "the sitar leads: its Influence serves, the others wait");
		if (mine == nullptr)
			return;
		check(shows(SITAR, false) && shows(DAYAN, true) && shows(BAYAN, true) && !find(DRONE, feel::INFLUENCE_ID)->isEnabled(), "the tablas follow: they show Sensitivity in its place, and a drone that plays alone waits");
		const auto place = mine->getBounds();
		set(s.state, "m1_feel", 1.0f);
		set(s.state, "m3_feel", 0.0f);
		s.wait(0.1);
		check(shows(SITAR, true) && shows(DAYAN, false) && find(SITAR, feel::HEED_ID)->getBounds() == place, "their switches turned over, so are the two knobs");
		set(s.state, "m1_feel", 0.0f);
		set(s.state, "m3_feel", 1.0f);
		s.wait(0.1);
		const auto value = [&] { return s.state.getRawParameterValue(INFLUENCE)->load(); };
		pullMouse(mine->getSlider(), {0.0f, 400.0f});
		check(value() == 0.0f, "pulled right down: nothing");
		s.processor->edits().move(false);
		s.wait(0.05);
		check(value() == 1.0f, "one undo gives it back");
		s.processor->edits().move(true);
		s.wait(0.05);
		check(value() == 0.0f, "and once more, taken back");
		set(s.state, INFLUENCE, 1.6f);
		const auto saved = s.processor->sessionXml();
		set(s.state, INFLUENCE, 0.2f);
		check(s.processor->restore(*saved) && std::abs(value() - 1.6f) < 1.0e-6f, "a project keeps it");
		auto *params = saved->getChildByName(s.state.state.getType().toString());
		auto *param = params != nullptr ? params->getChildByAttribute(APVTS_PARAM_ID, INFLUENCE) : nullptr;
		if (param != nullptr)
			params->removeChildElement(param, true);
		check(param != nullptr && s.processor->restore(*saved) && value() == 1.0f, "an older one has it at 100 %");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	followsAPhrase();
	isHeeded(INFLUENCE);
	isHeeded(DAYAN_HEED);
	knob();
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
