#include <std_include.hpp>

#include "game/game.hpp"
#include "game/game_dvars.hpp"
#include "loader/component_loader.hpp"

#include "dvars.hpp"
#include "command.hpp"
#include "console.hpp"
#include "scheduler.hpp"

#include <utils/io.hpp>
#include <utils/hook.hpp>
#include <utils/string.hpp>
#include <utils/memory.hpp>
#include <utils/properties.hpp>

namespace command
{
	namespace
	{
		utils::hook::detour client_command_mp_hook;
		utils::hook::detour client_command_sp_hook;
		utils::hook::detour parse_commandline_hook;

		std::unordered_map<std::string, std::function<void(params&)>> handlers;
		std::unordered_map<std::string, std::function<void(int, params_sv&)>> handlers_sv;
		std::unordered_map<std::string, std::string> descriptions;

		void main_handler()
		{
			params params = {};

			const auto command = utils::string::to_lower(params[0]);
			if (handlers.find(command) != handlers.end())
			{
				handlers[command](params);
			}
		}

		void client_command_mp(const int client_num)
		{
			params_sv params = {};

			const auto command = utils::string::to_lower(params[0]);
			if (handlers_sv.find(command) != handlers_sv.end())
			{
				handlers_sv[command](client_num, params);
			}

			client_command_mp_hook.invoke<void>(client_num);
		}

		void client_command_sp(const int client_num, const char* s)
		{
			game::SV_Cmd_TokenizeString(s);
			params_sv params = {};

			const auto command = utils::string::to_lower(params[0]);
			if (handlers_sv.find(command) != handlers_sv.end())
			{
				handlers_sv[command](client_num, params);
			}
			game::SV_Cmd_EndTokenizedString();

			client_command_sp_hook.invoke<void>(client_num, s);
		}

		// Windows can't pass arguments to the game when iw7uwp.exe starts it, so the launcher leaves
		// them in this file in LocalState (see src/launcher/main.cpp). Read it once, then delete it
		// so the arguments don't apply to later launches from the Start menu.
		std::string read_launcher_arguments()
		{
			std::filesystem::path file{};
			try
			{
				file = utils::properties::get_package_local_state_path(L"" PACKAGE_NAME) / "iw7uwp_launch_args.txt";
			}
			catch (const std::exception&)
			{
				return {};
			}

			std::string arguments{};
			{
				std::ifstream stream(file, std::ios::binary);
				if (!stream)
				{
					return {};
				}

				arguments.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
			}

			std::error_code ec{};
			std::filesystem::remove(file, ec);

			return arguments;
		}

		// "+set a 1 +map mp_x" -> {"set a 1", "map mp_x"}. Like the game's command line, only text after
		// a '+' (outside quotes) counts.
		std::vector<std::string> split_commands(const std::string& arguments)
		{
			std::vector<std::string> commands{};
			std::string current{};
			auto started = false;
			auto in_quotes = false;

			const auto finish = [&]
			{
				const auto start = current.find_first_not_of(" \t");
				if (started && start != std::string::npos)
				{
					commands.push_back(current.substr(start, current.find_last_not_of(" \t") - start + 1));
				}

				current.clear();
			};

			for (const auto c : arguments)
			{
				if (c == '"')
				{
					in_quotes = !in_quotes;
				}

				if ((c == '+' && !in_quotes) || c == '\n' || c == '\r')
				{
					finish();
					started = true;
					continue;
				}

				current.push_back(c);
			}

			finish();
			return commands;
		}

		std::vector<std::string> split_words(const std::string& command)
		{
			std::vector<std::string> words{};
			std::string current{};
			auto in_quotes = false;

			for (const auto c : command)
			{
				if (c == '"')
				{
					in_quotes = !in_quotes;
					continue;
				}

				if ((c == ' ' || c == '\t') && !in_quotes)
				{
					if (!current.empty())
					{
						words.push_back(std::move(current));
						current.clear();
					}

					continue;
				}

				current.push_back(c);
			}

			if (!current.empty())
			{
				words.push_back(std::move(current));
			}

			return words;
		}

		// The game never parses a command line in the UWP build (the hook in parse_commandline never
		// runs), so apply the launcher's arguments ourselves.
		void apply_launcher_arguments()
		{
			const auto arguments = read_launcher_arguments();
			const auto commands = split_commands(arguments);
			if (commands.empty())
			{
				return;
			}

			console::info("Launcher arguments: %s\n", arguments.data());

			for (const auto& command : commands)
			{
				const auto words = split_words(command);
				if (words.size() < 3)
				{
					continue;
				}

				const auto verb = utils::string::to_lower(words[0]);
				if (verb != "set" && verb != "seta")
				{
					continue;
				}

				// Dvars the game reads while it starts up need the value as soon as they exist
				const auto& name = words[1];

				std::string value = words[2];
				for (size_t i = 3; i < words.size(); ++i)
				{
					value += " " + words[i];
				}

				dvars::callback::on_register(name, [name, value]
				{
					game::Dvar_SetCommand(name.data(), value.data());
				});
			}

			// Then run every command once the game is up. That overrides what the config files set
			// during startup, and runs the other commands (map, connect, ...).
			scheduler::once([commands]
			{
				for (const auto& command : commands)
				{
					execute(command);
				}
			}, scheduler::pipeline::main);
		}

