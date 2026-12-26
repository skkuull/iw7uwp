#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "auth.hpp"
#include "command.hpp"
#include "console.hpp"
#include "network.hpp"

#include "game/game.hpp"

#include <utils/hook.hpp>
#include <utils/io.hpp>
#include <utils/string.hpp>
#include <utils/smbios.hpp>
#include <utils/finally.hpp>
#include <utils/info_string.hpp>
#include <utils/properties.hpp>
#include <utils/cryptography.hpp>

// Ported from iw7-mod's auth component, so UWP players can join iw7-mod servers and the other way
// round. iw7-mod servers reject a connect packet whose info string has no xuid or challenge.
namespace auth
{
	namespace
	{
		// UWP addresses (iw7-mod's Steam addresses in comments)
		constexpr auto cl_send_connect_call = 0x1409C83F8; // 0x1409AADFD, NET_OutOfBandData in CL_SendConnect
		constexpr auto net_out_of_band_data = 0x140BB4A30; // 0x140BB4E00
		constexpr auto sv_direct_connect_site = 0x140C58D43; // 0x140C58933, "connect" in SV_ConnectionlessPacket
		constexpr auto sv_connectionless_packet_end = 0x140C58E5B; // 0x140C58A7F

		size_t rebase(const size_t address)
		{
			return address - 0x140000000 + get_base();
		}

		std::string get_player_suffix()
		{
			static const auto suffix = []() -> std::string
			{
				// Other players on the same machine start at 2
				for (auto i = 1; i <= 8; ++i)
				{
					const auto mutex = CreateMutexA(nullptr, FALSE, utils::string::va("iw7uwp-player-%d", i));
					if (!mutex)
					{
						break;
					}

					if (GetLastError() != ERROR_ALREADY_EXISTS)
					{
						return i == 1 ? std::string{} : utils::string::va("-%d", i);
					}

					ReleaseMutex(mutex);
					CloseHandle(mutex);
				}

				return {};
			}();

			return suffix;
		}

		// The game runs in an app container, so keep the key in the package's own LocalState
		std::string get_key_path(const char* name)
		{
			const auto folder = utils::properties::get_package_local_state_path(L"" PACKAGE_NAME);
			return (folder / utils::string::va("iw7uwp-%s%s.key", name, get_player_suffix().data())).string();
		}

