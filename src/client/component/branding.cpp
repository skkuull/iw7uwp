#include <std_include.hpp>

#include "localized_strings.hpp"
#include "scheduler.hpp"

#include "game/game.hpp"
#include "game/game_dvars.hpp"
#include "loader/component_loader.hpp"

#include <version.hpp>
#include "version.hpp"
#include <utils/hook.hpp>
#include <utils/string.hpp>

namespace branding
{
	char version_buffer[0x100]{};
	static float color[4] = { 0.996f, 0.996f, 0.0f, 1.0f };

	namespace
	{
		utils::hook::detour ui_get_formatted_build_number_hook;
		const char* ui_get_formatted_build_number_stub()
		{
			const auto build_num = ui_get_formatted_build_number_hook.invoke<const char*>();
			return utils::string::va("%s (%s)", VERSION, build_num);
		}

		void draw_branding()
		{
			if (dvars::branding && dvars::branding->current.enabled)
			{
				constexpr auto x = 10.f;
				constexpr auto y = 5.f;

				const auto font = game::R_RegisterFont("fonts/fira_mono_regular.ttf", 18);
				if (!font) return;

				game::R_AddCmdDrawText("iw7uwp: " VERSION, std::numeric_limits<int>::max(), font, static_cast<float>(x), y + static_cast<float>(font->pixelHeight), 1.f, 1.f, 0.0f, color, 0);
			}
		}

		void draw_dev_branding()
		{
			if (dvars::branding_dev && dvars::branding_dev->current.enabled)
			{
				const auto* placement = game::ScrPlace_GetViewPlacement();

				const auto font = game::UI_GetFontHandle(placement, game::FONT_TYPE_HUD_SMALL_FONT, 1.f);
				if (!font) return;

				static const auto offset_from_corner = 75.0f;

				const auto x = (placement->realViewportSize[0] - offset_from_corner) - (game::R_TextWidth(version_buffer, std::numeric_limits<int>::max(), font));
				const auto y = (placement->realViewportSize[1] - offset_from_corner) + 5.0f;

				game::R_AddCmdDrawText(version_buffer, std::numeric_limits<int>::max(), font, static_cast<float>(x), y + static_cast<float>(font->pixelHeight), 1.0f, 1.0f, 0.0f, color, game::FONT_STYLE_SHADOW);
			}
		}
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			localized_strings::override("LUA_MENU_LEGAL_COPYRIGHT", "IW7UWP by skkuull");

			localized_strings::override("MENU_SP_CAMPAIGN", "IW7UWP: CAMPAIGN");
			localized_strings::override("LUA_MENU_MULTIPLAYER_CAPS", "IW7UWP: MULTIPLAYER");
			localized_strings::override("LUA_MENU_ALIENS_CAPS", "IW7UWP: ZOMBIES");

			scheduler::once([]()
			{
				dvars::branding = game::Dvar_RegisterBool("branding", true, game::DvarFlags::DVAR_FLAG_SAVED, "Show branding");
				dvars::branding_dev = game::Dvar_RegisterBool("branding_dev", true, game::DvarFlags::DVAR_FLAG_SAVED, "Show Developer branding");
			}, scheduler::pipeline::renderer);

			sprintf_s(version_buffer, sizeof(version_buffer), "%s %s built by %s on %s at %s %s", BUILD_NAME, VERSION, GIT_USERNAME, __DATE__, __TIME__, TARGET_ARCHITECTURE);
			scheduler::loop(draw_branding, scheduler::renderer);
			scheduler::loop(draw_dev_branding, scheduler::renderer);

			ui_get_formatted_build_number_hook.create(0x140CD60E0_g, ui_get_formatted_build_number_stub);
		}
	};
}

REGISTER_COMPONENT(branding::component)
