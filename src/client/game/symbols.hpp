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
	WEAK symbol<void(float x, float y, float width, float height, float s0, float t0, float s1, float t1,
		float* color, Material* material, int unk)> R_AddCmdDrawStretchPic{ 0x140EB4800_g };
	WEAK symbol<void* (const char* text, int maxChars, GfxFont* font, int fontHeight, float x,
		float y, float xScale, float yScale, float rotation, float* color,
		int cursorPos, char cursor, FontGlowStyle* glowStyle, int a14, int a15, int a16, int a17)> AddBaseDrawTextCmd{ 0x140EB37D0_g };
#define R_AddCmdDrawText(TXT, MC, F, X, Y, XS, YS, R, C, S) \
	AddBaseDrawTextCmd(TXT, MC, F, game::R_GetFontHeight(F), X, Y, XS, YS, R, C,-1, 0, game::R_Font_GetLegacyFontStyle(S), 0, 0, 0, 0)
#define R_AddCmdDrawTextWithCursor(TXT, MC, F, UNK, X, Y, XS, YS, R, C, S, CP, CC) \
	AddBaseDrawTextCmd(TXT, MC, F, game::R_GetFontHeight(F), X, Y, XS, YS, R, C, CP, CC, game::R_Font_GetLegacyFontStyle(S), 0, 0, 0, 0)
	WEAK symbol<GfxFont* (const ScreenPlacement* scrPlace, int fontEnum, float scale)> UI_GetFontHandle{ 0x140CD61B0_g };

	// CMD_*
	WEAK symbol<void()> Cmd_EndTokenizeString{ 0x140B9A3B0_g };
	WEAK symbol<void(const char* cmdName)> Cmd_RemoveCommand{ 0x140B9AD00_g };
	WEAK symbol<void(const char* text_in)> Cmd_TokenizeString{ 0x140B9AF40_g };
	WEAK symbol<void(const char* cmdName, void(), cmd_function_s* allocedCmd)> Cmd_AddCommandInternal{ 0x140B9A010_g };
	WEAK symbol<void(int localClientNum, int controllerIndex, const char* text)> Cmd_ExecuteSingleCommand{ 0x140B9A6F0_g };

	// COM_*
	WEAK symbol<void(GameModeType)> Com_GameMode_SetDesiredGameMode{ 0x1405CECD0_g };
	WEAK symbol<GameModeType()> Com_GameMode_GetActiveGameMode{ 0x1405CEC80_g };
	WEAK symbol<bool(const char* name)> Com_GameMode_SupportsMap{ 0x1405CED40_g };
	WEAK symbol<bool(Com_GameMode_Feature)> Com_GameMode_SupportsFeature{ 0x1405CED10_g };
	WEAK symbol<void(const char* localizedMessage, const char* localizedTitle)> Com_SetLocalizedErrorMessage{ 0x140BAECB0_g };

	// SV_*
	WEAK symbol<void()> SV_Cmd_EndTokenizedString{ 0x140B9B3B0_g };
	WEAK symbol<void(const char* string)> SV_Cmd_TokenizeString{ 0x140B9B3F0_g };
	WEAK symbol<void(int clientNum, svscmd_type type, const char* text)> SV_GameSendServerCommand{ 0x140C54BF0_g };
	WEAK symbol<void(netadr_s* from)> SV_ClientMP_DirectConnect{ 0x140C4F110_g };

	// NET_*
	WEAK symbol<void(netadr_s*, sockaddr*)> NetadrToSockadr{ 0x140CE9C20_g };
	WEAK symbol<void(netsrc_t, netadr_s*, const char*)> NET_OutOfBandPrint{ 0x140BB4B30_g };
	WEAK symbol<void(netsrc_t sock, int length, const void* data, const netadr_s* to)> NET_SendLoopPacket{ 0x140BB4D20_g };
	WEAK symbol<bool(const char* s, netadr_s* a)> NET_StringToAdr{ 0x140BB4E00_g };
	WEAK symbol<int(netadr_s a, netadr_s b)> NET_CompareAdr{ 0x140BB45E0_g };
	WEAK symbol<int(netadr_s a, netadr_s b)> NET_CompareBaseAdr{ 0x140BB4630_g };

	// KEY_*
	WEAK symbol<const char* (int keynum, int translate, int gamePadOnly)> Key_KeynumToString{ 0x1409C6BF0_g };

	// DB_*
	WEAK symbol<XAssetHeader(XAssetType type, const char* name, int allowCreateDefault)> DB_FindXAssetHeader{ 0x140A94120_g };

	// DDL_*
	WEAK symbol<const char* (const DDLState* state, int enumValue)> DDL_Lookup_GetEnumString{ 0x140032360_g };
	WEAK symbol<bool(const DDLState* state)> DDL_StateIsLeaf{ 0x1400302F0_g };
	WEAK symbol<DDLType(const DDLState* state)> DDL_GetType{ 0x1400304D0_g };
	WEAK symbol<DDLValue(const DDLState* state, const DDLContext* ddlContext)> DDL_GetValue{ 0x140031510_g };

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
	WEAK symbol<void(dvar_t* dvar, int value)> Dvar_SetInt{ 0x140CF66D0_g };
	WEAK symbol<void(dvar_t* dvar, float value)> Dvar_SetFloat{ 0x140CF5E80_g };
	WEAK symbol<void(bool cheatOverride)> Dvar_OverrideCheatProtection{ 0x140CF4400_g };

	// SEH_*
	WEAK symbol<const char*()> SEH_GetCurrentLanguageCode{ 0x140CBFFD0_g };
	WEAK symbol<char*()> SEH_GetCurrentLanguageName{ 0x140CC00F0_g };
	WEAK symbol<char*(int code)> SEH_GetLanguageName{ 0x140CC01A0_g };

	// FS_*
	WEAK symbol<void(int h, const char* fmt, ...)> FS_Printf{ 0x140CE1130_g };

	// MISC
	WEAK symbol<Material* (const char* material)> Material_RegisterHandle{ 0x140EA1600_g };
	WEAK symbol<const char* (const StringTable* table, const int row, const int column)> StringTable_GetColumnValueForRow{ 0x140CEAA90_g };

	WEAK symbol<PartyData* ()> Lobby_GetPartyData{ 0x1409E13E0_g };
	
	WEAK symbol<bool()> SV_Loaded{ 0x140C118C0_g };
	
	WEAK symbol<bool()> Com_FrontEnd_IsInFrontEnd{ 0x1405CD5C0_g };
	WEAK symbol<void()> Com_FrontEnd_ExitFrontEnd{ 0x1405CD3F0_g };
	WEAK symbol<bool()> Com_FrontEndScene_IsActive{ 0x1405CDAA0_g };
	WEAK symbol<void()> Com_FrontEndScene_ShutdownAndDisable{ 0x1405CDEB0_g };
	WEAK symbol<void()> Com_FrontEndScene_Shutdown{ 0x1405CDC00_g };
	
	WEAK symbol<void(int localClientNum, void(*))> Cbuf_AddCall{ 0x140B99940_g };
	
	WEAK symbol<void(const char* map, const char* gameType, int clientCount, int agentCount, bool hardcore, bool mapIsPreloaded, bool migrate)> SV_CmdsMP_StartMapForParty{ 0x140C4D6C0_g };
	WEAK symbol<void()> SV_CmdsMP_CheckLoadGame{ 0x140C4CF50_g };
	WEAK symbol<void()> SV_CmdsSP_MapRestart_f{ 0x140C12F60_g };
	WEAK symbol<void()> SV_CmdsSP_FastRestart_f{ 0x140C12F20_g };
	
	WEAK symbol<bool()> Com_IsAnyLocalServerStarting{ 0x140BAD340_g };
	WEAK symbol<bool()> Com_IsAnyLocalServerRunning{ 0x140BAD320_g };

	WEAK symbol<void(int)> SND_StopSounds{ 0x140CA5680_g };
	WEAK symbol<void(const char*)> SND_SetMusicState{ 0x140CA30B0_g };

	WEAK symbol<bool(int clientNum)> SV_BotIsBot{ 0x140C3C0F0_g };

	WEAK symbol<char* (char* string)> I_CleanStr{ 0x140CFBED0_g };
	WEAK symbol<bool(const char* name)> SV_MapExists{ 0x140CE0860_g };

	WEAK symbol<unsigned int(int controllerIndex)> Live_SyncOnlineDataFlags{ 0x140E54B10_g };
	WEAK symbol<void(int clientNum, const char* reason, bool kickedForInactivity)> SV_CmdsMP_KickClientNum{ 0x140C4D230_g };

	WEAK symbol<void(int localClientNum, void* hostInfo, const netadr_s* addr, const char* mapname, const char* gametype)> CL_MainMP_ConnectAndPreloadMap{ 0x1409CC2C0_g };
	WEAK symbol<void(errorParm code, const char* message, ...)> Com_Error{ 0x140BAB200_g };

	WEAK symbol<int(const char* str, std::uint64_t* xuid)> StringToXUID{ 0x140E0A720_g };
	WEAK symbol<SessionData* ()> SV_MainMP_GetServerLobby{ 0x140C591C0_g };
	WEAK symbol<std::uint64_t(const SessionData* session, std::uint64_t xuid)> Session_FindRegisteredUser{ 0x140C73100_g };
	WEAK symbol<int()> SV_GameMP_GetAgentCount{ 0x140C12890_g };
	WEAK symbol<std::uint64_t(int localControllerIndex, const SessionData* session, std::uint64_t xuid, bool privateSlot, int clientNum, const int natType, char* xnaddr, const netadr_s* addr)> Session_RegisterRemotePlayer{ 0x140C73D50_g };

	WEAK symbol<const char* (int controllerindex)> Live_GetPlayerXUID{ 0x140D97300_g };

	namespace hks
	{
		WEAK symbol<std::int64_t(uintptr_t L, int idx)> lua_tonumber32{ 0x1413E9990_g };
		WEAK symbol<void(uintptr_t L, int narray, int nrec)> lua_createtable{ 0x1413F1EB0_g };
	}

	WEAK symbol<void(const char*, uintptr_t)> LUI_BeginTable{ 0x14061A160_g };
	WEAK symbol<void(uintptr_t lua_State)> LUI_EndTable{ 0x14061AB70_g };

	WEAK symbol<void(int localClientNum, const char* menuName, int isPopup, int isModal, int isExclusive)> LUI_OpenMenu{ 0x140CC5C10_g };
	WEAK symbol<void(int localClientNum, const char* menuName, int immediate)> LUI_CloseMenu{ 0x140CC5BB0_g };

	// LUASHARED_*
	WEAK symbol<void(const char* key, std::int64_t value, uintptr_t luaVM)> LuaShared_SetTableInt{ 0x14062CDC0_g };
	WEAK symbol<void(const char* key, const char* value, uintptr_t luaVM)> LuaShared_SetTableString{ 0x14062CF20_g };
	/***************************************************************
	 * Variables
	 **************************************************************/

	WEAK symbol<gentity_s> g_entities{ 0x143F09900_g };

	WEAK symbol<CmdArgs> cmd_args{ 0x146276070_g };
	WEAK symbol<CmdArgs> sv_cmd_args{ 0x146276120_g };

	WEAK symbol<cmd_function_s*> cmd_functions{ 0x1462761C8_g };

	WEAK symbol<const char*> command_whitelist{ 0x141703060_g };

	WEAK symbol<int> keyCatchers{ 0x14242E714_g };
	WEAK symbol<PlayerKeyState> playerKeys{ 0x14574DC7C_g };

	WEAK symbol<int> dvarCount{ 0x147AB79B4_g };
	WEAK symbol<dvar_t*> dvarPool{ 0x147AB79C0_g };

	WEAK symbol<unsigned int> svs_numclients{ 0x147033260_g };
	WEAK symbol<client_t*> svs_clients{ 0x1470331D0_g };

	WEAK symbol<clientUIActive_t> clientUIActives{ 0x14242E710_g };

	WEAK symbol<SOCKET> query_socket{ 0x141B34AD8_g };

	WEAK symbol<bool> g_quitRequested{ 0x147F7BADA_g };

	WEAK symbol<int> com_num_console_lines{ 0x1465174D4_g };
	WEAK symbol<char*> com_console_lines{ 0x1465174E0_g };

	WEAK symbol<int> sv_map_restart{ 0x14703D254_g };
	WEAK symbol<int> sv_loadScripts{ 0x14703D258_g };
	WEAK symbol<int> sv_migrate{ 0x14703D25C_g };

	// not found in iw7uwp
	WEAK symbol<searchpath_s> fs_searchpaths{ 0x14756DEE0_g };
}
