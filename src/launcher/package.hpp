#pragma once

namespace package
{
	// From the game's AppxManifest.xml. The client uses the same family name (PACKAGE_NAME).
	constexpr auto name = L"38985CA0.PCCallofDutyInfiniteWarfare";
	constexpr auto publisher = L"CN=07A9AC0F-5502-4D92-BA69-01D5D39D1E92";
	constexpr auto family_name = L"38985CA0.PCCallofDutyInfiniteWarfare_5bkah9njm3e9g";
	constexpr auto app_user_model_id = L"38985CA0.PCCallofDutyInfiniteWarfare_5bkah9njm3e9g!App";

	struct registration
	{
		std::wstring full_name;
		std::filesystem::path location; // empty if Windows can't find the folder any more
		bool development_mode{};
	};

	// The game's registration for the current user, if there is one.
	std::optional<registration> find();

	// Registers the unpacked game in this folder, like Add-AppxPackage -Register.
	void register_folder(const std::filesystem::path& folder);

	// Removes a development-mode registration but keeps the game's app data (LocalState and so on).
	void unregister_keep_data(const std::wstring& full_name);

	// Starts the game the same way the Start menu does. Returns its process id.
	DWORD activate();
}
