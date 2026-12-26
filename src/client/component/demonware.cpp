#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include "dvars.hpp"

#include <utils/hook.hpp>
#include <utils/thread.hpp>

#include "game/game.hpp"
#include <utils/memory.hpp>

namespace demonware
{
	IN_ADDR detour_server_addr{};

	namespace
	{
		namespace io
		{
			int getaddrinfo_stub(const char* name, const char* service,
				const addrinfo* hints, addrinfo** res)
			{

				printf("[ network ]: [getaddrinfo]: \"%s\" \"%s\"\n", name, service);

				// Detour logic starts here
				const char* blocked_hosts[] = {
					"us.cdn.blizzard.com",
					"us.actual.battle.net",
					"eu.cdn.blizzard.com",
					"eu.actual.battle.net",
					"level3.blizzard.com",
					"blzddist1-a.akamaihd.net",
					"level3.ssl.blizzard.com",
					"prod.uno.demonware.net",
					"prod.umbrella.demonware.net"
				};

				for (auto i = 0; i < ARRAYSIZE(blocked_hosts); ++i)
				{
					if (!strcmp(name, blocked_hosts[i]))
					{
						return WSAHOST_NOT_FOUND;
					}
				}

				if (!strcmp(name, "iw-pc-uwp-auth3.prod.demonware.net") || !strcmp(name, "iw-pc-uwp-auth3.cert.demonware.net") || !strcmp(name, "iw-pc-uwp-auth3.dev.demonware.net"))
				{
					printf("^1Detouring '%s' with port\n", name);

					const auto address = utils::memory::get_allocator()->allocate<sockaddr>();
					const auto ai = utils::memory::get_allocator()->allocate<addrinfo>();

					auto in_addr = reinterpret_cast<sockaddr_in*>(address);
					in_addr->sin_addr.s_addr = detour_server_addr.s_addr; // DETOUR_SERVER_ADDRESS
					in_addr->sin_port = htons(8080);
					in_addr->sin_family = AF_INET;

					ai->ai_family = AF_INET;
					ai->ai_socktype = SOCK_STREAM;
					ai->ai_addr = address;
					ai->ai_addrlen = sizeof(sockaddr);
					ai->ai_next = nullptr;
					ai->ai_flags = 0;
					ai->ai_protocol = IPPROTO_TCP;
					ai->ai_canonname = const_cast<char*>(name);
					*res = ai;

					return 0;
				}
				else if (!strcmp(name, "iw-pc-uwp-lobby.prod.demonware.net") || !strcmp(name, "iw-pc-uwp-lobby.cert.demonware.net") || !strcmp(name, "iw-pc-uwp-lobby.dev.demonware.net"))
				{
					printf("^1Detouring '%s'\n", name);

					const auto address = utils::memory::get_allocator()->allocate<sockaddr>();
					const auto ai = utils::memory::get_allocator()->allocate<addrinfo>();

					auto in_addr = reinterpret_cast<sockaddr_in*>(address);
					in_addr->sin_addr.s_addr = detour_server_addr.s_addr; // DETOUR_SERVER_ADDRESS
					in_addr->sin_family = AF_INET;

					ai->ai_family = AF_INET;
					ai->ai_socktype = SOCK_STREAM;
					ai->ai_addr = address;
					ai->ai_addrlen = sizeof(sockaddr);
					ai->ai_next = nullptr;
					ai->ai_flags = 0;
					ai->ai_protocol = IPPROTO_TCP;
					ai->ai_canonname = const_cast<char*>(name);
					*res = ai;

					return 0;
				}

				// Original server logic, if no detour is matched
				return getaddrinfo(name, service, hints, res);
			}

			void freeaddrinfo_stub(addrinfo* ai)
			{
				if (!utils::memory::get_allocator()->find(ai))
				{
					return freeaddrinfo(ai);
				}

				utils::memory::get_allocator()->free(ai->ai_addr);
				utils::memory::get_allocator()->free(ai);
			}
		}

