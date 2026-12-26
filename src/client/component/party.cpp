#include <std_include.hpp>

#include "game/game.hpp"

#include "auth.hpp"
#include "party.hpp"
#include "command.hpp"
#include "console.hpp"
#include "network.hpp"
#include "scheduler.hpp"

#include "loader/component_loader.hpp"

#include <utils/string.hpp>
#include <utils/info_string.hpp>
#include <utils/hook.hpp>
#include <utils/cryptography.hpp>
#include <utils/io.hpp>

namespace party
{
	namespace
	{
		std::string get_dvar_string(const std::string& dvar)
		{
			auto* dvar_value = game::Dvar_FindVar(dvar.data());
			if (dvar_value && dvar_value->current.string)
			{
				return dvar_value->current.string;
			}

			return {};
		}

		int get_dvar_int(const std::string& dvar)
		{
			auto* dvar_value = game::Dvar_FindVar(dvar.data());
			if (dvar_value && dvar_value->current.integer)
			{
				return dvar_value->current.integer;
			}

			return -1;
		}

		bool get_dvar_bool(const std::string& dvar)
		{
			auto* dvar_value = game::Dvar_FindVar(dvar.data());
			if (dvar_value && dvar_value->current.enabled)
			{
				return dvar_value->current.enabled;
			}

			return false;
		}
	}

	namespace
	{
		const game::dvar_t* sv_say_name = nullptr;

		connection_state server_connection_state{};

		bool preloaded_map = false;

		void xstartlobby()
		{
			// Retrieve game variables
			const int privateMatch = game::Dvar_FindVar("xblive_privatematch")->current.integer;
			const int maxPlayers = game::Dvar_FindVar("party_maxplayers")->current.integer;
			const int privateClients = game::Dvar_FindVar("ui_privateClients")->current.integer;
			const int availableSpots = maxPlayers - privateClients;

			// Get party data
			auto partyData = game::Lobby_GetPartyData();

			// Stop current party and reset settings
			utils::hook::invoke<void>(0x1409EDB00_g, partyData); // Party_StopParty
			utils::hook::invoke<void>(0x1409E7F30_g, partyData, 0, 1); // Party_Awake
			utils::hook::invoke<void>(0x1409ED420_g); // Party_ResetTweakDvars
			utils::hook::invoke<void>(0x1409E8820_g, partyData); // Voice_DisableLocalMics

			// Set lobby presence
			utils::hook::invoke<void>(0x140DEAA90_g, 0); // Live_SetLobbyPresence

			// Run playlist rule if not in a private match
			if (!privateMatch)
			{
				utils::hook::invoke<void>(0x140CD26A0_g, 0, 0); // Playlist_RunRule
			}

			// Set up lobby flags
			const int flags = utils::hook::invoke<int>(0x140E2C8E0_g, 0); // PartyHost_GetCreateFlags

			// Initialize lobby
			utils::hook::invoke<void>(0x1409F5C60_g, partyData, 0, 0, flags, privateClients, availableSpots);
		}

		void perform_game_initialization(const int max_clients, const bool private_match)
		{
			const auto ui_maxclients = game::Dvar_FindVar("ui_maxclients");
			const auto party_maxplayers = game::Dvar_FindVar("party_maxplayers");
			game::Dvar_SetInt(ui_maxclients, max_clients);
			game::Dvar_SetInt(party_maxplayers, max_clients);

			const auto xblive_privatematch = game::Dvar_FindVar("xblive_privatematch");
			game::Dvar_SetBool(xblive_privatematch, private_match);

			xstartlobby();

			command::execute("uploadstats", true);
		}

