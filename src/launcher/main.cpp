#include "std_include.hpp"
#include "developer_mode.hpp"
#include "package.hpp"

#include <utils/progress_ui.hpp>
#include <utils/properties.hpp>

namespace
{
	constexpr auto title = L"IW7UWP";

	// Registers the game again even if it is already registered from this folder
	constexpr auto register_flag = L"--register";

	// Windows can't pass arguments to the game when it starts it for us, so we leave them in this
	// file in the game's LocalState folder. The client reads and deletes it at startup (command.cpp).
	constexpr auto launch_arguments_file = L"iw7uwp_launch_args.txt";

	struct options
	{
		bool enable_developer_mode{};
		bool force_register{};
		std::wstring game_arguments{};
	};

	void show_error(const std::wstring& message)
	{
		MessageBoxW(nullptr, message.data(), title, MB_ICONERROR | MB_OK);
	}

	bool ask(const std::wstring& message)
	{
		return MessageBoxW(nullptr, message.data(), title, MB_ICONQUESTION | MB_YESNO) == IDYES;
	}

	std::wstring_view trim(std::wstring_view text)
	{
		while (!text.empty() && (text.front() == L' ' || text.front() == L'\t'))
		{
			text.remove_prefix(1);
		}

		while (!text.empty() && (text.back() == L' ' || text.back() == L'\t'))
		{
			text.remove_suffix(1);
		}

		return text;
	}

	// Splits off the first argument the way Windows does for a program path:
	// up to the closing quote if it starts with one, otherwise up to the next space.
	std::wstring_view take_argument(std::wstring_view& text)
	{
		text = trim(text);

		size_t end{};
		if (!text.empty() && text.front() == L'"')
		{
			end = text.find(L'"', 1);
			end = end == std::wstring_view::npos ? text.size() : end + 1;
		}
		else
		{
			end = text.find_first_of(L" \t");
			end = end == std::wstring_view::npos ? text.size() : end;
		}

		const auto argument = text.substr(0, end);
		text.remove_prefix(end);
		return argument;
	}

	// The launcher's own flags come first. Everything after them goes to the game unchanged,
	// for example: iw7uwp.exe --register +set fs_game mods/mymod
	options parse_command_line()
	{
		options result{};

		std::wstring_view rest = GetCommandLineW();
		take_argument(rest); // our own path

		while (true)
		{
			auto next = rest;
			const auto argument = take_argument(next);

			if (argument == developer_mode::enable_flag)
			{
				result.enable_developer_mode = true;
			}
			else if (argument == register_flag)
			{
				result.force_register = true;
			}
			else
			{
				break;
			}

			rest = next;
		}

		result.game_arguments = trim(rest);
		return result;
	}

	bool is_game_folder(const std::filesystem::path& folder)
	{
		std::error_code ec{};
		return std::filesystem::is_regular_file(folder / L"AppxManifest.xml", ec)
			&& std::filesystem::is_regular_file(folder / L"iw7uwp_ship.exe", ec);
	}

	std::filesystem::path find_game_folder()
	{
		// iw7uwp.exe normally sits in the game folder. When debugging from Visual Studio,
		// the working directory is the game folder instead.
		std::error_code ec{};
		for (const auto& folder : {get_own_path().parent_path(), std::filesystem::current_path(ec)})
		{
			if (!folder.empty() && is_game_folder(folder))
			{
				return folder;
			}
		}

		throw std::runtime_error("Couldn't find the game.\n\n"
			"Put iw7uwp.exe in the game folder, next to iw7uwp_ship.exe and AppxManifest.xml.");
	}

	void check_client(const std::filesystem::path& game_folder)
	{
		std::error_code ec{};
		if (std::filesystem::is_regular_file(game_folder / L"d3d11.dll", ec))
		{
			return;
		}

		if (!ask(L"d3d11.dll isn't in the game folder, so the game would start without IW7UWP.\n\nStart it anyway?"))
		{
			throw cancelled{};
		}
	}

	void ensure_developer_mode()
	{
		if (developer_mode::is_enabled())
		{
			return;
		}

		if (!ask(L"Developer Mode is off.\n\n"
			L"Windows needs it to run the game from this folder. Turn it on now? "
			L"Windows will ask for administrator permission."))
		{
			throw cancelled{};
		}

		if (!developer_mode::enable_elevated())
		{
			throw std::runtime_error("Developer Mode is still off.\n\n"
				"You can turn it on yourself in Windows Settings, on the \"For developers\" page.");
		}
	}

	bool is_same_folder(const std::filesystem::path& a, const std::filesystem::path& b)
	{
		std::error_code ec{};
		return !a.empty() && std::filesystem::equivalent(a, b, ec);
	}

