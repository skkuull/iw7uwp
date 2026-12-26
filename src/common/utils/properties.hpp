#pragma once

namespace utils::properties
{
	std::filesystem::path get_appdata_path();

	// %LOCALAPPDATA%\Packages\<family_name>\LocalState. Gives the same folder from a normal
	// program (the launcher) and from inside the game's app container (the client).
	std::filesystem::path get_package_local_state_path(const std::wstring& family_name);
}