		void connect_to_party(const game::netadr_s& target, const std::string& mapname, const std::string& gametype, int sv_maxclients, const bool private_match, const int sync_retries = 0)
		{
			const auto mode = game::Com_GameMode_GetActiveGameMode();
			if (mode != game::GAME_MODE_MP && mode != game::GAME_MODE_CP)
			{
				return;
			}

			// Without Demonware the online data never finishes syncing, so only wait a few seconds
			if (game::Live_SyncOnlineDataFlags(0) != 0 && sync_retries < 5)
			{
				scheduler::once([=]()
				{
					connect_to_party(target, mapname, gametype, sv_maxclients, private_match, sync_retries + 1);
				}, scheduler::pipeline::main, 1s);
				return;
			}

			perform_game_initialization(sv_maxclients, private_match);

			game::Dvar_SetFromStringByName("ui_mapname", mapname.data(), game::DVAR_SOURCE_INTERNAL);
			game::Dvar_SetFromStringByName("ui_gametype", gametype.data(), game::DVAR_SOURCE_INTERNAL);

			// setup agent count
			utils::hook::invoke<void>(0x140C19F40_g, gametype.data());

			preloaded_map = false;

			// connect
			char session_info[0x100] = {};
			game::CL_MainMP_ConnectAndPreloadMap(0, reinterpret_cast<void*>(session_info), &target, mapname.data(), gametype.data());
		}

		void start_map_for_party(std::string map_name)
		{
			[[maybe_unused]] auto* mapname = game::Dvar_FindVar("ui_mapname");
			auto* gametype = game::Dvar_FindVar("ui_gametype");
			auto* clients = game::Dvar_FindVar("ui_maxclients");
			auto* private_clients = game::Dvar_FindVar("ui_privateClients");
			auto* hardcore = game::Dvar_FindVar("ui_hardcore");

			if (game::Com_FrontEnd_IsInFrontEnd())
			{
				// Com_FrontEndScene_ShutdownAndDisable
				game::Com_FrontEndScene_ShutdownAndDisable();
			}

			game::SV_CmdsMP_StartMapForParty(
				map_name.data(),
				gametype->current.string,
				clients->current.integer,
				private_clients->current.integer,
				hardcore->current.enabled,
				false,
				false);
		}

		void com_gamestart_beginclient_stub(const char* mapname, const char* gametype, char a3)
		{
			if (preloaded_map)
			{
				// Com_GameStart_BeginClient
				utils::hook::invoke<void>(0x1405CF0B0_g, mapname, gametype, a3);
			}
			else
			{
				// DB_LoadLevelXAssets
				utils::hook::invoke<void>(0x1403D6B90_g, mapname, 0);
			}
		}

		void com_restart_for_frontend_stub()
		{
			if (preloaded_map)
			{
				// Com_RestartForFrontend
				utils::hook::invoke<void>(0x140BAEA60_g);
			}
			else
			{
				// Com_Restart
				utils::hook::invoke<void>(0x140BAEA50_g);
			}
		}

		utils::hook::detour sv_start_map_for_party_hook;
		void sv_start_map_for_party_stub(const char* map, const char* game_type, int client_count, int agent_count, bool hardcore,
			bool map_is_preloaded, bool migrate)
		{
			preloaded_map = map_is_preloaded;
			sv_start_map_for_party_hook.invoke<void>(map, game_type, client_count, agent_count, hardcore, map_is_preloaded, migrate);
		}

		void reset_mem_stuff(game::SvServerInitSettings* init_settings)
		{
			if (init_settings->maxClientCount != *game::svs_numclients)
			{
				game::Com_Error(game::ERR_DROP, reinterpret_cast<const char*>(0x141744060_g));
			}

			if (!init_settings->serverThreadStartup)
			{
				if (!init_settings->isRestart)
				{
					// Nav_AllocNavPower
					memset(&*reinterpret_cast<__int64*>(0x14534AA60_g + 8), 0, 0x78680ui64 - 8);
				}
			}
		}

		void reset_mem_stuff_stub(utils::hook::assembler& a)
		{
			a.pushad64();

			a.mov(rcx, rbx);
			a.call_aligned(reset_mem_stuff);

			a.popad64();

			a.jmp(0x140C56902_g); // jump to source
		}

		void send_user_info()
		{
			utils::hook::invoke<void>(0x1409D13D0_g, 0); // CL_MainMP_SendUserInfoCmd
		}

		void cl_initialize_gamestate_stub(int local_client_num)
		{
			if (!game::Com_IsAnyLocalServerRunning())
			{
				send_user_info();
			}

			utils::hook::invoke<void>(0x1409D04D0_g, local_client_num);
		}

