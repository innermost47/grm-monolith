// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drums/SnareBed.h"
#include <algorithm>
#include "core/bodies/MaterialLibrary.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "models/bodies/ContactPoints.hpp"

namespace instrument
{
	SnareBed::SnareBed()
	{
		head.enableContactPoints(true);
		head.enablePressureDrive(true);
	}

	// A Mylar head at its own pitch, listened to halfway out, every mode decaying at the same rate.
	BodyModuleParams SnareBed::headParams(double tension)
	{
		BodyModuleParams p;
		p.geom = GEOM_MEMBRANE;
		p.material = MATERIAL_MYLAR;
		const MaterialProperties &mylar = MaterialLibrary::get(MATERIAL_MYLAR);
		p.density = mylar.density;
		p.young = mylar.young;
		p.poisson = mylar.poisson;
		p.keytrack = false;
		p.size = SNARE_HEAD_DIAMETER;
		p.thickness = SNARE_HEAD_THICKNESS;
		p.tension = tension;
		p.shape = SNARE_HEAD_SHAPE;
		p.pickup = SNARE_HEAD_LISTEN_POINT;
		// sigma = pi f loss (f / f1)^-1 = pi f1 loss for every mode
		const double fundamental = TopologyRegistry::forGeometry(GEOM_MEMBRANE)->fundamental(p);
		p.loss = SNARE_HEAD_DECAY / (PI * fundamental);
		p.tilt = SNARE_HEAD_LOSS_TILT;
		p.physicalF0 = fundamental;
		return p;
	}

	void SnareBed::configure(const SnareParams &settings, double rate)
	{
		const double tension = std::clamp(settings.headTension, SNARE_HEAD_TENSION_MIN, SNARE_HEAD_TENSION_MAX);
		if (tension != headTension || rate != sampleRate)
		{
			head.setup(headParams(tension), 0.0, rate, headTension > 0.0);
			headTension = tension;
			sampleRate = rate;
			presenceStep = 1.0 / (SNARE_UNIT_FADE_SECONDS * rate);
		}
		wires.configure(settings.strainer, settings.strands, rate);
		airStiffness = std::clamp(settings.coupling, 0.0, 1.0) * SNARE_SHELL_AIR_STIFFNESS;
		level = std::clamp(settings.level, 0.0, 1.0);

		const double target = settings.strainer > 0.0 ? 1.0 : 0.0;
		if (target > 0.0 && !isActive())
			reset(); // switched on: from a still head
		targetPresence = target;
	}

	void SnareBed::reset()
	{
		if (headTension > 0.0)
			head.setup(headParams(headTension), 0.0, sampleRate, false);
		wires.reset();
		presence = 0.0;
		targetPresence = 0.0;
	}

	double SnareBed::tick(double bodyVolume, double dt)
	{
		if (!isActive())
			return 0.0;
		presence = std::clamp(presence + std::clamp(targetPresence - presence, -presenceStep, presenceStep), 0.0, 1.0);

		double contactForces[SNARE_CONTACT_POINTS];
		double airForce = 0.0;
		// the air spring rho c^2 A_head^2 / V between the head and a piston of the head's area sweeping bodyVolume
		wires.tick(head.contactPoints(0.0, dt), bodyVolume / SNARE_HEAD_AREA, airStiffness, contactForces, airForce);
		return head.tick(airForce, 0.0, dt, contactForces) * level * presence;
	}
}
