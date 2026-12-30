// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#if defined(_WIN32)
#include <windows.h>
#include <string>

// A menu or a bubble closes as soon as another application comes to the front: what somebody does at the computer while a test runs
// would change what it finds. Each program has a desktop of its own, where nobody comes before it and nothing of it is seen.
namespace
{
	// Before main: a thread that has a window cannot change its desktop.
	const bool moved = []
	{
		const auto name = L"GrmTests" + std::to_wstring(GetCurrentProcessId());
		const auto desktop = CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
		return desktop != nullptr && SetThreadDesktop(desktop) != 0; // closed with the program
	}();
}
#endif