		utils::hook::detour sv_set_player_info_string_hook;
		void sv_set_player_info_string_stub(int clientNum, const char* xuidString, const char* xnaddrString, const char* natTypeString, const char* npIdString, const char* partyIpString)
		{
			uint64_t xuid64{};
			game::StringToXUID(xuidString, &xuid64);
			const auto lobby = game::SV_MainMP_GetServerLobby();
			if (game::Session_FindRegisteredUser(lobby, xuid64) == 0xFFFFFFFFui64)
			{
				const auto client = game::svs_clients[clientNum];
				const auto privateSlot = clientNum < game::SV_GameMP_GetAgentCount();
				game::Session_RegisterRemotePlayer(0, lobby, xuid64, privateSlot, clientNum, std::atoi(natTypeString), const_cast<char*>(xnaddrString), &client->remoteAddress);
			}

			console::info("Setting client %i XUID to %s\n", clientNum, xuidString);
			sv_set_player_info_string_hook.invoke<void>(clientNum, xuidString, xnaddrString, natTypeString, npIdString, partyIpString);
		}
	}

	game::GameModeType get_game_mode_from_mapname(const std::string& mapname)
	{
		if (mapname.find("mp_") == 0)
		{
			return game::GAME_MODE_MP;
		}
		else if (mapname.find("cp_") == 0)
		{
			return game::GAME_MODE_CP;
		}

		return game::GAME_MODE_SP;
	}

	void start_map(const std::string& mapname, bool dev)
	{
		if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
		{
			console::info("Starting sp map: %s\n", mapname.data());
			command::execute(utils::string::va("spmap %s", mapname.data()), false);
			return;
		}

		if (game::Live_SyncOnlineDataFlags(0) != 0)
		{
			scheduler::once([=]()
			{
				game::Com_GameMode_SetDesiredGameMode(get_game_mode_from_mapname(mapname));
				start_map(mapname, dev);
			}, scheduler::pipeline::main, 1s);
			return;
		}

		if (mapname.empty())
		{
			console::error("No map specified.\n");
			return;
		}

		if (!game::SV_MapExists(mapname.data()))
		{
			console::error("Map \"%s\" doesn't exist.\n", mapname.data());
			return;
		}

		if (!game::Com_GameMode_SupportsMap(mapname.data()))
		{
			console::error("Cannot load map \"%s\" in current game mode.\n", mapname.data());
			return;
		}

		auto* current_mapname = game::Dvar_FindVar("mapname");

		if (dev)
		{
			command::execute("seta sv_cheats 1", true);
		}

		if (current_mapname && utils::string::to_lower(current_mapname->current.string) ==
			utils::string::to_lower(mapname) && (game::SV_Loaded() && !game::Com_FrontEndScene_IsActive()))
		{
			console::info("Restarting map: %s\n", mapname.data());
			command::execute("map_restart", false);
			return;
		}

		if (!game::Lobby_GetPartyData()->party_systemActive || game::Com_FrontEnd_IsInFrontEnd())
		{
			perform_game_initialization(game::Dvar_FindVar("party_maxplayers")->current.integer, game::Dvar_FindVar("xblive_privatematch")->current.integer);	
		}

		command::execute(utils::string::va("seta ui_mapname %s", mapname.data()), true);

		auto* gametype = game::Dvar_FindVar("g_gametype");
		if (gametype && gametype->current.string && gametype->current.string != "frontend"s)
		{
			command::execute(utils::string::va("seta ui_gametype %s", gametype->current.string), true);
		}

		auto* hardcore = game::Dvar_FindVar("g_hardcore");
		if (hardcore)
		{
			command::execute(utils::string::va("seta ui_hardcore %d", hardcore->current.enabled), true);
		}

		console::info("Starting map: %s\n", mapname.data());

		start_map_for_party(mapname);
		return;
	}

	int get_client_num_by_name(const std::string& name)
	{
		for (unsigned int i = 0; !name.empty() && i < *game::svs_numclients; ++i)
		{
			if (game::g_entities[i].client)
			{
				char client_name[32] = { 0 };
				strncpy_s(client_name, game::g_entities[i].client->sess.name, sizeof(client_name));
				game::I_CleanStr(client_name);

				if (client_name == name)
				{
					return i;
				}
			}
		}
		return -1;
	}

