#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <Windows.h>
#include <shellapi.h>
#include <ShObjIdl.h>
#include <ShlObj.h>
#include <sddl.h>
#include <AclAPI.h>

#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

using namespace std::literals;

// Thrown when the user chooses not to continue. The launcher exits without an error.
struct cancelled
{
};

inline std::filesystem::path get_own_path()
{
	std::wstring path(MAX_PATH, L'\0');
	while (true)
	{
		const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
		if (length < path.size())
		{
			path.resize(length);
			return path;
		}

		path.resize(path.size() * 2);
	}
}

inline std::wstring to_wide(const std::string_view text, const UINT code_page = CP_UTF8)
{
	if (text.empty())
	{
		return {};
	}

	const auto size = MultiByteToWideChar(code_page, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
	std::wstring result(size, L'\0');
	MultiByteToWideChar(code_page, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
	return result;
}

inline std::string from_wide(const std::wstring_view text, const UINT code_page = CP_UTF8)
{
	if (text.empty())
	{
		return {};
	}

	const auto size = WideCharToMultiByte(code_page, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
	std::string result(size, '\0');
	WideCharToMultiByte(code_page, 0, text.data(), static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
	return result;
}
