#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include "audio/Audio.h"
#include "core/Paths.h"
#include <iostream>
#include <array>

struct Audio::Impl {
    ma_engine engine{};
    ma_sound fire{};
    struct Voice { ma_sound sound{}; bool ready = false; };
    std::array<Voice, 16> voices{};
    bool ready = false, fireReady = false;
    ~Impl() {
        for (auto& v : voices) if (v.ready) ma_sound_uninit(&v.sound);
        if (fireReady) ma_sound_uninit(&fire);
        if (ready) ma_engine_uninit(&engine);
    }
};
Audio::Audio() : impl_(std::make_unique<Impl>()) {
    impl_->ready = ma_engine_init(nullptr, &impl_->engine) == MA_SUCCESS;
    if (!impl_->ready) std::cerr << "Audio unavailable; continuing silently.\n";
    else ma_engine_set_volume(&impl_->engine, 0.65f);
}
Audio::~Audio() = default;
void Audio::listener(const glm::vec3& eye, const glm::vec3& front) {
    if (!impl_->ready) return;
    ma_engine_listener_set_position(&impl_->engine, 0, eye.x, eye.y, eye.z);
    ma_engine_listener_set_direction(&impl_->engine, 0, front.x, front.y, front.z);
    ma_engine_listener_set_world_up(&impl_->engine, 0, 0, 1, 0);
}
void Audio::startFire(const glm::vec3& p) {
    if (!impl_->ready || impl_->fireReady) return;
    auto& s = impl_->fire;
    if (ma_sound_init_from_file(&impl_->engine, assetPath("sounds/fire.wav").c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, &s) != MA_SUCCESS) {
        std::cerr << "Could not load fire.wav\n"; return;
    }
    impl_->fireReady = true;
    ma_sound_set_position(&s, p.x, p.y, p.z);
    ma_sound_set_min_distance(&s, 1.5f);
    ma_sound_set_max_distance(&s, 18.0f);
    ma_sound_set_rolloff(&s, 1.8f);
    ma_sound_set_volume(&s, 0.5f);
    ma_sound_set_looping(&s, MA_TRUE);
    ma_sound_start(&s);
}
void Audio::play(const std::string& file) {
    if (impl_->ready && ma_engine_play_sound(&impl_->engine, assetPath("sounds/" + file).c_str(), nullptr) != MA_SUCCESS)
        std::cerr << "Could not play " << file << '\n';
}
void Audio::playAt(const std::string& file, const glm::vec3& p) {
    if (!impl_->ready) return;
    for (auto& v : impl_->voices) {
        if (v.ready && ma_sound_is_playing(&v.sound)) continue;
        if (v.ready) { ma_sound_uninit(&v.sound); v.ready = false; }
        if (ma_sound_init_from_file(&impl_->engine, assetPath("sounds/" + file).c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, &v.sound) != MA_SUCCESS) return;
        v.ready = true;
        ma_sound_set_position(&v.sound, p.x, p.y, p.z);
        ma_sound_set_min_distance(&v.sound, 2.0f);
        ma_sound_set_max_distance(&v.sound, 60.0f);
        ma_sound_set_volume(&v.sound, 0.7f);
        ma_sound_start(&v.sound);
        return;
    }
}
