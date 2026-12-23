// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The loops of ModalKernels.h, written once over `Four`, four doubles side by side: included by one file for each kind of
// processor, inside its own anonymous namespace.

double dot(int count, const double *a, const double *b)
{
	Four sum = Four::of(0.0);
	int k = 0;
	for (; k + 4 <= count; k += 4)
		sum = sum + Four::load(a + k) * Four::load(b + k);
	double total = sum.gather();
	for (; k < count; ++k)
		total += a[k] * b[k];
	return total;
}

void dots(int rows, int stride, int count, const double *row, const double *x, double *out)
{
	int r = 0;
	for (; r + 4 <= rows; r += 4)
	{
		const double *r0 = row + r * stride, *r1 = r0 + stride, *r2 = r1 + stride, *r3 = r2 + stride;
		Four s0 = Four::of(0.0), s1 = s0, s2 = s0, s3 = s0;
		int k = 0;
		for (; k + 4 <= count; k += 4)
		{
			const Four at = Four::load(x + k);
			s0 = s0 + Four::load(r0 + k) * at;
			s1 = s1 + Four::load(r1 + k) * at;
			s2 = s2 + Four::load(r2 + k) * at;
			s3 = s3 + Four::load(r3 + k) * at;
		}
		out[r] = s0.gather();
		out[r + 1] = s1.gather();
		out[r + 2] = s2.gather();
		out[r + 3] = s3.gather();
		for (; k < count; ++k)
		{
			out[r] += r0[k] * x[k];
			out[r + 1] += r1[k] * x[k];
			out[r + 2] += r2[k] * x[k];
			out[r + 3] += r3[k] * x[k];
		}
	}
	for (; r < rows; ++r)
		out[r] = dot(count, row + r * stride, x);
}

double push(int count, const double *row, double amount, double *x, const double *heard)
{
	const Four by = Four::of(amount);
	Four sum = Four::of(0.0);
	int k = 0;
	for (; k + 4 <= count; k += 4)
	{
		const Four change = Four::load(row + k) * by;
		(Four::load(x + k) + change).store(x + k);
		sum = sum + Four::load(heard + k) * change;
	}
	double total = sum.gather();
	for (; k < count; ++k)
	{
		const double change = row[k] * amount;
		x[k] += change;
		total += heard[k] * change;
	}
	return total;
}

void shift(int count, const double *row, double amount, double *x, double *y)
{
	const Four by = Four::of(amount);
	int k = 0;
	for (; k + 4 <= count; k += 4)
	{
		const Four change = Four::load(row + k) * by;
		(Four::load(x + k) - change).store(x + k);
		(Four::load(y + k) - change).store(y + k);
	}
	for (; k < count; ++k)
	{
		const double change = row[k] * amount;
		x[k] -= change;
		y[k] -= change;
	}
}

double step(const ModalStep &s)
{
	const Four force = Four::of(s.force), coupling = Four::of(s.coupling), smoothing = Four::of(s.smoothing);
	Four sum = Four::of(0.0);
	int k = 0;
	for (; k + 4 <= s.count; k += 4)
	{
		const Four radius = Four::load(s.radius + k), now = Four::load(s.q + k), was = Four::load(s.heard + k);
		Four drive = Four::load(s.at + k) * force + was * coupling;
		if (s.extra != nullptr)
			drive = drive + Four::load(s.extra + k);
		const Four next = radius * (Four::load(s.a1 + k) * now - radius * Four::load(s.a2 + k) * Four::load(s.before + k)) + Four::load(s.b + k) * drive;
		const Four heard = was + smoothing * (Four::load(s.aim + k) - was);
		now.store(s.before + k);
		next.store(s.q + k);
		heard.store(s.heard + k);
		sum = sum + heard * (next - now);
	}
	double total = sum.gather();
	for (; k < s.count; ++k)
	{
		const double radius = s.radius[k], now = s.q[k];
		const double drive = s.at[k] * s.force + s.heard[k] * s.coupling + (s.extra != nullptr ? s.extra[k] : 0.0);
		const double next = radius * (s.a1[k] * now - radius * s.a2[k] * s.before[k]) + s.b[k] * drive;
		s.heard[k] += s.smoothing * (s.aim[k] - s.heard[k]);
		s.before[k] = now;
		s.q[k] = next;
		total += s.heard[k] * (next - now);
	}
	return total;
}

