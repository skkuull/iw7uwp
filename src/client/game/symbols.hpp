#pragma once

#include "loader/component_loader.hpp"

#define WEAK __declspec(selectany)

namespace game
{
	/***************************************************************
	 * Functions
	 **************************************************************/

	WEAK symbol<ScreenPlacement* ()> ScrPlace_GetViewPlacement{ 0x140A00180_g };
	WEAK symbol<void(int localClientNum, const char* text)> Cbuf_AddText{ 0x140B999B0_g };

	// R_*
	WEAK symbol<GfxFont* (const char* font, int size)> R_RegisterFont{ 0x140E8B5D0_g };
	WEAK symbol<int(const char* text, int maxChars, GfxFont* font)> R_TextWidth{ 0x140E8B6D0_g };
	WEAK symbol<int(GfxFont* font)> R_GetFontHeight{ 0x1410002C0_g };
	WEAK symbol<FontGlowStyle* (int style)> R_Font_GetLegacyFontStyle{ 0x140E8AC30_g };
	WEAK symbol<void* (const char* text, int maxChars, GfxFont* font, int fontHeight, float x,
		float y, float xScale, float yScale, float rotation, float* color,
		int cursorPos, char cursor, FontGlowStyle* glowStyle, int a14, int a15, int a16, int a17)> AddBaseDrawTextCmd{ 0x140EB37D0_g };
#define R_AddCmdDrawText(TXT, MC, F, X, Y, XS, YS, R, C, S) \
	AddBaseDrawTextCmd(TXT, MC, F, game::R_GetFontHeight(F), X, Y, XS, YS, R, C,-1, 0, game::R_Font_GetLegacyFontStyle(S), 0, 0, 0, 0)
#define R_AddCmdDrawTextWithCursor(TXT, MC, F, UNK, X, Y, XS, YS, R, C, S, CP, CC) \
	AddBaseDrawTextCmd(TXT, MC, F, game::R_GetFontHeight(F), X, Y, XS, YS, R, C, CP, CC, game::R_Font_GetLegacyFontStyle(S), 0, 0, 0, 0)
	WEAK symbol<GfxFont* (const ScreenPlacement* scrPlace, int fontEnum, float scale)> UI_GetFontHandle{ 0x140CD61B0_g };

	/***************************************************************
	 * Variables
	 **************************************************************/
}
