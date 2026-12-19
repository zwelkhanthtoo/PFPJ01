#include "Audio.h"

#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <xaudio2.h>
#include <wrl/client.h>

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "xaudio2.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

using Microsoft::WRL::ComPtr;

namespace {
	constexpr int kSfxVoices = 12;

	WAVEFORMATEX PcmFormat()
	{
		WAVEFORMATEX fmt{};
		fmt.wFormatTag = WAVE_FORMAT_PCM;
		fmt.nChannels = 2;
		fmt.nSamplesPerSec = 44100;
		fmt.wBitsPerSample = 16;
		fmt.nBlockAlign = 4;
		fmt.nAvgBytesPerSec = 44100 * 4;
		fmt.cbSize = 0;
		return fmt;
	}

	bool DecodeMp3(const char* path, std::vector<BYTE>& pcm, const std::atomic<bool>& stop)
	{
		wchar_t wide[MAX_PATH]{};
		wchar_t full[MAX_PATH]{};
		if (MultiByteToWideChar(CP_ACP, 0, path, -1, wide, MAX_PATH) <= 0) {
			return false;
		}
		if (GetFullPathNameW(wide, MAX_PATH, full, nullptr) == 0) {
			return false;
		}

		ComPtr<IMFSourceReader> reader;
		if (FAILED(MFCreateSourceReaderFromURL(full, nullptr, reader.GetAddressOf()))) {
			return false;
		}

		ComPtr<IMFMediaType> outType;
		if (FAILED(MFCreateMediaType(outType.GetAddressOf()))) {
			return false;
		}
		outType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
		outType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
		outType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2);
		outType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 44100);
		outType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
		outType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
		outType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 44100 * 4);
		if (FAILED(reader->SetCurrentMediaType(
			static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
			nullptr,
			outType.Get()))) {
			return false;
		}

		while (!stop) {
			DWORD flags = 0;
			ComPtr<IMFSample> sample;
			HRESULT hr = reader->ReadSample(
				static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM),
				0,
				nullptr,
				&flags,
				nullptr,
				sample.GetAddressOf());
			if (FAILED(hr)) {
				return false;
			}
			if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
				break;
			}
			if (!sample) {
				continue;
			}
			ComPtr<IMFMediaBuffer> buffer;
			if (FAILED(sample->ConvertToContiguousBuffer(buffer.GetAddressOf()))) {
				continue;
			}
			BYTE* data = nullptr;
			DWORD current = 0;
			if (FAILED(buffer->Lock(&data, nullptr, &current)) || !data || current == 0) {
				continue;
			}
			pcm.insert(pcm.end(), data, data + current);
			buffer->Unlock();
		}
		return !pcm.empty();
	}

	void Submit(IXAudio2SourceVoice* voice, const std::vector<BYTE>& pcm, bool loop, float volume, float pitch)
	{
		if (!voice || pcm.empty()) {
			return;
		}
		if (pitch < 0.5f) {
			pitch = 0.5f;
		}
		if (pitch > 2.0f) {
			pitch = 2.0f;
		}
		voice->Stop(0);
		voice->FlushSourceBuffers();
		voice->SetVolume(volume);
		voice->SetFrequencyRatio(pitch);
		XAUDIO2_BUFFER buffer{};
		buffer.AudioBytes = static_cast<UINT32>(pcm.size());
		buffer.pAudioData = pcm.data();
		buffer.Flags = XAUDIO2_END_OF_STREAM;
		buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
		if (SUCCEEDED(voice->SubmitSourceBuffer(&buffer))) {
			voice->Start(0);
		}
	}
}

struct Audio::Impl {
	bool ready = false;
	bool comStarted = false;
	bool mfStarted = false;
	bool paused = false;
	std::string musicPath;
	ComPtr<IXAudio2> engine;
	IXAudio2MasteringVoice* master = nullptr;
	IXAudio2SourceVoice* music = nullptr;
	struct Bed {
		IXAudio2SourceVoice* voice = nullptr;
		std::string path;
		bool active = false;
	};

	IXAudio2SourceVoice* ambient = nullptr;
	IXAudio2SourceVoice* sfx[kSfxVoices]{};
	std::string sfxPath[kSfxVoices];
	int sfxNext = 0;
	std::unordered_map<std::string, Bed> beds;
	std::unordered_map<std::string, std::vector<BYTE>> clips;

	// clips, queue and decoding are shared with the worker. Clips are never erased while it runs,
	// so a pointer into the map stays valid after the lock is released.
	std::mutex mutex;
	std::condition_variable decoded;
	std::deque<std::string> queue;
	std::string decoding;
	std::atomic<bool> stop = false;
	std::thread worker;

