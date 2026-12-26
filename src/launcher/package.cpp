#include "std_include.hpp"
#include "package.hpp"

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Management.Deployment.h>
#include <winrt/Windows.Storage.h>

namespace package
{
	namespace
	{
		using namespace winrt;
		using namespace winrt::Windows::Foundation;
		using namespace winrt::Windows::Management::Deployment;

		using deployment_operation = IAsyncOperationWithProgress<DeploymentResult, DeploymentProgress>;

		std::string describe_error(const HRESULT code, const std::wstring_view message = {})
		{
			char hex[16]{};
			sprintf_s(hex, "0x%08X", static_cast<unsigned int>(code));

			if (message.empty())
			{
				return hex;
			}

			return from_wide(message) + " (" + hex + ")";
		}

		bool is_elevated()
		{
			HANDLE token{};
			if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
			{
				return false;
			}

			TOKEN_ELEVATION elevation{};
			DWORD size{};
			const auto success = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
			CloseHandle(token);

			return success && elevation.TokenIsElevated;
		}

		// PackageManager calls block until they finish, which C++/WinRT doesn't allow on the
		// launcher's main thread (a single-threaded COM apartment). Run them on a worker thread.
		void run_on_worker(const std::function<void()>& work)
		{
			std::exception_ptr error{};

			std::thread([&]
			{
				init_apartment(apartment_type::multi_threaded);

				try
				{
					work();
				}
				catch (const hresult_error& e)
				{
					error = std::make_exception_ptr(std::runtime_error(describe_error(e.code(), e.message())));
				}
				catch (...)
				{
					error = std::current_exception();
				}

				uninit_apartment();
			}).join();

			if (error)
			{
				std::rethrow_exception(error);
			}
		}

		void wait_for(const deployment_operation& operation, const std::string& action)
		{
			const auto status = operation.wait_for(std::chrono::hours(1));
			if (status == AsyncStatus::Completed)
			{
				return;
			}

			if (status == AsyncStatus::Started)
			{
				operation.Cancel();
				throw std::runtime_error(action + " took too long.");
			}

			// Windows puts the reason (a bad manifest, a missing dependency, ...) in the error text
			std::wstring text{};
			try
			{
				text = operation.GetResults().ErrorText();
			}
			catch (const hresult_error&)
			{
			}

			throw std::runtime_error(action + " failed:\n\n" + describe_error(static_cast<HRESULT>(operation.ErrorCode()), text));
		}
	}

	std::optional<registration> find()
	{
		std::optional<registration> result{};

		run_on_worker([&]
		{
			// A user has at most one registration of the package
			const PackageManager manager{};
			const auto packages = manager.FindPackagesForUser(L"", name, publisher).First();
			if (!packages.HasCurrent())
			{
				return;
			}

			const auto package = packages.Current();

			registration entry{};
			entry.full_name = package.Id().FullName();
			entry.development_mode = package.IsDevelopmentMode();

			try
			{
				entry.location = std::wstring_view(package.InstalledLocation().Path());
			}
			catch (const hresult_error&)
			{
				// The registered folder was moved or deleted
			}

			result = std::move(entry);
		});

		return result;
	}

	void register_folder(const std::filesystem::path& folder)
	{
		run_on_worker([&]
		{
			const PackageManager manager{};
			const Uri manifest{(folder / L"AppxManifest.xml").wstring()};

			wait_for(manager.RegisterPackageAsync(manifest, nullptr, DeploymentOptions::DevelopmentMode), "Registering the game");
		});
	}

	void unregister_keep_data(const std::wstring& full_name)
	{
		run_on_worker([&]
		{
			const PackageManager manager{};
			wait_for(manager.RemovePackageAsync(full_name, RemovalOptions::PreserveApplicationData), "Removing the old registration");
		});
	}

	DWORD activate()
	{
		com_ptr<IApplicationActivationManager> manager{};
		auto result = CoCreateInstance(CLSID_ApplicationActivationManager, nullptr, CLSCTX_LOCAL_SERVER,
		                               __uuidof(IApplicationActivationManager), manager.put_void());
		if (FAILED(result))
		{
			throw std::runtime_error("Couldn't reach the Windows app activation service: " + describe_error(result));
		}

		// Lets the game take focus when its window opens
		CoAllowSetForegroundWindow(manager.get(), nullptr);

		DWORD process_id{};
		result = manager->ActivateApplication(app_user_model_id, nullptr, AO_NONE, &process_id);
		if (FAILED(result))
		{
			auto message = "Windows couldn't start the game: " + describe_error(result);
			if (is_elevated())
			{
				message += "\n\nWindows won't start the game from a program running as administrator. Start iw7uwp.exe normally.";
			}

			throw std::runtime_error(message);
		}

		return process_id;
	}
}
