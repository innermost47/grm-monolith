// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureCircle.h"
#include <cmath>
#include <limits>
#include "../core/ParameterRegistry.h"
#include "../models/LfoParams.hpp"
#include "../models/ui.hpp"
#include "../style/BrushStroke.h"
#include "GestureNames.h"
#include "GesturePicker.h"
#include "ModuleCircle.h"
#include "ModuleTabs.h"

namespace
{
	constexpr int CAPTION = 42, LOW = 480; // px
	constexpr float SIDE = 0.46f;		   // of the height, each module
	constexpr int COURSE = 72;			   // points of a wave
	constexpr float RIM = 0.44f;		   // of a halo, where its waves leave and land
	constexpr float TURNS = 3.0f, SWELL = 0.1f, SWELL_MOST = 0.05f; // of a wave on its way; their height, of its length and at most of the panel's
	constexpr float THICK = 11.0f, DROP = 8.0f, EDGE = 6.0f;		// px: its stroke at full reach, where it lands, what stays free around
	constexpr float TAG_HEIGHT = 40.0f, TAG_PAD = 11.0f;
	// Two neighbours send their waves round the outside, clear of the names and of those that cross in the middle.
	constexpr float LEAVES = juce::MathConstants<float>::pi / 4.0f; // from the straight way
	constexpr float FAN = juce::MathConstants<float>::pi / 6.0f, FAN_ALL = 1.8f, NEAR = 0.2f; // between those of the same pair
	constexpr float BOW = 0.4f, BEND = 0.09f; // of the way: how far it bows round the outside, or bends through the middle
	constexpr float LANE = 52.0f;			  // px, between those that cross
	constexpr float BEFORE_CROSSING = 0.3f;	  // of the way, their tags
	constexpr float SHORT = 130.0f;			  // px: a wave too short for two lines
	constexpr int SLIDES = COURSE / 2;

	// From a point inside, how far the edge is.
	float distanceToEdge(juce::Rectangle<float> area, juce::Point<float> from, juce::Point<float> direction)
	{
		const auto along = [](float way, float low, float high) { return std::abs(way) < 1.0e-4f ? std::numeric_limits<float>::max() : (way > 0.0f ? high : low) / way; };
		return juce::jmin(along(direction.x, area.getX() - from.x, area.getRight() - from.x), along(direction.y, area.getY() - from.y, area.getBottom() - from.y));
	}
	juce::Font titleFont() { return juce::FontOptions(ui::Typography{}.regular, juce::Font::bold); }
	juce::Font textFont() { return juce::FontOptions(ui::Typography{}.regular); }
	float widthOf(const juce::Font &font, const juce::String &text) { return juce::GlyphArrangement::getStringWidth(font, text); }
}

GestureCircle::GestureCircle(UiContext &context) : ui(context), captions(static_cast<std::size_t>(instrument::NUM_MODULES))
{
	setName("Gesture circle");
	for (int a = 0; a < instrument::NUM_MODULES; ++a)
	{
		captions[static_cast<std::size_t>(a)].name = instrument::MODULE_NAMES[a];
		halos.push_back(std::make_unique<HaloView>(ui, a));
		halos.back()->onClick = [this, a] { ui.view.module.store(a); };
		addAndMakeVisible(*halos.back());
		for (int b = a + 1; b < instrument::NUM_MODULES; ++b)
			threads.push_back({a, b, ui.state.getParameter(instrument::ParameterRegistry::couplingId(a, b))});
	}
	anchor.setInterceptsMouseClicks(false, false);
	addAndMakeVisible(anchor);
	ui.frames.add(this);
}

GestureCircle::~GestureCircle() { ui.frames.remove(this); }

bool GestureCircle::isLow() const { return getHeight() < LOW; }

float GestureCircle::haloSide() const { return SIDE * static_cast<float>(getHeight()) - (isLow() ? 0.0f : static_cast<float>(CAPTION)); }

juce::Point<float> GestureCircle::centreOf(int module) const
{
	const float tall = SIDE * static_cast<float>(getHeight());
	const auto place = ModuleCircle::place(getLocalBounds().toFloat().reduced(0.55f * tall, 0.5f * tall).withTrimmedBottom(8.0f), module);
	return isLow() ? place : place.translated(0.0f, -0.5f * CAPTION);
}

juce::Point<float> GestureCircle::middle() const
{
	juce::Point<float> sum;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		sum += centreOf(m);
	return sum / static_cast<float>(instrument::NUM_MODULES);
}