	// Windows rejects the package's original signature because the folder's files were changed
	// (the manifest, d3d11.dll). IW-nosteam.bat renamed it to the same name.
	void disable_signature(const std::filesystem::path& game_folder)
	{
		const auto signature = game_folder / L"AppxSignature.p7x";

		std::error_code ec{};
		if (!std::filesystem::exists(signature, ec))
		{
			return;
		}

		auto target = game_folder / L"AppxSignature.tmp";
		if (std::filesystem::exists(target, ec))
		{
			target = game_folder / L"AppxSignature.p7x.old";
		}

		std::filesystem::rename(signature, target, ec);
		if (ec)
		{
			throw std::runtime_error("Couldn't rename AppxSignature.p7x: " + ec.message());
		}
	}

	void ensure_registered(const std::filesystem::path& game_folder, const bool force)
	{
		const auto current = package::find();
		const auto registered_here = current && is_same_folder(current->location, game_folder);

		if (registered_here && !force)
		{
			return;
		}

		if (current && !registered_here)
		{
			const auto old_location = current->location.empty()
				                          ? L"(a folder that no longer exists)"s
				                          : current->location.wstring();

			if (!current->development_mode)
			{
				throw std::runtime_error("The game is already installed as a regular app (for example from the Microsoft Store), in:\n"
					+ from_wide(old_location) + "\n\n"
					"IW7UWP needs the unpacked game registered from this folder instead. "
					"Uninstall the other copy, then start iw7uwp.exe again.");
			}

			if (!ask(L"The game is registered from another folder:\n" + old_location
				+ L"\n\nRegister this folder instead?\n" + game_folder.wstring()
				+ L"\n\nThe game's saved data and settings are kept."))
			{
				throw cancelled{};
			}

			package::unregister_keep_data(current->full_name);
		}

		disable_signature(game_folder);

		// The progress window is only a nicety, so carry on without it if it can't be created
		std::optional<utils::progress_ui> progress{};
		try
		{
			progress.emplace();
			progress->set_title("IW7UWP");
			progress->set_line(1, "Registering the game with Windows...");
			progress->set_line(2, "This can take a moment.");
			progress->show(true);
		}
		catch (const std::exception&)
		{
			progress.reset();
		}

		package::register_folder(game_folder);
	}

	// The game runs at low integrity and can only delete files labeled for it. Files the game
	// creates in LocalState get that label automatically; files we write there don't.
	void allow_game_to_delete(const std::filesystem::path& file)
	{
		PSECURITY_DESCRIPTOR descriptor{};
		if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"S:(ML;;NW;;;LW)", SDDL_REVISION_1, &descriptor, nullptr))
		{
			return;
		}

		PACL label{};
		BOOL present{};
		BOOL defaulted{};
		if (GetSecurityDescriptorSacl(descriptor, &present, &label, &defaulted) && present)
		{
			SetNamedSecurityInfoW(const_cast<wchar_t*>(file.c_str()), SE_FILE_OBJECT, LABEL_SECURITY_INFORMATION,
			                      nullptr, nullptr, nullptr, label);
		}

		LocalFree(descriptor);
	}

	void write_launch_arguments(const std::wstring& arguments)
	{
		const auto local_state = utils::properties::get_package_local_state_path(package::family_name);
		const auto file = local_state / launch_arguments_file;

		std::error_code ec{};
		if (arguments.empty())
		{
			// Don't let arguments from an earlier launch apply to this one
			std::filesystem::remove(file, ec);
			return;
		}

		if (!std::filesystem::is_directory(local_state, ec))
		{
			// Windows sets this folder up for the game. If we created it, the game couldn't use it.
			MessageBoxW(nullptr, (L"Windows hasn't created the game's data folder yet, so these arguments are ignored this time:\n\n"
				            + arguments).data(), title, MB_ICONWARNING | MB_OK);
			return;
		}

		{
			// The client appends them to GetCommandLineA, so use the same (ANSI) code page
			std::ofstream stream(file, std::ios::binary | std::ios::trunc);
			stream << from_wide(arguments, CP_ACP);

			if (!stream)
			{
				throw std::runtime_error("Couldn't write the launch arguments to:\n" + from_wide(file.wstring()));
			}
		}

		allow_game_to_delete(file);
	}
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	// We sit next to the game's DLLs, including d3d11.dll (the client). Only load DLLs from
	// System32 so none of them end up in the launcher, which may run as administrator.
	SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);

	const auto options = parse_command_line();

	// enable_elevated() started us as administrator only to turn Developer Mode on
	if (options.enable_developer_mode)
	{
		return developer_mode::enable() ? 0 : 1;
	}

	if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE)))
	{
		show_error(L"Couldn't initialize COM.");
		return 1;
	}

	try
	{
		const auto game_folder = find_game_folder();

		check_client(game_folder);
		ensure_developer_mode();
		ensure_registered(game_folder, options.force_register);
		write_launch_arguments(options.game_arguments);

		package::activate();
		return 0;
	}
	catch (const cancelled&)
	{
		return 0;
	}
	catch (const std::exception& e)
	{
		show_error(to_wide(e.what()));
		return 1;
	}
}
