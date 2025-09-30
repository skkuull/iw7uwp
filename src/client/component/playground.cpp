#include <std_include.hpp>

#include "command.hpp"
#include "scheduler.hpp"

#include "game/game.hpp"
#include "game/game_dvars.hpp"
#include "loader/component_loader.hpp"

#include <utils/hook.hpp>
#include <utils/string.hpp>
#include <utils/concurrency.hpp>

namespace playground
{
	namespace
	{

	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{

			scheduler::once([]()
			{
				game::Dvar_RegisterBool("sv_cheats", false, game::DvarFlags::DVAR_FLAG_REPLICATED, "Allow cheat commands and dvars on this server");
			}, scheduler::pipeline::main);
		}
	};
}

REGISTER_COMPONENT(playground::component)