		void bd_logger_stub(int /*type*/, const char* const /*channelName*/, const char* /*fileLoc*/, const char* const /*file*/,
			const char* const function, const unsigned int /*line*/, const char* const msg, ...)
		{
			char buffer[2048];

			va_list ap;
			va_start(ap, msg);

			vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, msg, ap);

			printf("%s: %s\n", function, buffer);

			va_end(ap);
		}

		void patch_imports()
		{
			utils::hook::patch_import("WS2_32.dll", "getaddrinfo", io::getaddrinfo_stub);
			utils::hook::patch_import("WS2_32.dll", "freeaddrinfo", io::freeaddrinfo_stub);
		}

		void nullsub_1()
		{
			//return;
		}
	}

	class component final : public component_interface
	{
	public:
		void post_start() override
		{
			//patch_imports();
		}

		void post_unpack() override
		{
			utils::hook::jump(0x141480700_g, bd_logger_stub, true);

			/*
			std::string server_ip_str = "127.0.0.1";
			IN_ADDR addr_resolve{};
			if (inet_pton(AF_INET, server_ip_str.data(), &addr_resolve) == 1) {
				detour_server_addr = addr_resolve;
			}
			else {
				detour_server_addr.s_addr = 0x100007F;
				printf("[ network ]: wrong dw server address specified: '%s'\n", server_ip_str.data());
			}

			utils::hook::set<uint8_t>(0x1418700A0_g, 0x0);  // HTTPS -> HTTP

			utils::hook::copy_string(0x141878030_g, "http://dev.umbrella.demonware.net");
			utils::hook::copy_string(0x141878058_g, "http://cert.umbrella.demonware.net");
			utils::hook::copy_string(0x141878080_g, "http://prod.umbrella.demonware.net");
			utils::hook::copy_string(0x1418797E8_g, "http://dev.uno.demonware.net/v1.0");
			utils::hook::copy_string(0x141879810_g, "http://cert.uno.demonware.net/v1.0");
			utils::hook::copy_string(0x141879838_g, "http://prod.uno.demonware.net/v1.0");
			utils::hook::copy_string(0x14186F758_g, "http://%s:%d/auth/");

			//utils::hook::nop(0x14146C5EA_g, 2); // work
			//utils::hook::set(0x14146C5EA_g, 0xEB);
			//utils::hook::nop(0x14146C5E2_g, 3); // work
			//utils::hook::nop(0x14146C5E5_g, 3);
			//utils::hook::call(0x14146C5E5_g, nullsub_1); // work
			//utils::hook::set(0x14146C580_g, 0xC301B0); // setHeader, fixes crash; but doesn't initialize bd

			// bdHTTPUWP
			//utils::hook::set(0x14146B9A0_g, 0xC301B0); // bdHTTPUWP::initRequest
			//utils::hook::set(0x14146C0E0_g, 0xC301B0); // bdHTTPUWP::resetTask

			// Skip bdAuth::validateResponseSignature
			utils::hook::set(0x1415C1080_g, 0xC301B0); // bdRSAKey::importKey
			utils::hook::set(0x1415C11E0_g, 0xC300000001B8); // bdRSAKey::verifySignatureSHA256

			// Remove Online_PatchStreamer checks
			utils::hook::set<uint8_t>(0x140542FB0_g, 0xC3);
			utils::hook::set(0x140543480_g, 0xC300000001B8); // richpresence
			utils::hook::set(0x140544130_g, 0xC300000001B8);

			// Remove Online_Dailylogin check
			utils::hook::set(0x14054BE30_g, 0xC300000001B8);

			// Increase Demonware connection timeouts
			dvars::override::register_int("demonwareConsideredConnectedTime", 300000, 0, 0x7FFFFFFF, 0x0); // 5s -> 5min
			dvars::override::register_int("dw_addrHandleTimeout", 300000, 0, 0x7FFFFFFF, 0x0); // 5s -> 5min
			*/
		}
	};
}

REGISTER_COMPONENT(demonware::component)