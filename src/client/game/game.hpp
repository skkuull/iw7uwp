#pragma once

#include "structs.hpp"

namespace game
{
	template <typename T>
	class symbol
	{
	public:
		symbol(const size_t address)
			: address_(reinterpret_cast<T*>(address))
		{
		}

		T* get() const
		{
			return address_;
		}

		operator T* () const
		{
			return this->get();
		}

		T* operator->() const
		{
			return this->get();
		}

	private:
		T* address_;
	};

	namespace shared
	{
		void client_println(int client_num, const std::string& text);
		bool cheats_ok(int client_num = 0, bool print = false);
		void menu_error(const std::string& error);
	}

	bool CL_IsGameClientActive(const int localClientNum);

	int Cmd_Argc();
	const char* Cmd_Argv(int index);

	int SV_Cmd_Argc();
	const char* SV_Cmd_Argv(int index);

	void SV_CmdsMP_RequestMapRestart(bool loadScripts, bool migrate);
}

#include "symbols.hpp"
