// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The loops of the modal engine: what they compute is what is written, and the width of the processor changes nothing, to the
	// last bit.
	class ModalKernelsTest final : public TestCase
	{
	public:
		const char *name() const override { return "ModalKernels"; }
		bool run() override;
	};
}
