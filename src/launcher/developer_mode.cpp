#include "std_include.hpp"
#include "developer_mode.hpp"

namespace developer_mode
{
	namespace
	{
		// The same value the "For developers" page in Windows Settings changes
		constexpr auto key_path = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AppModelUnlock";
		constexpr auto value_name = L"AllowDevelopmentWithoutDevLicense";
	}

	bool is_enabled()
	{
		DWORD value = 0;
		DWORD size = sizeof(value);
		const auto result = RegGetValueW(HKEY_LOCAL_MACHINE, key_path, value_name, RRF_RT_REG_DWORD, nullptr, &value, &size);
		return result == ERROR_SUCCESS && value != 0;
	}

	bool enable()
	{
		HKEY key{};
		if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key_path, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
		{
			return false;
		}

		constexpr DWORD value = 1;
		const auto result = RegSetValueExW(key, value_name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&value), sizeof(value));
		RegCloseKey(key);

		return result == ERROR_SUCCESS;
	}

	bool enable_elevated()
	{
		const auto self = get_own_path().wstring();

		SHELLEXECUTEINFOW info{};
		info.cbSize = sizeof(info);
		info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
		info.lpVerb = L"runas";
		info.lpFile = self.data();
		info.lpParameters = enable_flag;
		info.nShow = SW_HIDE;

		// Fails if the user declines the UAC prompt
		if (!ShellExecuteExW(&info))
		{
			return false;
		}

		if (info.hProcess)
		{
			WaitForSingleObject(info.hProcess, INFINITE);
			CloseHandle(info.hProcess);
		}

		return is_enabled();
	}
}
