#include <std_include.hpp>

#include "console.hpp"
#include "game/game.hpp"
#include "loader/component_loader.hpp"

#include <version.hpp>
#include <utils/hook.hpp>
#include <utils/thread.hpp>
#include <utils/concurrency.hpp>

#define OUTPUT_HANDLE GetStdHandle(STD_OUTPUT_HANDLE)

namespace console
{
	namespace
	{
		std::recursive_mutex print_mutex;
		utils::hook::detour printf_hook;
		template <typename... Args>
		int invoke_printf(const char* fmt, Args&&... args)
		{
			return printf_hook.invoke<int>(fmt, std::forward<Args>(args)...);
		}

		std::string format(va_list* ap, const char* message)
		{
			static thread_local char buffer[0x1000];

			const auto count = vsnprintf_s(buffer, _TRUNCATE, message, *ap);
			if (count < 0)
			{
				return {};
			}

			return { buffer, static_cast<size_t>(count) };
		}

		uint8_t get_attribute(const int type)
		{
			switch (type)
			{
			case con_type_info:
				return 7; // white
			case con_type_warning:
				return 6; // yellow
			case con_type_error:
				return 4; // red
			case con_type_debug:
				return 3; // cyan
			}

			return 7;
		}

		static bool exit = false;
		void commands()
		{
			while (!exit)
			{
				std::string cmd_input;

				printf("IW7uwp: %s > ", VERSION);
				std::getline(std::cin, cmd_input);
				printf("\n");
			
				if (cmd_input == "cls" || cmd_input == "clear")
				{
					system("cls");
				}
				else if (cmd_input == "quit")
				{
					ExitProcess(0);
				}
				else
				{
					game::Cbuf_AddText(0, utils::string::va("%s\n", cmd_input.data()));
				}
			}
		}

		int dispatch_message(const int type, const std::string& message)
		{
			std::lock_guard _0(print_mutex);

			SetConsoleTextAttribute(OUTPUT_HANDLE, get_attribute(type));
			const auto res = invoke_printf("%s", message.data());
			SetConsoleTextAttribute(OUTPUT_HANDLE, get_attribute(con_type_info));

			if (message.size() <= 0 || message[message.size() - 1] != '\n')
			{
				invoke_printf("\n");
			}

			return res;
		}

		int __cdecl printf_stub(const char* fmt, ...)
		{
			va_list ap;
			va_start(ap, fmt);
			const auto result = format(&ap, fmt);
			va_end(ap);

			return dispatch_message(con_type_info, result);
		}
	}

	void print(const int type, const char* fmt, ...)
	{
		va_list ap;
		va_start(ap, fmt);
		const auto result = format(&ap, fmt);
		va_end(ap);

		dispatch_message(type, result);
	}

	DWORD WINAPI create_console(LPVOID lp)
	{
		AllocConsole();
		AttachConsole(GetCurrentProcessId());

		SetConsoleTitleA("iw7uwp: " VERSION);

		FILE* file;
		freopen_s(&file, "CONIN$", "r", stdin);
		freopen_s(&file, "CONOUT$", "w", stdout);
		freopen_s(&file, "CONOUT$", "w", stderr);

		// Load and set icon
		auto hwnd = GetConsoleWindow();
		if (hwnd)
		{
			const auto self = utils::nt::library::get_by_address(create_console);
			const auto hIcon = LoadIconA(self, MAKEINTRESOURCE(ID_ICON));
			SendMessageA(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
			SendMessageA(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
		}

		commands();

		FreeLibraryAndExitThread(static_cast<HMODULE>(lp), 0);
	}

	class component final : public component_interface
	{
	public:
		component()
		{
			ShowWindow(GetConsoleWindow(), SW_SHOW);
		}

		void post_start() override
		{
			printf_hook.create(printf, printf_stub);
			const auto handle = CreateThread(0, 0, create_console, 0, 0, 0);
			utils::thread::set_name(handle, "Console");
		}

		void pre_destroy() override
		{
			exit = true;
		}
	};
}

REGISTER_COMPONENT(console::component)