	void reset_server_connection_state()
	{
		server_connection_state = {};
	}

	unsigned int get_client_count()
	{
		auto count = 0;
		const auto* svs_clients = *game::svs_clients;
		for (unsigned int i = 0; i < *game::svs_numclients; ++i)
		{
			if (svs_clients[i].header.state >= 1)
			{
				++count;
			}
		}

		return count;
	}

	unsigned int get_bot_count()
	{
		auto count = 0;
		const auto* svs_clients = *game::svs_clients;
		for (unsigned int i = 0; i < *game::svs_numclients; ++i)
		{
			if (svs_clients[i].header.state >= 1 &&
				game::SV_BotIsBot(i))
			{
				++count;
			}
		}

		return count;
	}

	void connect(const game::netadr_s& target)
	{
		//command::execute("luiOpenPopup AcceptingInvite", true);

		server_connection_state.host = target;
		server_connection_state.challenge = utils::cryptography::random::get_challenge();
		server_connection_state.hostDefined = true;
		network::send(target, "getInfo", server_connection_state.challenge);
	}

	void info_response_error(const std::string& error)
	{
		command::execute("luiLeaveMenu AcceptingInvite", true);

		game::shared::menu_error(error);
	}

	void clear_sv_motd()
	{
		server_connection_state.motd.clear();
	}

