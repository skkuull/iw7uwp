#include <std_include.hpp>

#include "dvars.hpp"
#include "filesystem.hpp"

#include "game/game.hpp"
#include "game/game_dvars.hpp"
#include "loader/component_loader.hpp"

#include <utils/hook.hpp>
#include <utils/string.hpp>

namespace patches
{
	namespace
	{
		utils::hook::detour com_register_common_dvars_hook;
		utils::hook::detour com_game_mode_supports_feature_hook;
		utils::hook::detour live_get_map_index_hook;
		utils::hook::detour content_do_we_have_content_pack_hook;

		std::string get_login_username()
		{
			char username[UNLEN + 1];
			DWORD username_len = UNLEN + 1;
			if (!GetUserNameA(username, &username_len))
			{
				return "Unknown Soldier";
			}

			return std::string{ username, username_len - 1 };
		}

		void com_register_common_dvars_stub()
		{
			game::dvar_t* name_dvar;
			game::dvar_t* com_maxfps;

			name_dvar = game::Dvar_RegisterString("name", get_login_username().data(), game::DVAR_FLAG_SAVED, "Player name.");

			com_maxfps = game::Dvar_RegisterInt("com_maxfps", 0, 0, 1000, game::DVAR_FLAG_SAVED, "Cap frames per second");

			*reinterpret_cast<game::dvar_t**>(0x146515E70_g) = com_maxfps;
			dvars::disable::re_register("com_maxfps");
			dvars::disable::de_register("com_maxfps");

			return com_register_common_dvars_hook.invoke<void>();
		}

		bool com_game_mode_supports_feature_stub(game::Com_GameMode_Feature feature)
		{
			if (feature == game::FEATURE_GRAVITY)
			{
				return true;
			}
			else if (feature == game::FEATURE_TIMESCALE)
			{
				return true;
			}

			return com_game_mode_supports_feature_hook.invoke<bool>(feature);
		}

		const char* live_get_local_client_name()
		{
			return game::Dvar_FindVar("name")->current.string;
		}

		std::vector<std::string> dvar_save_variables;
		void dvar_write_single_variable(const game::dvar_t* dvar, int* user_data)
		{
			if ((dvar->flags & game::DVAR_FLAG_SAVED) != 0)
			{
				const char* val = game::Dvar_DisplayableLatchedValue(dvar);
				auto h = *user_data;

				std::string dvar_name = dvars::dvar_get_name(dvar);
				if (dvar_name.empty())
				{
					game::FS_Printf(h, "setcl %d \"%s\"\n", dvar->checksum, val);
				}
				else
				{
					dvar_save_variables.push_back(dvar_name);
				}
			}
		}

		void dvar_write_variables_stub(int handle)
		{
			dvar_save_variables.clear();

			int* user_data = &handle;
			game::Dvar_ForEach(dvar_write_single_variable, user_data);

			std::sort(dvar_save_variables.begin(), dvar_save_variables.end()); // alphabetize sort
			for (size_t i = 0; i < dvar_save_variables.size(); i++)
			{
				const auto* dvar_name = dvar_save_variables.at(i).data();
				const auto* dvar = game::Dvar_FindVar(dvar_name);
				const char* val = game::Dvar_DisplayableLatchedValue(dvar);
				game::FS_Printf(handle, "seta %s \"%s\"\n", dvar_name, val);
			}
		}

		void cg_set_client_dvar_from_server_stub(void* client_num, void* cgame_glob, const char* dvar_checksum, const char* value)
		{
			unsigned int checksum = static_cast<unsigned int>(atoi(dvar_checksum));
			auto* dvar = game::Dvar_FindMalleableVar(checksum);

			static unsigned int cg_fov_checksum = game::Dvar_GenerateChecksum("cg_fov");
			static unsigned int cg_fovScale_checksum = game::Dvar_GenerateChecksum("cg_fovScale");

			if (checksum == cg_fov_checksum ||
				checksum == cg_fovScale_checksum)
			{
				return;
			}

			// register new dvar
			if (!dvar)
			{
				game::Dvar_SetFromStringByChecksum(checksum, value, game::DvarSetSource::DVAR_SOURCE_EXTERNAL);
			}
			// only set if dvar has no flags or has external flag
			else if (dvar->flags == game::DVAR_FLAG_NONE ||
				(dvar->flags & game::DVAR_FLAG_EXTERNAL) != 0)
			{
				game::Dvar_SetFromStringFromSource(dvar, value, game::DvarSetSource::DVAR_SOURCE_EXTERNAL);
			}

			// original code
			unsigned int index = 0;
			auto result = utils::hook::invoke<__int64>(0x140B97E90_g, dvar, &index); // NetConstStrings_SV_GetNetworkDvarIndex
			if (result)
			{
				std::string index_str = std::to_string(index);
				return utils::hook::invoke<void>(0x140873F60_g, client_num, cgame_glob, index_str.data(), value);
			}
		}

		game::dvar_t* get_client_dvar(const char* name)
		{
			game::dvar_t* dvar = game::Dvar_FindVar(name);
			if (!dvar)
			{
				static game::dvar_t dummy{ 0 };
				dummy.checksum = game::Dvar_GenerateChecksum(name);
				return &dummy;
			}
			return dvar;
		}