	const std::vector<BYTE>* Load(const char* path)
	{
		if (!path || !path[0]) {
			return nullptr;
		}
		{
			std::unique_lock<std::mutex> lock(mutex);
			decoded.wait(lock, [&] { return decoding != path; });
			auto found = clips.find(path);
			if (found != clips.end()) {
				return found->second.empty() ? nullptr : &found->second;
			}
			std::erase(queue, path);
		}
		// Not started by the worker yet: decode it here. A failed clip is stored empty.
		std::vector<BYTE> pcm;
		if (!DecodeMp3(path, pcm, stop)) {
			pcm.clear();
		}
		std::lock_guard<std::mutex> lock(mutex);
		auto placed = clips.emplace(path, std::move(pcm));
		return placed.first->second.empty() ? nullptr : &placed.first->second;
	}

	void DecodeQueue()
	{
		const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
		while (!stop) {
			std::string path;
			{
				std::lock_guard<std::mutex> lock(mutex);
				if (queue.empty()) {
					break;
				}
				path = queue.front();
				queue.pop_front();
				decoding = path;
			}
			std::vector<BYTE> pcm;
			if (!DecodeMp3(path.c_str(), pcm, stop)) {
				pcm.clear();
			}
			{
				std::lock_guard<std::mutex> lock(mutex);
				clips.emplace(path, std::move(pcm));
				decoding.clear();
			}
			decoded.notify_all();
		}
		if (com) {
			CoUninitialize();
		}
	}

	void StopWorker()
	{
		stop = true;
		if (worker.joinable()) {
			worker.join();
		}
		queue.clear();
		stop = false;
	}

	IXAudio2SourceVoice* MakeVoice()
	{
		if (!engine) {
			return nullptr;
		}
		WAVEFORMATEX fmt = PcmFormat();
		IXAudio2SourceVoice* voice = nullptr;
		if (FAILED(engine->CreateSourceVoice(&voice, &fmt))) {
			return nullptr;
		}
		return voice;
	}

	void ReleaseVoices()
	{
		auto drop = [](IXAudio2SourceVoice*& voice) {
			if (!voice) {
				return;
			}
			voice->Stop(0);
			voice->FlushSourceBuffers();
			voice->DestroyVoice();
			voice = nullptr;
		};
		drop(music);
		drop(ambient);
		for (auto& item : beds) {
			drop(item.second.voice);
			item.second.active = false;
		}
		for (int i = 0; i < kSfxVoices; ++i) {
			drop(sfx[i]);
			sfxPath[i].clear();
		}
		if (master) {
			master->DestroyVoice();
			master = nullptr;
		}
	}
};

Audio& Audio::Get()
{
	static Audio audio;
	return audio;
}

bool Audio::Init()
{
	if (m_impl && m_impl->ready) {
		return true;
	}
	if (!m_impl) {
		m_impl = new Impl();
	}
	Impl& impl = *m_impl;

	HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	impl.comStarted = com == S_OK || com == S_FALSE;
	if (FAILED(com) && com != RPC_E_CHANGED_MODE) {
		return false;
	}
	if (FAILED(MFStartup(MF_VERSION))) {
		return false;
	}
	impl.mfStarted = true;
	if (FAILED(XAudio2Create(impl.engine.GetAddressOf(), 0, XAUDIO2_DEFAULT_PROCESSOR))) {
		return false;
	}
	if (FAILED(impl.engine->CreateMasteringVoice(&impl.master))) {
		return false;
	}
	impl.music = impl.MakeVoice();
	impl.ambient = impl.MakeVoice();
	for (int i = 0; i < kSfxVoices; ++i) {
		impl.sfx[i] = impl.MakeVoice();
	}
	impl.ready = impl.music && impl.ambient && impl.sfx[0];
	return impl.ready;
}

void Audio::PreloadAll()
{
	if (!m_impl || !m_impl->ready || m_impl->worker.joinable()) {
		return;
	}
	// Order matters: the title needs its music first, then the dojo.
	m_impl->queue = {
		AudioPath::Title,
		AudioPath::UiOk,
		AudioPath::Dojo,
		AudioPath::Fire,
		AudioPath::UiMove,
		AudioPath::UiBack,
		AudioPath::StepQuiet,
		AudioPath::StepCrouch,
		AudioPath::StepGuard,
		AudioPath::Creak,
		AudioPath::Cloth,
		AudioPath::FusumaOpen,
		AudioPath::FusumaClose,
		AudioPath::Hyoshigi,
		AudioPath::Bell,
		AudioPath::Koto,
	};
	m_impl->worker = std::thread([impl = m_impl] { impl->DecodeQueue(); });
}

void Audio::Shutdown()
{
	if (!m_impl) {
		return;
	}
	m_impl->StopWorker();
	m_impl->ReleaseVoices();
	m_impl->engine.Reset();
	m_impl->clips.clear();
	if (m_impl->mfStarted) {
		MFShutdown();
		m_impl->mfStarted = false;
	}
	if (m_impl->comStarted) {
		CoUninitialize();
		m_impl->comStarted = false;
	}
	m_impl->ready = false;
	m_impl->paused = false;
	m_impl->musicPath.clear();
}