	connection_state* get_server_connection_state()
	{
		return &server_connection_state;
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			utils::hook::set<uint8_t>(0x140C5681D_g, 0xEB); // allow mapname to be changed while server is running

			utils::hook::nop(0x140A97D0F_g, 5); // R_SyncRenderThread inside CL_MainMp_PreloadMap ( freezes )

			utils::hook::call(0x1409CD3C4_g, com_gamestart_beginclient_stub); // blackscreen issue on connect
			utils::hook::call(0x1409D15A7_g, com_gamestart_beginclient_stub); // may not be necessary (map rotate)
			utils::hook::call(0x1409D157A_g, com_restart_for_frontend_stub); // may not be necessary (map rotate)

			sv_start_map_for_party_hook.create(0x140C4D6C0_g, sv_start_map_for_party_stub);

			utils::hook::nop(0x140C568E3_g, 12); // far jump = 12 bytes
			utils::hook::jump(0x140C568E3_g, utils::hook::assemble(reset_mem_stuff_stub), true);

			// show custom drop reason
			utils::hook::set<uint8_t>(0x1409CDFC3_g, 0xEB);

			// enable custom kick reason in GScr_KickPlayer
			utils::hook::set<uint8_t>(0x140B78B3E_g, 0xEB);

			utils::hook::call(0x1409D44C0_g, cl_initialize_gamestate_stub);
			sv_set_player_info_string_hook.create(0x140C577E0_g, sv_set_player_info_string_stub);

			command::add("get_xuid", []()
			{
				printf("XUID: %s\n", game::Live_GetPlayerXUID(0));
			}, "Get player\'s xuid (test)");

			command::add("connect", [](const command::params& argument)
			{
				if (argument.size() != 2)
				{
					return;
				}

				if (game::CL_IsGameClientActive(0))
				{
					console::info("Cannot use \"connect\" command while ingame.\n");
					return;
				}

				game::netadr_s target{};
				if (game::NET_StringToAdr(argument[1], &target))
				{
					connect(target);
				}
			});

			// The handshake below is iw7-mod's (party.cpp), so UWP and iw7-mod players can join each
			// other. Map and mod downloads aren't ported: a server running either is refused below.
			network::on("getInfo", [](const game::netadr_s& target, const std::string_view& data)
			{
				utils::info_string info{};
				info.set("challenge", std::string{data});
				info.set("gamename", "IW7");
				info.set("hostname", get_dvar_string("sv_hostname"));
				info.set("gametype", get_dvar_string("g_gametype"));
				info.set("sv_motd", get_dvar_string("sv_motd"));
				info.set("xuid", utils::string::va("%llX", auth::get_guid()));
				info.set("mapname", get_dvar_string("mapname"));
				info.set("isPrivate", get_dvar_string("g_password").empty() ? "0" : "1");
				info.set("clients", utils::string::va("%i", get_client_count()));
				info.set("bots", utils::string::va("%i", get_bot_count()));
				info.set("sv_maxclients", utils::string::va("%i", *game::svs_numclients));
				info.set("protocol", utils::string::va("%i", PROTOCOL));
				info.set("playmode", utils::string::va("%i", game::Com_GameMode_GetActiveGameMode()));
				info.set("sv_running", utils::string::va("%i", get_dvar_bool("sv_running") && !game::Com_FrontEndScene_IsActive()));
				info.set("dedicated", utils::string::va("%i", get_dvar_bool("dedicated")));
				info.set("privatematch", utils::string::va("%i", get_dvar_bool("xblive_privatematch")));
				info.set("fs_game", get_dvar_string("fs_game"));

				network::send(target, "infoResponse", info.build(), '\n');
			});

			network::on("infoResponse", [](const game::netadr_s& target, const std::string_view& data)
			{
				const utils::info_string info{data};

				if (!server_connection_state.hostDefined || server_connection_state.host != target)
				{
					return;
				}

				if (std::atoi(info.get("protocol").data()) != PROTOCOL)
				{
					info_response_error("Connection failed: Invalid protocol.");
					return;
				}

				if (info.get("challenge") != server_connection_state.challenge)
				{
					info_response_error("Connection failed: Invalid challenge.");
					return;
				}

				if (info.get("gamename") != "IW7"s)
				{
					info_response_error("Connection failed: Invalid gamename.");
					return;
				}

				const auto playmode = info.get("playmode");
				if (game::GameModeType(std::atoi(playmode.data())) != game::Com_GameMode_GetActiveGameMode())
				{
					info_response_error("Connection failed: Invalid playmode.");
					return;
				}

				if (!std::atoi(info.get("sv_running").data()))
				{
					info_response_error("Connection failed: Server not running.");
					return;
				}

				const auto mapname = info.get("mapname");
				if (mapname.empty())
				{
					info_response_error("Connection failed: Invalid map.");
					return;
				}

				const auto gametype = info.get("gametype");
				if (gametype.empty())
				{
					info_response_error("Connection failed: Invalid gametype.");
					return;
				}

				const auto sv_maxclients = std::atoi(info.get("sv_maxclients").data());
				if (!sv_maxclients)
				{
					info_response_error("Connection failed: Invalid sv_maxclients.");
					return;
				}

				if (!info.get("fs_game").empty())
				{
					info_response_error("Connection failed: The server runs a mod, which IW7UWP can't download yet.");
					return;
				}

				if (!game::SV_MapExists(mapname.data()))
				{
					info_response_error(utils::string::va("Connection failed: You don't have the map %s.", mapname.data()));
					return;
				}

				server_connection_state.motd = info.get("sv_motd");
				server_connection_state.max_clients = sv_maxclients;
				server_connection_state.hostname = info.get("hostname");

				const auto privatematch = std::atoi(info.get("privatematch").data()) != 0;
				connect_to_party(target, mapname, gametype, sv_maxclients, privatematch);
			});

			command::add("map", [](const command::params& args)
			{
				if (args.size() != 2)
				{
					return;
				}

				if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
				{
					command::execute(utils::string::va("spmap %s", args.get(1)));
					return;
				}

				start_map(args.get(1), false);
			});

			command::add("devmap", [](const command::params& args)
			{
				if (args.size() != 2)
				{
					return;
				}

				if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
				{
					command::execute(utils::string::va("spmap %s", args.get(1)));
					return;
				}

				start_map(args.get(1), true);
			});
			

			command::add("map_restart", []()
			{
				if (!game::SV_Loaded() || game::Com_FrontEnd_IsInFrontEnd())
				{
					return;
				}

				if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
				{
					game::Cbuf_AddCall(0, game::SV_CmdsSP_MapRestart_f);
					return;
				}

				game::SV_CmdsMP_RequestMapRestart(1, 0);
			});

			command::add("fast_restart", []()
			{
				if (!game::SV_Loaded() || game::Com_FrontEnd_IsInFrontEnd())
				{
					return;
				}

				if (game::Com_GameMode_GetActiveGameMode() == game::GAME_MODE_SP)
				{
					game::Cbuf_AddCall(0, game::SV_CmdsSP_FastRestart_f);
					return;
				}

				game::SV_CmdsMP_RequestMapRestart(0, 0);
			});

			command::add("kickClient", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					console::info("usage: kickClient <num>, <reason>(optional)\n");
					return;
				}

				if (!game::SV_Loaded() || game::Com_FrontEnd_IsInFrontEnd())
				{
					return;
				}

				std::string reason;
				if (params.size() > 2)
				{
					reason = params.join(2);
				}
				if (reason.empty())
				{
					reason = "EXE_PLAYERKICKED";
				}

				const auto client_num = atoi(params.get(1));
				if (client_num < 0 || static_cast<unsigned int>(client_num) >= *game::svs_numclients)
				{
					return;
				}

				scheduler::once([client_num, reason]()
				{
					game::SV_CmdsMP_KickClientNum(client_num, reason.data(), false);
				}, scheduler::pipeline::server);
			});

			command::add("kick", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					console::info("usage: kick <name>, <reason>(optional)\n");
					return;
				}

				if (!game::SV_Loaded() || game::Com_FrontEnd_IsInFrontEnd())
				{
					return;
				}

				std::string reason;
				if (params.size() > 2)
				{
					reason = params.join(2);
				}
				if (reason.empty())
				{
					reason = "EXE_PLAYERKICKED";
				}

				const std::string name = params.get(1);
				if (name == "all"s)
				{
					for (auto i = 0u; i < *game::svs_numclients; ++i)
					{
						scheduler::once([i, reason]()
						{
							game::SV_CmdsMP_KickClientNum(i, reason.data(), false);
						}, scheduler::pipeline::server);
					}
					return;
				}

				const auto client_num = get_client_num_by_name(name);
				if (client_num < 0 || static_cast<unsigned int>(client_num) >= *game::svs_numclients)
				{
					return;
				}

				scheduler::once([client_num, reason]()
				{
					game::SV_CmdsMP_KickClientNum(client_num, reason.data(), false);
				}, scheduler::pipeline::server);
			});

			scheduler::once([]()
			{
				sv_say_name = game::Dvar_RegisterString("sv_sayName", "console", game::DvarFlags::DVAR_FLAG_NONE, "Custom name for RCON console");
			}, scheduler::pipeline::main);

			command::add("tell", [](const command::params& params)
			{
				if (params.size() < 3)
				{
					return;
				}

				const auto client_num = atoi(params.get(1));
				const auto message = params.join(2);
				const auto* const name = sv_say_name->current.string;

				game::SV_GameSendServerCommand(client_num, game::SV_CMD_CAN_IGNORE, utils::string::va("%c \"%s: %s\"", 84, name, message.data()));
				console::info("%s -> %i: %s\n", name, client_num, message.data());
			});

			command::add("tellraw", [](const command::params& params)
			{
				if (params.size() < 3)
				{
					return;
				}

				const auto client_num = atoi(params.get(1));
				const auto message = params.join(2);

				game::SV_GameSendServerCommand(client_num, game::SV_CMD_CAN_IGNORE, utils::string::va("%c \"%s\"", 84, message.data()));
				console::info("%i: %s\n", client_num, message.data());
			});

			command::add("say", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					return;
				}

				const auto message = params.join(1);
				const auto* const name = sv_say_name->current.string;

				game::SV_GameSendServerCommand(-1, game::SV_CMD_CAN_IGNORE, utils::string::va("%c \"%s: %s\"", 84, name, message.data()));
				console::info("%s: %s\n", name, message.data());
			});

			command::add("sayraw", [](const command::params& params)
			{
				if (params.size() < 2)
				{
					return;
				}

				const auto message = params.join(1);

				game::SV_GameSendServerCommand(-1, game::SV_CMD_CAN_IGNORE, utils::string::va("%c \"%s\"", 84, message.data()));
				console::info("%s\n", message.data());
			});
		}
	};
}

REGISTER_COMPONENT(party::component)