#pragma once

namespace developer_mode
{
	// The launcher restarts itself as administrator with this flag to turn Developer Mode on.
	constexpr auto enable_flag = L"--enable-developer-mode";

	bool is_enabled();

	// Needs administrator rights.
	bool enable();

	// Asks for administrator rights (UAC), turns Developer Mode on and waits.
	// Returns whether Developer Mode is on afterwards.
	bool enable_elevated();
}
