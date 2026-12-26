#include "io.hpp"
#include "finally.hpp"
#include "properties.hpp"
#include <ShlObj.h>

namespace utils::properties
{
	namespace
	{
		std::filesystem::path get_local_appdata_path()
		{
			PWSTR path;
			if (!SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path)))
			{
				throw std::runtime_error("Failed to read APPDATA path!");
			}

			auto _ = utils::finally([&path]
			{
				CoTaskMemFree(path);
			});

			return std::filesystem::path(path);
		}
	}

	std::filesystem::path get_appdata_path()
	{
		static auto appdata = get_local_appdata_path() / "iw8s";
		return appdata;
	}

	std::filesystem::path get_package_local_state_path(const std::wstring& family_name)
	{
		const auto local_appdata = get_local_appdata_path();

		// Inside the app container, Windows reports the package's own AC folder as LocalAppData:
		// %LOCALAPPDATA%\Packages\<family_name>\AC
		if (_wcsicmp(local_appdata.filename().c_str(), L"AC") == 0
			&& _wcsicmp(local_appdata.parent_path().filename().c_str(), family_name.c_str()) == 0)
		{
			return local_appdata.parent_path() / L"LocalState";
		}

		return local_appdata / L"Packages" / family_name / L"LocalState";
	}
}
