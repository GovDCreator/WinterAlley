#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <string>

class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    void listener(const glm::vec3& eye, const glm::vec3& front);
    void startFire(const glm::vec3& position);
    void play(const std::string& file);
    void playAt(const std::string& file, const glm::vec3& position);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