void GestureCircle::resized()
{
	const float side = haloSide();
	for (int m = 0; m < static_cast<int>(halos.size()); ++m)
		halos[static_cast<std::size_t>(m)]->setBounds(juce::Rectangle<float>(side, side).withCentre(centreOf(m)).toNearestInt());
	lay();
}

void GestureCircle::frame(double)
{
	if (!isShowing())
		return;
	bool changed = std::exchange(selected, ui.view.module.load()) != ui.view.module.load(), moved = gatherFlows();
	for (auto &thread : threads)
		changed |= std::exchange(thread.shown, thread.parameter->getValue()) != thread.parameter->getValue();
	for (int m = 0; m < static_cast<int>(captions.size()); ++m)
	{
		int moving = 0;
		for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
			moving += ui.gestures.settings(m, s).aims() ? 1 : 0;
		const auto text = ModuleTabs::instrumentOf(ui.state, m) + ", " + (moving == 0 ? juce::String("no gesture") : juce::String(moving) + (moving > 1 ? " gestures" : " gesture"));
		moved |= std::exchange(captions[static_cast<std::size_t>(m)].text, text) != text;
	}
	if (moved)
		lay();
	if (changed || moved)
		repaint();
	for (const auto &flow : flows) // they never rest
		repaint(flow.reach.getSmallestIntegerContainer());
}

bool GestureCircle::gatherFlows()
{
	const auto routing = ui.gestures.routing();
	std::vector<Flow> now;
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
			for (const auto &route : ui.gestures.settings(m, s).routes)
				if (route.target != instrument::LfoNone && route.module != m && routing.owner(route.module, route.target) == instrument::GesturePlan::indexOf(m, s))
					now.push_back({m, s, route, "Gesture " + juce::String(s + 1), {}, {}, {}});
	const auto same = [](const Flow &a, const Flow &b) { return a.module == b.module && a.slot == b.slot && a.route.module == b.route.module && a.route.target == b.route.target && a.route.amount == b.route.amount; };
	if (std::exchange(names, ui.modules.version()) == ui.modules.version() && std::equal(now.begin(), now.end(), flows.begin(), flows.end(), same))
		return false;
	flows = std::move(now);
	for (auto &flow : flows)
		flow.knob = gestureNames::knob(ui.modules, flow.route.module, flow.route.target) + " " + gestureNames::signedShare(flow.route.amount);
	return true;
}

// Between two modules that face each other: it goes through the middle.
bool GestureCircle::crosses(const Flow &flow) const
{
	const auto p = centreOf(flow.module), q = centreOf(flow.route.module);
	return ((p + q) * 0.5f).getDistanceFrom(middle()) < 0.1f * p.getDistanceFrom(q);
}

void GestureCircle::layFlow(Flow &flow, int lane, int lanes) const
{
	const int low = juce::jmin(flow.module, flow.route.module), high = juce::jmax(flow.module, flow.route.module);
	const auto p = centreOf(low), q = centreOf(high), way = q - p;
	const float length = juce::jmax(1.0f, way.getDistanceFromOrigin()), rim = RIM * haloSide();
	const auto along = way / length;
	juce::Point<float> aside(-along.y, along.x);
	const auto out = (p + q) * 0.5f - middle();
	const bool through = crosses(flow), steep = std::abs(way.y) > std::abs(way.x);
	if (aside.getDotProduct(out) < 0.0f)
		aside = -aside;
	const float off = static_cast<float>(lane) - 0.5f * static_cast<float>(lanes - 1);
	const float most = SWELL_MOST * static_cast<float>(getHeight());
	const float room = distanceToEdge(getLocalBounds().toFloat().reduced(EDGE), (p + q) * 0.5f, aside) - most - 0.5f * THICK;
	const float widest = std::asin(juce::jlimit(0.0f, 1.0f, room / rim)); // the edge of the panel is near
	const float angle = through ? 0.0f : juce::jmin(widest, steep ? LEAVES + NEAR * off : LEAVES - static_cast<float>(lane) * juce::jmin(FAN, FAN_ALL / static_cast<float>(lanes)));
	const auto start = p + along * (rim * std::cos(angle)) + aside * (rim * std::sin(angle)), end = q - along * (rim * std::cos(angle)) + aside * (rim * std::sin(angle));
	const float bow = through ? 0.0f : BOW * start.getDistanceFrom(end);
	constexpr float OVER = 4.0f / 3.0f; // how much further than the curve its handles are
	const auto handles = aside * (through ? BEND * length + LANE * off : juce::jmin(bow * std::sin(angle), OVER * juce::jmax(0.0f, room - rim * std::sin(angle))));
	const auto forward = along * (through ? length / 3.0f : bow * std::cos(angle));
	juce::Path path;
	path.startNewSubPath(start);
	path.cubicTo(start + forward + handles, end - forward + handles, end);
	const float total = path.getLength(), swell = juce::jmin(most, SWELL * total);
	const auto at = [&](float u) { return path.getPointAlongPath(total * (flow.module == low ? u : 1.0f - u)); };
	flow.course.clear();
	flow.beside.clear();
	for (int k = 0; k <= COURSE; ++k)
	{
		const float u = static_cast<float>(k) / COURSE;
		const auto ahead = at(juce::jmin(1.0f, u + 0.01f)) - at(juce::jmax(0.0f, u - 0.01f));
		const float step = juce::jmax(1.0e-3f, ahead.getDistanceFromOrigin());
		flow.course.push_back(at(u));
		flow.beside.push_back(juce::Point<float>(ahead.y, -ahead.x) * (swell * std::sin(juce::MathConstants<float>::pi * u) / step));
	}
	flow.reach = path.getBounds().expanded(swell + THICK);
	flow.length = total;
}