void Audio::PlayMusic(const char* path, float volume)
{
	if (!m_impl || !m_impl->ready || !m_impl->music || !path) {
		return;
	}
	if (m_impl->musicPath == path) {
		m_impl->music->SetVolume(volume);
		if (!m_impl->paused) {
			m_impl->music->Start(0);
		}
		return;
	}
	const std::vector<BYTE>* clip = m_impl->Load(path);
	if (!clip) {
		return;
	}
	m_impl->musicPath = path;
	Submit(m_impl->music, *clip, true, volume, 1.0f);
	if (m_impl->paused) {
		m_impl->music->Stop(0);
	}
}

void Audio::StopMusic()
{
	if (!m_impl || !m_impl->music) {
		return;
	}
	m_impl->music->Stop(0);
	m_impl->music->FlushSourceBuffers();
	m_impl->musicPath.clear();
}

void Audio::SetPaused(bool paused)
{
	if (!m_impl || !m_impl->ready || m_impl->paused == paused) {
		return;
	}
	m_impl->paused = paused;
	auto apply = [&](IXAudio2SourceVoice* voice) {
		if (!voice) {
			return;
		}
		if (paused) {
			voice->Stop(0);
		}
		else {
			voice->Start(0);
		}
	};
	apply(m_impl->music);
	apply(m_impl->ambient);
	for (auto& item : m_impl->beds) {
		if (!item.second.voice || !item.second.active) {
			continue;
		}
		apply(item.second.voice);
	}
}

void Audio::Play(const char* path, float volume, float pitch)
{
	if (!m_impl || !m_impl->ready || !path) {
		return;
	}
	const std::vector<BYTE>* clip = m_impl->Load(path);
	if (!clip) {
		return;
	}

	int existing = -1;
	int freeVoice = -1;
	for (int i = 0; i < kSfxVoices; ++i) {
		if (!m_impl->sfx[i]) {
			continue;
		}
		if (existing < 0 && m_impl->sfxPath[i] == path) {
			existing = i;
		}
		if (freeVoice < 0) {
			XAUDIO2_VOICE_STATE state{};
			m_impl->sfx[i]->GetState(&state);
			if (state.BuffersQueued == 0) {
				freeVoice = i;
			}
		}
	}

	int index = existing >= 0 ? existing : freeVoice;
	if (index < 0) {
		return;
	}
	m_impl->sfxPath[index] = path;
	Submit(m_impl->sfx[index], *clip, false, volume, pitch);
	m_impl->sfxNext = (index + 1) % kSfxVoices;
}

bool Audio::PlayIfIdle(const char* path, float volume, float pitch)
{
	if (!m_impl || !m_impl->ready || !path) {
		return false;
	}
	for (int i = 0; i < kSfxVoices; ++i) {
		if (!m_impl->sfx[i] || m_impl->sfxPath[i] != path) {
			continue;
		}
		XAUDIO2_VOICE_STATE state{};
		m_impl->sfx[i]->GetState(&state);
		if (state.BuffersQueued > 0) {
			return false;
		}
	}
	Play(path, volume, pitch);
	return true;
}

void Audio::SetBed(const char* name, const char* path, float volume, float pitch)
{
	if (!m_impl || !m_impl->ready || !name || !path) {
		return;
	}
	Impl::Bed& bed = m_impl->beds[name];
	if (!bed.voice) {
		bed.voice = m_impl->MakeVoice();
	}
	if (!bed.voice) {
		return;
	}
	if (bed.active && bed.path == path) {
		bed.voice->SetVolume(volume);
		bed.voice->SetFrequencyRatio(pitch < 0.5f ? 0.5f : (pitch > 2.0f ? 2.0f : pitch));
		return;
	}
	const std::vector<BYTE>* clip = m_impl->Load(path);
	if (!clip) {
		return;
	}
	bed.path = path;
	bed.active = true;
	Submit(bed.voice, *clip, true, volume, pitch);
	if (m_impl->paused) {
		bed.voice->Stop(0);
	}
}

void Audio::ClearBed(const char* name)
{
	if (!m_impl || !name) {
		return;
	}
	auto found = m_impl->beds.find(name);
	if (found == m_impl->beds.end() || !found->second.active || !found->second.voice) {
		return;
	}
	found->second.voice->Stop(0);
	found->second.voice->FlushSourceBuffers();
	found->second.active = false;
	found->second.path.clear();
}

void Audio::StartAmbient(const char* path, float volume)
{
	if (!m_impl || !m_impl->ready || !m_impl->ambient) {
		return;
	}
	const std::vector<BYTE>* clip = m_impl->Load(path);
	if (!clip) {
		return;
	}
	Submit(m_impl->ambient, *clip, true, volume, 1.0f);
	if (m_impl->paused) {
		m_impl->ambient->Stop(0);
	}
}

void Audio::StopAmbient()
{
	if (!m_impl || !m_impl->ambient) {
		return;
	}
	m_impl->ambient->Stop(0);
	m_impl->ambient->FlushSourceBuffers();
}
