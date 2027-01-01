// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/video/windows/Mp4Writer.h"
#include <algorithm>
#include <codecapi.h>
#include <cstring>
#include "core/video/VideoConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr DWORD FIRST_BLANKS = 4, MOST_BLANKS = 16;
		constexpr DWORD CHANNELS = 2, FRAME = CHANNELS * sizeof(std::int16_t); // bytes

		LONGLONG ticks(double seconds) { return static_cast<LONGLONG>(seconds * video::TICKS + 0.5); }

		winrt::com_ptr<IMFMediaType> pictureType(const GUID &kind, PictureSize size)
		{
			winrt::com_ptr<IMFMediaType> type;
			winrt::check_hresult(MFCreateMediaType(type.put()));
			winrt::check_hresult(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video));
			winrt::check_hresult(type->SetGUID(MF_MT_SUBTYPE, kind));
			winrt::check_hresult(type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive));
			winrt::check_hresult(MFSetAttributeSize(type.get(), MF_MT_FRAME_SIZE, static_cast<UINT32>(size.width), static_cast<UINT32>(size.height)));
			winrt::check_hresult(MFSetAttributeRatio(type.get(), MF_MT_FRAME_RATE, video::PICTURES, 1));
			winrt::check_hresult(MFSetAttributeRatio(type.get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1));
			winrt::check_hresult(type->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709));
			winrt::check_hresult(type->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709));
			winrt::check_hresult(type->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709));
			winrt::check_hresult(type->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235));
			return type;
		}

		winrt::com_ptr<IMFMediaType> soundType(const GUID &kind, int rate)
		{
			winrt::com_ptr<IMFMediaType> type;
			winrt::check_hresult(MFCreateMediaType(type.put()));
			winrt::check_hresult(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio));
			winrt::check_hresult(type->SetGUID(MF_MT_SUBTYPE, kind));
			winrt::check_hresult(type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, CHANNELS));
			winrt::check_hresult(type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, static_cast<UINT32>(rate)));
			winrt::check_hresult(type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16));
			return type;
		}
	}

	Mp4Writer::Mp4Writer(const std::filesystem::path &target, ID3D11Device *card, PictureSize size, int soundRate) : rate(soundRate)
	{
		UINT token = 0;
		winrt::check_hresult(MFCreateDXGIDeviceManager(&token, manager.put()));
		winrt::check_hresult(manager->ResetDevice(card, token));

		winrt::com_ptr<IMFAttributes> wishes;
		winrt::check_hresult(MFCreateAttributes(wishes.put(), 4));
		winrt::check_hresult(wishes->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE));
		winrt::check_hresult(wishes->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE));
		winrt::check_hresult(wishes->SetUnknown(MF_SINK_WRITER_D3D_MANAGER, manager.get()));
		winrt::check_hresult(wishes->SetGUID(MF_TRANSCODE_CONTAINERTYPE, MFTranscodeContainerType_FMPEG4));
		winrt::check_hresult(MFCreateSinkWriterFromURL(target.c_str(), nullptr, wishes.get(), writer.put()));

		const double bits = video::BITS * size.width * size.height * video::PICTURES;
		const auto film = pictureType(MFVideoFormat_H264, size);
		winrt::check_hresult(film->SetUINT32(MF_MT_AVG_BITRATE, static_cast<UINT32>(std::max<double>(video::LEAST_BITS, bits))));
		winrt::check_hresult(film->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High));
		winrt::check_hresult(writer->AddStream(film.get(), &pictures));
		const auto drawn = pictureType(MFVideoFormat_NV12, size);
		winrt::check_hresult(writer->SetInputMediaType(pictures, drawn.get(), nullptr));

		const auto aac = soundType(MFAudioFormat_AAC, rate);
		winrt::check_hresult(aac->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, video::SOUND_BYTES));
		winrt::check_hresult(writer->AddStream(aac.get(), &sounds));
		const auto pcm = soundType(MFAudioFormat_PCM, rate);
		winrt::check_hresult(pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, FRAME));
		winrt::check_hresult(pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, static_cast<UINT32>(rate) * FRAME));
		winrt::check_hresult(writer->SetInputMediaType(sounds, pcm.get(), nullptr));

		winrt::check_hresult(MFCreateVideoSampleAllocatorEx(IID_PPV_ARGS(blanks.put())));
		winrt::check_hresult(blanks->SetDirectXManager(manager.get()));
		winrt::com_ptr<IMFAttributes> use;
		winrt::check_hresult(MFCreateAttributes(use.put(), 1));
		winrt::check_hresult(use->SetUINT32(MF_SA_D3D11_BINDFLAGS, D3D11_BIND_RENDER_TARGET));
		winrt::check_hresult(blanks->InitializeSampleAllocatorEx(FIRST_BLANKS, MOST_BLANKS, use.get(), drawn.get()));
		winrt::check_hresult(writer->BeginWriting());
	}

	winrt::com_ptr<IMFSample> Mp4Writer::blank(winrt::com_ptr<ID3D11Texture2D> &canvas, UINT &slice)
	{
		winrt::com_ptr<IMFSample> sample;
		const auto given = blanks->AllocateSample(sample.put());
		if (given == MF_E_SAMPLEALLOCATOR_EMPTY)
			return nullptr;
		winrt::check_hresult(given);
		winrt::com_ptr<IMFMediaBuffer> buffer;
		winrt::check_hresult(sample->GetBufferByIndex(0, buffer.put()));
		const auto surface = buffer.as<IMFDXGIBuffer>();
		canvas = nullptr;
		winrt::check_hresult(surface->GetResource(IID_PPV_ARGS(canvas.put())));
		winrt::check_hresult(surface->GetSubresourceIndex(&slice));
		DWORD full = 0;
		winrt::check_hresult(buffer->GetMaxLength(&full));
		winrt::check_hresult(buffer->SetCurrentLength(full));
		return sample;
	}

	void Mp4Writer::picture(IMFSample *drawn, double at, double lasts)
	{
		winrt::check_hresult(drawn->SetSampleTime(ticks(at)));
		winrt::check_hresult(drawn->SetSampleDuration(ticks(lasts)));
		winrt::check_hresult(writer->WriteSample(pictures, drawn));
	}

	void Mp4Writer::sound(const std::int16_t *frames, int count)
	{
		const auto bytes = static_cast<DWORD>(count) * FRAME;
		winrt::com_ptr<IMFMediaBuffer> buffer;
		winrt::check_hresult(MFCreateMemoryBuffer(bytes, buffer.put()));
		BYTE *into = nullptr;
		winrt::check_hresult(buffer->Lock(&into, nullptr, nullptr));
		std::memcpy(into, frames, bytes);
		winrt::check_hresult(buffer->Unlock());
		winrt::check_hresult(buffer->SetCurrentLength(bytes));
		winrt::com_ptr<IMFSample> sample;
		winrt::check_hresult(MFCreateSample(sample.put()));
		winrt::check_hresult(sample->AddBuffer(buffer.get()));
		const auto from = ticks(static_cast<double>(heard) / rate);
		heard += count;
		winrt::check_hresult(sample->SetSampleTime(from));
		winrt::check_hresult(sample->SetSampleDuration(ticks(static_cast<double>(heard) / rate) - from));
		winrt::check_hresult(writer->WriteSample(sounds, sample.get()));
	}

	void Mp4Writer::finish() { winrt::check_hresult(writer->Finalize()); }
}