		std::string get_hdd_serial()
		{
			DWORD serial{};
			if (!GetVolumeInformationA("C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0))
			{
				return {};
			}

			return utils::string::va("%08X", serial);
		}

		std::string get_hw_profile_guid()
		{
			HW_PROFILE_INFO info{};
			if (!GetCurrentHwProfileA(&info))
			{
				return {};
			}

			return std::string{info.szHwProfileGuid, std::strlen(info.szHwProfileGuid)};
		}

		// Some of these fail inside the app container; whatever works goes into the key
		std::string get_key_entropy()
		{
			std::string raw_entropy{};
			raw_entropy.append(get_player_suffix());
			raw_entropy.append(utils::smbios::get_uuid());
			raw_entropy.append(get_hw_profile_guid());
			raw_entropy.append(get_hdd_serial());

			if (raw_entropy.empty())
			{
				raw_entropy.resize(32);
				utils::cryptography::random::get_data(raw_entropy.data(), raw_entropy.size());
			}

			return utils::cryptography::sha256::compute(raw_entropy);
		}

		bool load_key(utils::cryptography::ecc::key& key)
		{
			std::string data{};
			const auto key_path = get_key_path("private");

			if (!utils::io::read_file(key_path, &data))
			{
				console::warn("Private key file not found at: %s\n", key_path.data());
				return false;
			}

			key.deserialize(data);
			if (!key.is_valid())
			{
				console::error("Loaded key is invalid!\n");
				return false;
			}

			return true;
		}

		utils::cryptography::ecc::key generate_key()
		{
			auto key = utils::cryptography::ecc::generate_key(512, get_key_entropy());
			if (!key.is_valid())
			{
				throw std::runtime_error("Failed to generate cryptographic key!");
			}

			const auto key_path = get_key_path("private");
			if (!utils::io::write_file(key_path, key.serialize()))
			{
				console::error("Failed to write cryptographic key to: %s\n", key_path.data());
			}

			console::info("Generated cryptographic key: %llX\n", key.get_hash());
			return key;
		}

		utils::cryptography::ecc::key load_or_generate_key()
		{
			utils::cryptography::ecc::key key{};
			if (load_key(key))
			{
				console::info("Loaded cryptographic key: %llX\n", key.get_hash());
				return key;
			}

			return generate_key();
		}

		utils::cryptography::ecc::key& get_key()
		{
			static std::once_flag init_flag;
			static utils::cryptography::ecc::key key{};

			std::call_once(init_flag, []()
			{
				key = load_or_generate_key();

				const auto key_path = get_key_path("public");
				if (!utils::io::write_file(key_path, key.get_public_key()))
				{
					console::error("Failed to write public key to: %s\n", key_path.data());
				}
			});

			return key;
		}

		// Client: iw7-mod servers expect the connect string as plain text with an info string as its
		// third word. Fill in what iw7-mod adds and send it ourselves.
		bool send_connect_data(game::netsrc_t sock, game::netadr_s* adr, const char* format, const int len)
		{
			std::string connect_string(format, len);
			game::SV_Cmd_TokenizeString(connect_string.data());
			const auto _0 = utils::finally([]()
			{
				game::SV_Cmd_EndTokenizedString();
			});

			const command::params_sv params{};
			if (params.size() < 3)
			{
				// Not the format we expect: let the game send it as it is
				return utils::hook::invoke<bool>(rebase(net_out_of_band_data), sock, adr, format, len);
			}

			utils::info_string info_string{std::string{params[2]}};

			if (info_string.get("xuid").empty())
			{
				info_string.set("xuid", utils::string::va("%llX", get_guid()));
			}

			const auto* password = game::Dvar_FindVar("password");
			info_string.set("password", password && password->current.string && password->current.string[0] != '\0'
				                            ? password->current.string
				                            : "0");

			console::debug("Sending connect: %s %s \"%s\"\n", params[0], params[1], info_string.build().data());

			std::string packet_data = "\xFF\xFF\xFF\xFF";
			packet_data.append(params[0]);
			packet_data.append(" ");
			packet_data.append(params[1]);
			packet_data.append(" \"" + info_string.build() + "\"");

			network::send_data(*adr, packet_data);
			return true;
		}

		// Server: same check as iw7-mod before the game handles the connect
		void direct_connect(game::netadr_s* from, game::msg_t* msg)
		{
			constexpr auto offset = 4;

			if (msg->cursize < offset)
			{
				network::send(*from, "error", "Invalid connect data!", '\n');
				return;
			}

			game::SV_Cmd_EndTokenizedString();
			game::SV_Cmd_TokenizeString(msg->data + offset);

			const command::params_sv params{};
			if (params.size() < 3)
			{
				network::send(*from, "error", "Invalid connect string!", '\n');
				return;
			}

			const utils::info_string info_string{std::string{params[2]}};
			const auto xuid = info_string.get("xuid");
			const auto challenge = info_string.get("challenge");

			if (xuid.empty() || challenge.empty())
			{
				network::send(*from, "error", "Invalid connect data!", '\n');
				return;
			}

			game::SV_ClientMP_DirectConnect(from);
		}

		void* get_direct_connect_stub()
		{
			return utils::hook::assemble([](utils::hook::assembler& a)
			{
				// What the replaced code did: copy the sender's address (rbx) to the stack.
				// Read it from rbx again, since eax held part of it before our jump.
				a.movups(xmm0, xmmword_ptr(rbx));
				a.mov(eax, dword_ptr(rbx, 0x10));
				a.lea(rcx, qword_ptr(rsp, 0x20));
				a.mov(dword_ptr(rsp, 0x30), eax);
				a.movaps(xmmword_ptr(rsp, 0x20), xmm0);

				a.pushad64();
				a.mov(rdx, rsi); // msg
				a.call_aligned(direct_connect);
				a.popad64();

				a.jmp(rebase(sv_connectionless_packet_end));
			});
		}
	}

	uint64_t get_guid()
	{
		return get_key().get_hash();
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			// The "safe" far jump (jmp [rip]) leaves every register as it was for the stub
			utils::hook::jump(rebase(sv_direct_connect_site), get_direct_connect_stub(), true, true);
			utils::hook::call(rebase(cl_send_connect_call), send_connect_data);

			command::add("guid", []()
			{
				console::info("Your guid: %llX\n", get_guid());
			});

			// Create the key now rather than in the middle of connecting
			get_key();
		}
	};
}

REGISTER_COMPONENT(auth::component)
