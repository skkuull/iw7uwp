#include <std_include.hpp>

#include "component/console.hpp"
#include "loader/component_loader.hpp"

#include <utils/finally.hpp>
#include <utils/hook.hpp>
#include <utils/nt.hpp>
#include <utils/io.hpp>

namespace
{
	HANDLE WINAPI create_file_2(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, DWORD dwCreationDisposition, LPCREATEFILE2_EXTENDED_PARAMETERS pCreateExParams)
	{
		static bool initialized = false;

		if (!initialized)
		{
			component_loader::post_unpack();
			MH_ApplyQueued();

			initialized = true;
		}

		return CreateFile2(lpFileName, dwDesiredAccess, dwShareMode, dwCreationDisposition, pCreateExParams);
	}

	void patch_imports()
	{
		utils::hook::patch_import("api-ms-win-core-file-l1-2-1.dll", "CreateFile2", create_file_2);
	}

	bool run()
	{
		srand(static_cast<uint32_t>((time(nullptr))) ^ ~(static_cast<uint32_t>(GetTickCount64() * GetCurrentProcessId())));
		{
			auto premature_shutdown = true;
			const auto _ = utils::finally([&premature_shutdown]()
			{
				if (premature_shutdown)
				{
					component_loader::pre_destroy();
				}
			});

			try
			{
				if (!component_loader::post_start())
				{
					return false;
				}

				patch_imports();
				MH_ApplyQueued();

				premature_shutdown = false;
			}
			catch (std::exception& e)
			{
				MessageBoxA(nullptr, e.what(), "ERROR", MB_ICONERROR);
				return false;
			}
		}

		return true;
	}
}

BOOL WINAPI DllMain(HINSTANCE mod, const DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		run();
	}

	if (reason == DLL_PROCESS_DETACH)
	{
		component_loader::pre_destroy();
	}

	return TRUE;
}

extern "C" __declspec(dllexport)
HRESULT D3D11CreateDevice(void* adapter, const uint64_t driver_type,
	const HMODULE software, const UINT flags,
	const void* p_feature_levels, const UINT feature_levels,
	const UINT sdk_version, void** device, void* feature_level,
	void** immediate_context)
{
	static auto func = []
	{
		char dir[MAX_PATH]{ 0 };
		GetSystemDirectoryA(dir, sizeof(dir));

		const auto d3d11 = utils::nt::library::load(dir + "/d3d11.dll"s);
		return d3d11.get_proc<decltype(&D3D11CreateDevice)>("D3D11CreateDevice");
	}();

	return func(adapter, driver_type, software, flags, p_feature_levels, feature_levels, sdk_version, device, feature_level, immediate_context);
}