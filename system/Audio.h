#pragma once

namespace AudioPath {
	inline constexpr const char* Title = "assets/audio/bgm/title.mp3";
	inline constexpr const char* Dojo = "assets/audio/bgm/dojo.mp3";
	inline constexpr const char* StepQuiet = "assets/audio/sfx/step_quiet.mp3";
	inline constexpr const char* StepCrouch = "assets/audio/sfx/step_crouch.mp3";
	inline constexpr const char* StepGuard = "assets/audio/sfx/step_guard.mp3";
	inline constexpr const char* Creak = "assets/audio/sfx/creak.mp3";
	inline constexpr const char* Cloth = "assets/audio/sfx/cloth.mp3";
	inline constexpr const char* FusumaOpen = "assets/audio/sfx/fusuma_open.mp3";
	inline constexpr const char* FusumaClose = "assets/audio/sfx/fusuma_close.mp3";
	inline constexpr const char* Hyoshigi = "assets/audio/sfx/hyoshigi.mp3";
	inline constexpr const char* Bell = "assets/audio/sfx/bell.mp3";
	inline constexpr const char* Koto = "assets/audio/sfx/koto.mp3";
	inline constexpr const char* UiMove = "assets/audio/sfx/ui_move.mp3";
	inline constexpr const char* UiOk = "assets/audio/sfx/ui_ok.mp3";
	inline constexpr const char* UiBack = "assets/audio/sfx/ui_back.mp3";
	inline constexpr const char* Fire = "assets/audio/sfx/fire.mp3";
}

class Audio {
public:
	static Audio& Get();

	bool Init();
	void Shutdown();

	// Decodes every clip on a worker thread. A clip that is needed sooner is waited for.
	void PreloadAll();

	void PlayMusic(const char* path, float volume = 0.32f);
	void StopMusic();
	void SetPaused(bool paused);

	void Play(const char* path, float volume = 1.0f, float pitch = 1.0f);
	bool PlayIfIdle(const char* path, float volume = 1.0f, float pitch = 1.0f);
	void SetBed(const char* name, const char* path, float volume, float pitch = 1.0f);
	void ClearBed(const char* name);
	void StartAmbient(const char* path, float volume);
	void StopAmbient();

private:
	Audio() = default;
	struct Impl;
	Impl* m_impl = nullptr;
};