// A tag slides along its wave until it covers no name. A short wave, or one among many, only says which gesture it is.
void GestureCircle::layTag(Flow &flow, float place, std::vector<juce::Rectangle<float>> &taken) const
{
	const auto panel = getLocalBounds().toFloat().reduced(EDGE);
	const auto tagAt = [&](float u, bool brief)
	{
		const float wide = 2.0f * TAG_PAD + juce::jmax(widthOf(titleFont(), flow.title), brief ? 0.0f : widthOf(textFont(), flow.knob));
		return juce::Rectangle<float>(wide, brief ? 0.5f * TAG_HEIGHT : TAG_HEIGHT).withCentre(flow.course[static_cast<std::size_t>(juce::roundToInt(u * COURSE))]).constrainedWithin(panel);
	};
	flow.tag = tagAt(place, true);
	for (const bool brief : {false, true})
		for (int step = 0; step < 2 * SLIDES && (brief || flow.length > SHORT); ++step) // here, then further and further on both sides
			if (const float u = place + static_cast<float>(step % 2 == 0 ? step / 2 : -(step + 1) / 2) / COURSE; u > 0.05f && u < 0.95f)
				if (const auto tag = tagAt(u, brief); std::none_of(taken.begin(), taken.end(), [&](const auto &other) { return other.intersects(tag); }))
				{
					flow.tag = tag;
					taken.push_back(tag);
					return;
				}
}

void GestureCircle::lay()
{
	std::vector<juce::Rectangle<float>> taken;
	for (int m = 0; m < static_cast<int>(captions.size()); ++m)
	{
		const auto halo = halos[static_cast<std::size_t>(m)]->getBounds();
		auto &caption = captions[static_cast<std::size_t>(m)];
		const int wide = 24 + juce::roundToInt(juce::jmax(widthOf(juce::FontOptions(17.0f, juce::Font::bold), caption.name), widthOf(textFont(), caption.text)));
		const bool left = halo.getCentreX() < getWidth() / 2;
		caption.place = isLow() ? juce::Rectangle<int>(wide, CAPTION).withPosition(left ? halo.getRight() - 8 : halo.getX() + 8 - wide, halo.getCentreY() - CAPTION / 2)
								: juce::Rectangle<int>(wide, CAPTION).withCentre({halo.getCentreX(), halo.getBottom() + CAPTION / 2});
		caption.place = caption.place.constrainedWithin(getLocalBounds().reduced(4));
		taken.push_back(caption.place.toFloat());
	}
	const auto pairOf = [](const Flow &f) { return std::pair{juce::jmin(f.module, f.route.module), juce::jmax(f.module, f.route.module)}; };
	for (std::size_t i = 0; i < flows.size(); ++i)
	{
		int lane = 0, lanes = 0;
		for (std::size_t j = 0; j < flows.size(); ++j)
			if (pairOf(flows[j]) == pairOf(flows[i]))
			{
				lane += j < i ? 1 : 0;
				++lanes;
			}
		layFlow(flows[i], lane, lanes);
		const float place = crosses(flows[i]) ? BEFORE_CROSSING : static_cast<float>(lane + 1) / static_cast<float>(lanes + 1);
		layTag(flows[i], flows[i].module < flows[i].route.module ? place : 1.0f - place, taken);
	}
}

