// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The loops of FoldKernels.h, written once over `Four`: included by one file for each kind of processor, inside its own anonymous namespace.

constexpr double CONTACT_HARDENING = 5e6; // 1/m^2, cubic part of the springs in contact (Story & Titze 1995)
constexpr double WET = 1e-5;			  // m, how deep two edges sink before all of a slice touches (estimate)

// A layer of the cover: what the air, its body, its neighbours, its other half and the fold it meets do to it.
struct CoverLayer
{
	Four yields, spring, contact, string, damping, touching, face;
	explicit CoverLayer(const FoldLayer &l) : yields(Four::of(l.yields)), spring(Four::of(l.spring)), contact(Four::of(l.contact)), string(Four::of(l.string)),
		damping(Four::of(l.damping)), touching(Four::of(l.touching)), face(Four::of(l.face)) {}
};

void move(FoldSlices &f, const GlottisSlices &between, const FoldStep &s)
{
	constexpr int LAST = FoldSlices::COUNT + 1;
	double lower[FoldSlices::ROOM], upper[FoldSlices::ROOM], body[FoldSlices::ROOM]; // how far the cover stands from the body, and where the body was
	const auto hold = [LAST](double *x)
	{
		x[0] = -x[1];
		x[LAST] = -x[LAST - 1];
	};
	hold(f.lower);
	hold(f.upper);
	hold(f.body);
	for (int i = 0; i < FoldSlices::ROOM; i += 4)
	{
		const Four under = Four::load(f.body + i);
		under.store(body + i);
		(Four::load(f.lower + i) - under).store(lower + i);
		(Four::load(f.upper + i) - under).store(upper + i);
	}
	const Four none = Four::of(0.0), one = Four::of(1.0), two = Four::of(2.0), dt = Four::of(s.dt), hard = Four::of(s.hardening), hardest = Four::of(CONTACT_HARDENING), wet = Four::of(-1.0 / WET),
			   link = Four::of(s.link), pushed = Four::of(s.under), half = Four::of(0.5 * s.under), beyond = Four::of(s.above), across = Four::of(s.under - s.above);
	const CoverLayer l(s.lower), u(s.upper), b(s.body);
	const auto strung = [&two](const double *x) { return Four::load(x - 1) - two * Four::load(x) + Four::load(x + 1); };
	for (int i = 1; i <= FoldSlices::LANES; i += 4)
	{
		const Four own = Four::load(f.own + i), x = Four::load(body + i), bodySpeed = Four::load(f.bodySpeed + i), tied = link * (Four::load(lower + i) - Four::load(upper + i));
		const auto held = [&](const CoverLayer &k, const double *away, Four speed) {
			const Four a = Four::load(away + i);
			return own * k.spring * a * (one + hard * a * a) + k.damping * (speed - bodySpeed) - k.string * strung(away + i); };
		const auto force = [&](const CoverLayer &k, Four pressure, Four back, Four meet, Four speed) {
			const Four deep = smaller(meet, none);
			return pressure * k.face - back - k.contact * deep * (one + hardest * deep * deep) - k.touching * smaller(one, wet * deep) * speed; };
		const auto step = [&](double *place, double *pace, Four speed, Four pull, const CoverLayer &k) {
			const Four now = speed + dt * pull * k.yields;
			now.store(pace + i);
			(Four::load(place + i) + dt * now).store(place + i); };
		// The air speeds up through the narrowing and leaves as a jet, which keeps the pressure it had there. Each slice has its own.
		const Four low = Four::load(between.lower + i), high = Four::load(between.upper + i), narrowing = smaller(low, high) / low;
		const Four onLower = choose(low, choose(high, pushed - across * narrowing * narrowing, pushed), half), onUpper = choose(high, beyond, none);
		const Four lowSpeed = Four::load(f.lowerSpeed + i), highSpeed = Four::load(f.upperSpeed + i), lowBack = held(l, lower, lowSpeed), highBack = held(u, upper, highSpeed);
		step(f.lower, f.lowerSpeed, lowSpeed, force(l, onLower, lowBack, low, lowSpeed) - tied, l);
		step(f.upper, f.upperSpeed, highSpeed, force(u, onUpper, highBack, high, highSpeed) + tied, u);
		step(f.body, f.bodySpeed, bodySpeed, lowBack + highBack - own * b.spring * x * (one + hard * x * x) + b.string * strung(body + i) - b.damping * bodySpeed, b);
	}
	f.lowerSpeed[LAST] = f.upperSpeed[LAST] = f.bodySpeed[LAST] = 0.0;
}

// Straight from one slice to the next: two edges that cross leave an opening on one side only.
double area(const double *half)
{
	constexpr double HAIR = 1e-18; // m
	const double shares[8] = {0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 0.5}; // the first and the last stretch are half as long
	const Four none = Four::of(0.0), hair = Four::of(HAIR);
	Four sum = none;
	for (int i = 0; i < FoldSlices::LANES; i += 4)
	{
		const Four a = Four::load(half + i), b = Four::load(half + i + 1), most = larger(a, b), least = smaller(a, b), up = larger(most, none), down = larger(least, none);
		sum = sum + Four::load(shares + i) * (up + down) * ((up - down + hair) / (most - least + hair));
	}
	return 0.5 * sum.gather();
}

constexpr FoldKernels KERNELS{move, area};
