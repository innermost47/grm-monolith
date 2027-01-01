// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/WindowFilm.h"
#include <algorithm>
#include <cmath>
#include "core/video/VideoConstants.hpp"
#include "core/video/windows/Mp4Whole.h"
#include "core/video/windows/Mp4Writer.h"
#include "core/video/windows/WindowEye.h"

namespace instrument
{
	namespace
	{
		constexpr int FIRST_LOOKS = 100, LOOK_MS = 10; // a window may take a moment before it is seen

		// Some editions of Windows come without what makes films: the application must start there all the same.
		bool makesFilms()
		{
			static const bool there = LoadLibraryExW(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) != nullptr && LoadLibraryExW(L"mfreadwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) != nullptr;
			return there;
		}

		// The threads and the libraries of the system, for as long as there is a film. Its thread counts in the pixels of the screen, however much
		// larger Windows shows things: that is how the window is seen.
		struct System
		{
			System() : counted(SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))
			{
				winrt::init_apartment(winrt::apartment_type::multi_threaded);
				winrt::check_hresult(MFStartup(MF_VERSION));
			}
			~System()
			{
				MFShutdown();
				winrt::uninit_apartment();
				if (counted != nullptr)
					SetThreadDpiAwarenessContext(counted);
			}
			const DPI_AWARENESS_CONTEXT counted;
		};

		PictureSize fitting(PictureSize window)
		{
			const double scale = std::min({1.0, 1.0 * video::WIDEST / window.width, 1.0 * video::HIGHEST / window.height});
			const auto even = [&](int side) { return std::max(2, static_cast<int>(std::lround(side * scale)) / 2 * 2); };
			return {even(window.width), even(window.height)};
		}

		class WindowsFilm final : public WindowFilm
		{
		public:
			WindowsFilm(HWND window, const std::filesystem::path &target, int soundRate) : file(target), eye(window)
			{
				for (int i = 0; !eye.look(); ++i)
				{
					if (i == FIRST_LOOKS)
						winrt::throw_hresult(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
					Sleep(LOOK_MS);
				}
				size = fitting(eye.size());
				writer = std::make_unique<Mp4Writer>(target, eye.device(), size, soundRate);
			}

			bool picture(double at, double lasts) override
			{
				return tries([&]
				{
					eye.look();
					winrt::com_ptr<ID3D11Texture2D> canvas;
					UINT slice = 0;
					if (const auto sample = writer->blank(canvas, slice)) // else the encoder is late: the one before lasts longer
					{
						eye.draw(canvas.get(), slice, size);
						writer->picture(sample.get(), at, lasts);
					}
				});
			}
			bool sound(const std::int16_t *frames, int count) override
			{
				return tries([&] { writer->sound(frames, count); });
			}
			bool finish() override
			{
				const bool ended = tries([&] { writer->finish(); });
				writer.reset(); // the file is closed
				if (ended)
					Mp4Whole::make(file);
				return ended;
			}

		private:
			template <typename Work>
			bool tries(Work work)
			{
				try
				{
					work();
					return true;
				}
				catch (...)
				{
					return false;
				}
			}
			System system; // first here, last gone
			const std::filesystem::path file;
			WindowEye eye;
			PictureSize size;
			std::unique_ptr<Mp4Writer> writer;
		};
	}

	bool WindowFilm::possible() { return makesFilms() && WindowEye::possible(); }

	std::unique_ptr<WindowFilm> WindowFilm::open(void *window, const std::filesystem::path &target, int soundRate, std::string &why)
	{
		if (!makesFilms())
		{
			why = "This Windows comes without what makes films: its Media Feature Pack adds it.";
			return nullptr;
		}
		try
		{
			return std::make_unique<WindowsFilm>(static_cast<HWND>(window), target, soundRate);
		}
		catch (const winrt::hresult_error &error)
		{
			why = "Windows could not film the window: " + winrt::to_string(error.message());
		}
		catch (...)
		{
			why = "Windows could not film the window.";
		}
		return nullptr;
	}
}
