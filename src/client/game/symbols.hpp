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

	// DVAR_*
	WEAK symbol<dvar_t* (const char* name, bool value,
		unsigned int flags, const char* description)> Dvar_RegisterBool{ 0x140CF4530_g };
	WEAK symbol<dvar_t* (const char* name, int value, int min, int max,
		unsigned int flags, const char* description)> Dvar_RegisterInt{ 0x140CF4AD0_g };
	WEAK symbol<dvar_t* (const char* name, float value, float min,
		float max, unsigned int flags, const char* description)> Dvar_RegisterFloat{ 0x140CF4A40_g };
	WEAK symbol<dvar_t* (const char* name, const char* value,
		unsigned int flags, const char* description)> Dvar_RegisterString{ 0x140CF4E80_g };
	WEAK symbol<dvar_t* (const char* name, float x, float y,
		float min, float max, unsigned int flags, const char* description)> Dvar_RegisterVec2{ 0x140CF5040_g };
	WEAK symbol<dvar_t* (const char* name, float x, float y, float z,
		float min, float max, unsigned int flags, const char* description)> Dvar_RegisterVec3{ 0x140CF50D0_g };
	WEAK symbol<dvar_t* (const char* name, float x, float y, float z,
		float w, float min, float max, unsigned int flags, const char* description)> Dvar_RegisterVec4{ 0x140CF5200_g };
	WEAK symbol<dvar_t* (const char* dvarName, const char* const* valueList,
		int defaultIndex, unsigned int flags, const char* description)> Dvar_RegisterEnum{ 0x140CF48D0_g };

	WEAK symbol<dvar_t* (unsigned int checksum, const char* string, DvarSetSource source)> Dvar_SetFromStringByChecksum{ 0x140CF5EA0_g };
	WEAK symbol<dvar_t* (const char* name, const char* string, DvarSetSource source)> Dvar_SetFromStringByName{ 0x140CF6150_g };
	WEAK symbol<void(dvar_t* dvar, const char* string, DvarSetSource source)> Dvar_SetFromStringFromSource{ 0x140CF6290_g };

	WEAK symbol<void(const char* name, const char* string)> Dvar_SetCommand{ 0x140CF5CC0_g };
	WEAK symbol<dvar_t* (const char* name)> Dvar_FindVar{ 0x140CF36B0_g };
	WEAK symbol<void(void* callback, void* userData)> Dvar_ForEach{ 0x140CF36D0_g };
	WEAK symbol<dvar_t* (unsigned int checksum)> Dvar_FindMalleableVar{ 0x140CF3610_g };
	WEAK symbol<void(const dvar_t* dvar)> Dvar_ClearModified{ 0x140CF3140_g };
	WEAK symbol<const char* (const dvar_t* dvar)> Dvar_DisplayableLatchedValue{ 0x140CF3440_g };
	WEAK symbol<void(char* buffer, int index)> Dvar_GetCombinedString{ 0x140BB1AA0_g };
	WEAK symbol<const char* (dvar_t* dvar, DvarValue value)> Dvar_ValueToString{ 0x140CF7E70_g };
	WEAK symbol<void(dvar_t* dvar, DvarSetSource source)> Dvar_Reset{ 0x140CF5510_g };
	WEAK symbol<unsigned int(const char* name)> Dvar_GenerateChecksum{ 0x140CF3770_g };
	WEAK symbol<void(dvar_t* dvar, bool value)> Dvar_SetBool{ 0x140CF58E0_g };
	WEAK symbol<void(dvar_t* dvar, int value)> Dvar_SetInt{ 0x140CF6AE0_g };
	WEAK symbol<void(dvar_t* dvar, float value)> Dvar_SetFloat{ 0x140CF5E80_g };
	WEAK symbol<void(bool cheatOverride)> Dvar_OverrideCheatProtection{ 0x140CF4400_g };

	// SEH_*
	WEAK symbol<const char*()> SEH_GetCurrentLanguageCode{ 0x140CBFFD0_g };
	WEAK symbol<char*()> SEH_GetCurrentLanguageName{ 0x140CC00F0_g };
	WEAK symbol<char*(int code)> SEH_GetLanguageName{ 0x140CC01A0_g };

	/***************************************************************
	 * Variables
	 **************************************************************/
}