		void parse_command_line()
		{
			static auto parsed = false;
			if (parsed)
			{
				return;
			}

			static std::string comand_line_buffer = GetCommandLineA();
			auto* command_line = comand_line_buffer.data();

			auto& com_num_console_lines = *game::com_num_console_lines;
			auto* com_console_lines = game::com_console_lines.get();

			auto inq = false;
			com_console_lines[0] = command_line;
			com_num_console_lines = 0;

			while (*command_line)
			{
				if (*command_line == '"')
				{
					inq = !inq;
				}
				// look for a + separating character
				// if commandLine came from a file, we might have real line seperators
				if ((*command_line == '+' && !inq) || *command_line == '\n' || *command_line == '\r')
				{
					if (com_num_console_lines == 0x20) // MAX_CONSOLE_LINES
					{
						break;
					}
					com_console_lines[com_num_console_lines] = command_line + 1;
					com_num_console_lines++;
					*command_line = '\0';
				}
				command_line++;
			}
			parsed = true;
		}

		void parse_startup_variables()
		{
			auto& com_num_console_lines = *game::com_num_console_lines;
			auto* com_console_lines = game::com_console_lines.get();

			for (int i = 0; i < com_num_console_lines; i++)
			{
				game::Cmd_TokenizeString(com_console_lines[i]);

				// only +set dvar value
				if (game::Cmd_Argc() >= 3 && (game::Cmd_Argv(0) == "set"s || game::Cmd_Argv(0) == "seta"s))
				{
					const std::string& key = game::Cmd_Argv(1);
					const std::string& value = game::Cmd_Argv(2);

					const auto* dvar = game::Dvar_FindVar(key.data());
					if (dvar)
					{
						game::Dvar_SetCommand(key.data(), value.data());
					}
					else
					{
						dvars::callback::on_register(key, [key, value]()
						{
							game::Dvar_SetCommand(key.data(), value.data());
						});
					}
				}

				game::Cmd_EndTokenizeString();
			}
		}

		void parse_commandline()
		{
			parse_command_line();
			parse_startup_variables();

			parse_commandline_hook.invoke<void>();
		}

		game::dvar_t* dvar_command_stub()
		{
			const params args;

			if (args.size() <= 0)
			{
				return 0;
			}

			auto* dvar = game::Dvar_FindVar(args[0]);
			if (dvar == nullptr)
			{
				dvar = game::Dvar_FindMalleableVar(atoi(args[0]));
			}

			if (dvar)
			{
				if (args.size() == 1)
				{
					const std::string current = game::Dvar_ValueToString(dvar, dvar->current);
					const std::string reset = game::Dvar_ValueToString(dvar, dvar->reset);

					printf("\"%s\" is: \"%s\" default: \"%s\" checksum: %d type: %i\n",
						dvars::dvar_get_name(dvar).data(), current.data(), reset.data(), dvar->checksum, dvar->type);

					const auto dvar_info = dvars::dvar_get_description(dvar);

					if (!dvar_info.empty())
						printf("%s\n", dvar_info.data());

					printf("   %s\n", dvars::dvar_get_domain(dvar->type, dvar->domain).data());
				}
				else
				{
					char command[0x1000]{};
					game::Dvar_GetCombinedString(command, 1);
					game::Dvar_SetCommand(args[0], command);
				}

				return dvar;
			}

			return 0;
		}
	}

	params::params()
		: nesting_(game::cmd_args->nesting)
	{
	}

	int params::size() const
	{
		return game::cmd_args->argc[this->nesting_];
	}

	const char* params::get(const int index) const
	{
		if (index >= this->size())
		{
			return "";
		}

		return game::cmd_args->argv[this->nesting_][index];
	}

	std::string params::join(const int index) const
	{
		std::string result = {};

		for (auto i = index; i < this->size(); i++)
		{
			if (i > index) result.append(" ");
			result.append(this->get(i));
		}
		return result;
	}

	std::vector<std::string> params::get_all() const
	{
		std::vector<std::string> params_;
		for (auto i = 0; i < this->size(); i++)
		{
			params_.push_back(this->get(i));
		}
		return params_;
	}

	params_sv::params_sv()
		: nesting_(game::sv_cmd_args->nesting)
	{
	}

	int params_sv::size() const
	{
		return game::sv_cmd_args->argc[this->nesting_];
	}

	const char* params_sv::get(const int index) const
	{
		if (index >= this->size())
		{
			return "";
		}

		return game::sv_cmd_args->argv[this->nesting_][index];
	}

	std::string params_sv::join(const int index) const
	{
		std::string result = {};

		for (auto i = index; i < this->size(); i++)
		{
			if (i > index) result.append(" ");
			result.append(this->get(i));
		}
		return result;
	}

	std::vector<std::string> params_sv::get_all() const
	{
		std::vector<std::string> params_;
		for (auto i = 0; i < this->size(); i++)
		{
			params_.push_back(this->get(i));
		}
		return params_;
	}