ModalPoint look(const ModalLook &l)
{
	const Four coupling = Four::of(l.coupling);
	Four moved = Four::of(0.0), yields = moved, displacement = moved, came = moved;
	int k = 0;
	for (; k + 4 <= l.count; k += 4)
	{
		const Four radius = Four::load(l.radius + k), now = Four::load(l.q + k), at = Four::load(l.at + k), b = Four::load(l.b + k);
		const Four turn = radius * Four::load(l.a1 + k), loss = radius * radius * Four::load(l.a2 + k);
		const Four pushed = b * Four::load(l.heard + k) * coupling;
		Four before = now, next = turn * now - loss * Four::load(l.before + k) + pushed, givenBefore = Four::of(0.0), given = b;
		for (int s = 1; s < l.steps; ++s)
		{
			const Four then = turn * next - loss * before + pushed, more = turn * given - loss * givenBefore + b;
			before = next;
			next = then;
			givenBefore = given;
			given = more;
		}
		moved = moved + at * (next - now);
		yields = yields + at * at * given;
		displacement = displacement + at * now;
		came = came + at * (now - Four::load(l.before + k));
	}
	ModalPoint point{moved.gather(), yields.gather(), displacement.gather(), came.gather()};
	for (; k < l.count; ++k)
	{
		const double turn = l.radius[k] * l.a1[k], loss = l.radius[k] * l.radius[k] * l.a2[k], pushed = l.b[k] * l.heard[k] * l.coupling;
		double before = l.q[k], next = turn * before - loss * l.before[k] + pushed, givenBefore = 0.0, given = l.b[k];
		for (int s = 1; s < l.steps; ++s)
		{
			const double then = turn * next - loss * before + pushed, more = turn * given - loss * givenBefore + l.b[k];
			before = next;
			next = then;
			givenBefore = given;
			given = more;
		}
		point.moved += l.at[k] * (next - l.q[k]);
		point.yields += l.at[k] * l.at[k] * given;
		point.displacement += l.at[k] * l.q[k];
		point.came += l.at[k] * (l.q[k] - l.before[k]);
	}
	return point;
}

double turn(const ModalTurn &t, double &heard)
{
	Four pull = Four::of(0.0), sound = pull;
	int k = 0;
	for (; k + 4 <= t.count; k += 4)
	{
		const Four x = Four::load(t.x + k), v = Four::load(t.v + k), cosine = Four::load(t.cosine + k), sine = Four::load(t.sine + k);
		const Four there = cosine * x + sine * v, speed = cosine * v - sine * x;
		there.store(t.x + k);
		speed.store(t.v + k);
		pull = pull + Four::load(t.port + k) * there;
		sound = sound + Four::load(t.heard + k) * speed;
	}
	double total = pull.gather();
	heard += sound.gather();
	for (; k < t.count; ++k)
	{
		const double x = t.x[k], v = t.v[k];
		t.x[k] = t.cosine[k] * x + t.sine[k] * v;
		t.v[k] = t.cosine[k] * v - t.sine[k] * x;
		total += t.port[k] * t.x[k];
		heard += t.heard[k] * t.v[k];
	}
	return total;
}

void biquads(int count, const double *c, int stride, const double *x, const double *x1, const double *x2, const double *y1, const double *y2, double *y)
{
	for (int k = 0; k < count; k += 4)
		(Four::load(c + k) * Four::load(x + k) + Four::load(c + stride + k) * Four::load(x1 + k) + Four::load(c + 2 * stride + k) * Four::load(x2 + k)
		 - Four::load(c + 3 * stride + k) * Four::load(y1 + k) - Four::load(c + 4 * stride + k) * Four::load(y2 + k)).store(y + k);
}

constexpr ModalKernels KERNELS{dot, dots, push, shift, step, look, turn, biquads};
