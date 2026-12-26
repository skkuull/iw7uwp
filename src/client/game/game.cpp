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

	bool CL_IsGameClientActive(const int localClientNum)
	{
		if (game::clientUIActives[localClientNum].frontEndSceneState[0])
		{
			return false;
		}
		return game::clientUIActives[localClientNum].cgameInitialized;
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

	void SV_CmdsMP_RequestMapRestart(bool loadScripts, bool migrate)
	{
		if (!Com_IsAnyLocalServerStarting())
		{
			SND_StopSounds(2);
			SND_SetMusicState("\0");
			*sv_map_restart = 1;
			*sv_loadScripts = loadScripts;
			*sv_migrate = migrate;
			Cbuf_AddCall(0, SV_CmdsMP_CheckLoadGame);
		}
	}

}