void GestureCircle::paintFlow(juce::Graphics &g, const Flow &flow) const
{
	const auto settings = ui.gestures.settings(flow.module, flow.slot);
	const bool heard = ui.gestures.isOn(flow.module) && ui.gestures.isOn(flow.route.module);
	const auto share = static_cast<float>(settings.depth * flow.route.amount); // which way it goes included
	const double phase = ui.gestures.phase(flow.module, flow.slot);
	std::vector<juce::Point<float>> points;
	for (std::size_t k = 0; k < flow.course.size(); ++k)
	{
		const float u = static_cast<float>(k) / COURSE;
		const double then = phase - u * TURNS; // it leaves now and lands later
		const auto wave = static_cast<float>(instrument::GesturePreview::wave(settings.wave, then - std::floor(then)));
		points.push_back(flow.course[k] + flow.beside[k] * (share * wave));
	}
	const float strength = std::abs(share), alpha = heard && strength > 0.001f ? 0.95f : 0.35f;
	g.setGradientFill(juce::ColourGradient(ui::moduleColour(flow.module).withAlpha(alpha), points.front(), ui::moduleColour(flow.route.module).withAlpha(alpha), points.back(), false));
	g.fillPath(BrushStroke::along(points, 4.0f + (THICK - 4.0f) * strength));
	g.setColour(ui::moduleInk(flow.route.module).withAlpha(alpha));
	g.fillPath(BrushStroke::drop(points.back(), 0.5f * DROP * (1.0f + strength)));
}

void GestureCircle::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	for (const auto &thread : threads)
	{
		const float value = thread.parameter->getValue();
		const auto a = centreOf(thread.from), b = centreOf(thread.to), way = b - a;
		const juce::Point<float> beside(-way.y, way.x);
		std::vector<juce::Point<float>> points;
		constexpr int COUNT = 40;
		for (int i = 0; i <= COUNT; ++i) // one turns into the other
		{
			const float u = static_cast<float>(i) / COUNT;
			points.push_back(a + way * u + beside * (0.12f * std::sin(juce::MathConstants<float>::twoPi * u)));
		}
		const float alpha = (0.14f + 0.2f * value) * (ui.gestures.isOn(thread.from) && ui.gestures.isOn(thread.to) ? 1.0f : 0.4f);
		g.setGradientFill(juce::ColourGradient(ui::moduleColour(thread.from).withAlpha(alpha), a, ui::moduleColour(thread.to).withAlpha(alpha), b, false));
		g.fillPath(BrushStroke::along(points, 1.5f + 6.0f * value));
	}
	for (const auto &flow : flows)
		paintFlow(g, flow);
	for (int m = 0; m < static_cast<int>(captions.size()); ++m)
	{
		const auto &caption = captions[static_cast<std::size_t>(m)];
		g.setColour(m == selected ? ui::moduleWell(m) : juce::Colour(p.charcoalDark).withAlpha(0.72f));
		g.fillRoundedRectangle(caption.place.toFloat(), 14.0f);
		auto text = caption.place;
		g.setColour(ui::moduleInk(m));
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(caption.name, text.removeFromTop(CAPTION / 2 + 2), juce::Justification::centredBottom);
		g.setFont(textFont());
		g.setColour(juce::Colour(p.warmWhite));
		g.drawText(caption.text, text, juce::Justification::centredTop);
	}
	for (const auto &flow : flows)
	{
		g.setColour(juce::Colour(p.obsidian).withAlpha(0.88f));
		g.fillRoundedRectangle(flow.tag, juce::jmin(14.0f, 0.5f * flow.tag.getHeight()));
		auto text = flow.tag;
		const bool brief = text.getHeight() < TAG_HEIGHT;
		g.setColour(ui::moduleInk(flow.module));
		g.setFont(titleFont());
		g.drawText(flow.title, brief ? text : text.removeFromTop(0.5f * TAG_HEIGHT + 1.0f), brief ? juce::Justification::centred : juce::Justification::centredBottom);
		if (brief)
			continue;
		g.setFont(textFont());
		g.setColour(ui::moduleInk(flow.route.module));
		g.drawText(flow.knob, text, juce::Justification::centredTop);
	}
}

const GestureCircle::Flow *GestureCircle::flowAt(juce::Point<float> position) const
{
	const auto found = std::find_if(flows.begin(), flows.end(), [&](const Flow &flow) { return flow.tag.contains(position); });
	return found != flows.end() ? &*found : nullptr;
}

void GestureCircle::mouseMove(const juce::MouseEvent &e)
{
	setMouseCursor(flowAt(e.position) != nullptr ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void GestureCircle::mouseUp(const juce::MouseEvent &e)
{
	const auto *flow = e.mouseWasClicked() && !e.mods.isPopupMenu() ? flowAt(e.position) : nullptr;
	if (flow == nullptr)
		return;
	ui.view.module.store(flow->module);
	anchor.setBounds(flow->tag.toNearestInt());
	picker = GesturePicker::open(ui, anchor, flow->module, flow->slot);
}
