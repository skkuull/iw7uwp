#include <std_include.hpp>

#include "console.hpp"
#include "version.hpp"
#include "scheduler.hpp"

#include "game/game.hpp"
#include "loader/component_loader.hpp"

#include <utils/io.hpp>
#include <utils/hook.hpp>
#include <utils/string.hpp>
#include <utils/properties.hpp>

namespace dwd3
{
	namespace
	{
		struct bdFileData
		{
			void* m_fileData;        // 00
			unsigned int m_fileSize; // 08
		}; // size = 16

		struct dwFileTask
		{
			char __pad0[8];          // 00
			const char* m_filename;  // 08
			char __pad1[280];        // 16
			unsigned int m_fileSize; // 296
			char __pad2[11244];      // 300
			bdFileData m_dataResult; // 11544
		}; // size = 11560

		const std::filesystem::path dwd3_path = utils::properties::get_appdata_path() / "Packages" / PACKAGE_NAME / "LocalState" / "dwd3";

		static bool check_directory(const std::filesystem::path& fullpath)
		{
			std::error_code ec;
			auto parent = fullpath.parent_path();
			if (parent.empty()) return true;
			if (std::filesystem::exists(parent, ec)) return true;
			return std::filesystem::create_directories(parent, ec);
		}

		utils::hook::detour dw_fetch_file_complete_hook;
		int dw_fetch_file_complete_stub(void* task, dwFileTask* fileTask)
		{
			auto result = dw_fetch_file_complete_hook.invoke<int>(task, fileTask);

			if (result != 1)
			{
				return result;
			}

			std::printf("\n");

			console::debug("Dumping: %s..\n", fileTask->m_filename);

			const std::filesystem::path log_file = dwd3_path / "dwd3.log";
			const auto log_data = std::format("[{}] File: {}, Size: {}-bytes\n", __TIME__, fileTask->m_filename, fileTask->m_dataResult.m_fileSize);
			utils::io::write_file(log_file.string(), log_data, true);

			FILE* fp;
			const auto dump_path = dwd3_path / fileTask->m_filename;
			fopen_s(&fp, dump_path.string().data(), "wb");

			if (fp)
			{
				fwrite(fileTask->m_dataResult.m_fileData, fileTask->m_dataResult.m_fileSize, 1, fp);
				fclose(fp);
			}
			else
			{
				console::error("[IW7]: Failed to dump publisher files\n");
			}

			console::debug("Dumped: %s, Size: %i-bytes\n", fileTask->m_filename, fileTask->m_dataResult.m_fileSize);
			console::debug("Dump path: %s\n", dump_path.string().data());

			return result;
		}
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			console::warn("Game Detected: IW7 UWP\n");
			
			if (!check_directory(dwd3_path))
			{
				console::error("[IW7]: Failed to create directory!\n");
			}

			dw_fetch_file_complete_hook.create(0x140E3F2B0_g, dw_fetch_file_complete_stub);
		}
	};
}

// ONLY ENABLE THIS IF U WANT TO DUMP
//REGISTER_COMPONENT(dwd3::component)