	std::string get_description(const std::string& name)
	{
		const auto command = utils::string::to_lower(name);
		auto offset = descriptions.find(command);

		if (offset != descriptions.end())
		{
			return descriptions[command];
		}

		return "";
	}

	void add_raw(const char* name, void (*callback)())
	{
		game::Cmd_AddCommandInternal(name, callback, utils::memory::get_allocator()->allocate<game::cmd_function_s>());
	}

	// Client commands
	void add(const char* name, const std::function<void(const params&)>& callback, const char* description)
	{
		const auto command = utils::string::to_lower(name);

		if (handlers.find(command) == handlers.end()) add_raw(name, main_handler);

		handlers[command] = callback;

		if (description && *description) descriptions[command] = description;
	}

	void add(const char* name, const std::function<void(const params&)>& callback)
	{
		add(name, callback, "");
	}

	void add(const char* name, const std::function<void()>& callback, const char* description)
	{
		add(name, [callback](const params&)
		{
			callback();
		}, description);
	}

	void add(const char* name, const std::function<void()>& callback)
	{
		add(name, callback, "");
	}

	// Server commands
	void add_sv(const char* name, std::function<void(int, const params_sv&)> callback, const char* description)
	{
		add_raw(name, nullptr);

		const auto command = utils::string::to_lower(name);

		if (handlers_sv.find(command) == handlers_sv.end()) handlers_sv[command] = std::move(callback);

		if (description && *description) descriptions[command] = description;
	}

	void add_sv(const char* name, std::function<void(int, const params_sv&)> callback)
	{
		add_sv(name, callback, "");
	}

	void execute(std::string command, const bool sync)
	{
		command += "\n";

		if (sync)
		{
			game::Cmd_ExecuteSingleCommand(0, 0, command.data());
		}
		else
		{
			game::Cbuf_AddText(0, command.data());
		}
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			utils::hook::jump(0x140BB1930_g, dvar_command_stub, true);
			client_command_mp_hook.create(0x140B2DD40_g, &client_command_mp);
			client_command_sp_hook.create(0x14049B9B0_g, &client_command_sp);

			parse_commandline_hook.create(0x140C03CF0_g, parse_commandline); // SL_Init

			add_commands();

			apply_launcher_arguments();
		}

	private:
		static void add_commands()
		{
			add("quit", []()
			{
				*game::g_quitRequested = true;
			});

			add("crash", []()
			{
				*reinterpret_cast<int*>(1) = 0;
			});

			add("noMode", []()
			{
				game::Com_GameMode_SetDesiredGameMode(game::GAME_MODE_NONE);
			});

			add("spMode", []()
			{
				game::Com_GameMode_SetDesiredGameMode(game::GAME_MODE_SP);
			});

			add("mpMode", []()
			{
				game::Com_GameMode_SetDesiredGameMode(game::GAME_MODE_MP);
			});

			add("cpMode", []()
			{
				game::Com_GameMode_SetDesiredGameMode(game::GAME_MODE_CP);
			});

			/*add("bindlist", []()
			{
				game::Key_Bindlist_f();
			});*/

			add_sv("god", [](const int client_num, const params_sv&)
			{
				if (!game::shared::cheats_ok(client_num, true))
				{
					return;
				}

				game::g_entities[client_num].flags ^= 1;
				game::shared::client_println(client_num,
					game::g_entities[client_num].flags & 1
					? "GAME_GODMODE_ON"
					: "GAME_GODMODE_OFF");
			});

			add_sv("demigod", [](const int client_num, const params_sv&)
			{
				if (!game::shared::cheats_ok(client_num, true))
				{
					return;
				}

				game::g_entities[client_num].flags ^= 2;
				game::shared::client_println(client_num,
					game::g_entities[client_num].flags & 2
					? "GAME_DEMI_GODMODE_ON"
					: "GAME_DEMI_GODMODE_OFF");
			});

			add_sv("notarget", [](const int client_num, const params_sv&)
			{
				if (!game::shared::cheats_ok(client_num, true))
				{
					return;
				}

				game::g_entities[client_num].flags ^= 4;
				game::shared::client_println(client_num,
					game::g_entities[client_num].flags & 4
					? "GAME_NOTARGETON"
					: "GAME_NOTARGETOFF");
			});

			add_sv("noclip", [](const int client_num, const params_sv&)
			{
				if (!game::shared::cheats_ok(client_num, true))
				{
					return;
				}

				game::g_entities[client_num].client->flags ^= 1;
				game::shared::client_println(client_num,
					game::g_entities[client_num].client->flags & 1
					? "GAME_NOCLIPON"
					: "GAME_NOCLIPOFF");
			});

			add_sv("ufo", [](const int client_num, const params_sv&)
			{
				if (!game::shared::cheats_ok(client_num, true))
				{
					return;
				}

				game::g_entities[client_num].client->flags ^= 2;
				game::shared::client_println(client_num,
					game::g_entities[client_num].client->flags & 2
					? "GAME_UFOON"
					: "GAME_UFOOFF");
			});
		}
	};
}

REGISTER_COMPONENT(command::component)