		bool get_client_dvar_checksum(game::dvar_t* dvar, unsigned int* checksum)
		{
			*checksum = dvar->checksum;
			return true;
		}

		void init_network_dvars_stub(game::dvar_t* dvar)
		{
		}

		void disconnect()
		{
			utils::hook::invoke<void>(0x140C59240_g); // SV_MainMP_MatchEnd
		}

		utils::hook::detour com_error_hook;
		void com_error_stub(const int error, const char* msg, ...)
		{
			char buffer[2048]{};
			va_list ap;

			va_start(ap, msg);
			vsnprintf_s(buffer, _TRUNCATE, msg, ap);
			va_end(ap);

			auto return_addr = (uintptr_t)_ReturnAddress();
			//auto return_addr_wrapped = utils::string::va()

			printf("Error: %s\nCalled, 0x%llX\n", buffer, reverse_g(return_addr));

			//com_error_hook.invoke<void>(error, "%s", buffer);
		}
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			// register custom dvars
			com_register_common_dvars_hook.create(0x140BAD8A0_g, com_register_common_dvars_stub);

			// patch some features
			com_game_mode_supports_feature_hook.create(game::Com_GameMode_SupportsFeature, com_game_mode_supports_feature_stub);

			// get client name from dvar
			utils::hook::jump(0x140D972C0_g, live_get_local_client_name);

			// write better config
			utils::hook::jump(0x140BB25E0_g, dvar_write_variables_stub);

			// make setclientdvar behave like older games
			utils::hook::call(0x14086729E_g, cg_set_client_dvar_from_server_stub);
			utils::hook::call(0x140B2A68B_g, get_client_dvar_checksum); // setclientdvar
			utils::hook::call(0x140B2A9A7_g, get_client_dvar_checksum); // setclientdvars
			utils::hook::call(0x140B2A654_g, get_client_dvar); // setclientdvar
			utils::hook::call(0x140B2A96F_g, get_client_dvar); // setclientdvars
			utils::hook::set<uint8_t>(0x140B2A67C_g, 0xEB); // setclientdvar
			utils::hook::set<uint8_t>(0x140B2A998_g, 0xEB); // setclientdvars

			// don't register every replicated dvar as a network dvar
			utils::hook::jump(0x140B97B40_g, init_network_dvars_stub);

			// some [data validation] anti tamper thing that kills performance
			dvars::override::register_int("dvl", 0, 0, 0, game::DVAR_FLAG_NONE);
			dvars::override::register_int("data_validation_allow_drop", 0, 0, 0, game::DVAR_FLAG_NONE);

			// killswitches
			dvars::override::register_bool("mission_team_contracts_enabled", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_store", false, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_quartermaster", false, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_cod_points", false, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_custom_emblems", false, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_matchID", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_mp_leaderboards", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_cp_leaderboards", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_streak_variants", false, game::DVAR_FLAG_READ);
			dvars::override::register_bool("killswitch_blood_anvil", false, game::DVAR_FLAG_READ);

			// announcer packs
			dvars::override::register_bool("killswitch_announcers", false, game::DVAR_FLAG_READ);
			dvars::override::register_int("igs_announcer", 0x1F, 0, 0x7FFFFFFF, game::DVAR_FLAG_READ); // show all announcer packs
			
			// disable cod account
			dvars::override::register_bool("enable_cod_account", false, game::DVAR_FLAG_READ);

			// enable boss battles
			dvars::override::register_bool("online_zombie_boss_battle", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_zmb", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_rave", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_disco", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_town", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_final", true, game::DVAR_FLAG_READ);
			dvars::override::register_bool("online_zombie_boss_dc", true, game::DVAR_FLAG_READ);

			// uncheat protect gamepad-related dvars
			dvars::override::register_float("gpad_button_deadzone", 0.13f, 0, 1, game::DVAR_FLAG_SAVED);
			dvars::override::register_float("gpad_stick_deadzone_min", 0.2f, 0, 1, game::DVAR_FLAG_SAVED);
			dvars::override::register_float("gpad_stick_deadzone_max", 0.01f, 0, 1, game::DVAR_FLAG_SAVED);
			dvars::override::register_float("gpad_stick_pressed", 0.4f, 0, 1, game::DVAR_FLAG_SAVED);
			dvars::override::register_float("gpad_stick_pressed_hysteresis", 0.1f, 0, 1, game::DVAR_FLAG_SAVED);

			// disable host migration
			utils::hook::jump(0x140C5A610_g, disconnect);

			// precache is always allowed
			utils::hook::set(0x1406F1680_g, 0xC301B0); // NetConstStrings_IsPrecacheAllowed

			// allow localized string to create config strings post init
			utils::hook::nop(0x140608A47_g, 2);

			utils::hook::nop(0x140EF9C4A_g, 2); // don't wait for occlusion query to succeed (forever loop)
			utils::hook::nop(0x140EF9C5B_g, 2); // ^

			com_error_hook.create(game::Com_Error, com_error_stub);
		}
	};
}

REGISTER_COMPONENT(patches::component)