#include <std_include.hpp>

#include "loader/component_loader.hpp"
#include "game.hpp"

#include <utils/hook.hpp>
#include <utils/string.hpp>
#include "component/console.hpp"

namespace game
{
	namespace shared
	{
		void client_println(int client_num, const std::string& text)
		{
			game::SV_GameSendServerCommand(client_num, game::SV_CMD_RELIABLE, utils::string::va("f \"%s\"", text.data()));
		}

		bool cheats_ok(int client_num, bool print)
		{
			if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
			{
				return true;
			}

			const auto sv_cheats = game::Dvar_FindVar("sv_cheats");
			if (!sv_cheats || !sv_cheats->current.enabled)
			{
				if (print)
					client_println(client_num, "GAME_CHEATSNOTENABLED");
				return false;
			}

			return true;
		}

		void menu_error(const std::string& error)
		{
			console::error("%s\n", error.data());
			game::Com_SetLocalizedErrorMessage(error.data(), "MENU_NOTICE");
		}
	}

	int Cmd_Argc()
	{
		return cmd_args->argc[cmd_args->nesting];
	}

	const char* Cmd_Argv(const int index)
	{
		return cmd_args->argv[cmd_args->nesting][index];
	}

	int SV_Cmd_Argc()
	{
		return sv_cmd_args->argc[sv_cmd_args->nesting];
	}

	const char* SV_Cmd_Argv(const int index)
	{
		return sv_cmd_args->argv[sv_cmd_args->nesting][index];
	}
}
