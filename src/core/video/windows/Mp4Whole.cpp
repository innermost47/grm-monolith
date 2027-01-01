// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/windows/Mp4Whole.h"
#include <system_error>
#include <vector>
#include "core/video/windows/WindowsMedia.h"

namespace instrument
{
	namespace
	{
		void passOn(const std::filesystem::path &from, const std::filesystem::path &to)
		{
			winrt::com_ptr<IMFAttributes> plain, wishes;
			winrt::check_hresult(MFCreateAttributes(plain.put(), 1));
			winrt::check_hresult(plain->SetUINT32(MF_READWRITE_DISABLE_CONVERTERS, TRUE));
			winrt::com_ptr<IMFSourceReader> reader;
			winrt::check_hresult(MFCreateSourceReaderFromURL(from.c_str(), plain.get(), reader.put()));
			winrt::check_hresult(MFCreateAttributes(wishes.put(), 3));
			winrt::check_hresult(wishes->SetUINT32(MF_READWRITE_DISABLE_CONVERTERS, TRUE));
			winrt::check_hresult(wishes->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE));
			winrt::check_hresult(wishes->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_MPEG4));
			winrt::com_ptr<IMFSinkWriter> writer;
			winrt::check_hresult(MFCreateSinkWriterFromURL(to.c_str(), nullptr, wishes.get(), writer.put()));
			std::vector<DWORD> places;
			for (DWORD i = 0;; ++i)
			{
				winrt::com_ptr<IMFMediaType> type;
				const auto found = reader->GetNativeMediaType(i, 0, type.put());
				if (found == MF_E_INVALIDSTREAMNUMBER)
					break;
				winrt::check_hresult(found);
				DWORD place = 0;
				winrt::check_hresult(writer->AddStream(type.get(), &place));
				winrt::check_hresult(writer->SetInputMediaType(place, type.get(), nullptr));
				places.push_back(place);
			}
			winrt::check_hresult(writer->BeginWriting());
			for (std::size_t open = places.size(); open > 0;)
			{
				DWORD stream = 0, flags = 0;
				LONGLONG at = 0;
				winrt::com_ptr<IMFSample> sample;
				winrt::check_hresult(reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_ANY_STREAM), 0, &stream, &flags, &at, sample.put()));
				if (flags & MF_SOURCE_READERF_ERROR)
					winrt::throw_hresult(E_FAIL);
				if (sample != nullptr)
					winrt::check_hresult(writer->WriteSample(places.at(stream), sample.get()));
				if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
					--open;
			}
			winrt::check_hresult(writer->Finalize());
		}
	}

	bool Mp4Whole::make(const std::filesystem::path &film)
	{
		auto whole = film;
		whole.replace_filename(L"." + film.stem().wstring() + L" ending.mp4");
		std::error_code none;
		if (std::filesystem::space(film.parent_path(), none).available < 2 * std::filesystem::file_size(film, none))
			return false; // it needs the room of a second one for a moment
		try
		{
			passOn(film, whole);
			if (MoveFileExW(whole.c_str(), film.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
				return true;
		}
		catch (...)
		{
		}
		std::filesystem::remove(whole, none);
		return false;
	}
}
