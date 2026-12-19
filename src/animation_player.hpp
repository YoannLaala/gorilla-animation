#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <span>

namespace Gorilla::Animation
{
    using JointMatrix = std::array<float, 16>;

    class AnimationPlayer
    {
    public:
        AnimationPlayer(const std::filesystem::path& skeleton, const std::filesystem::path& first,
                        const std::filesystem::path& second);
        ~AnimationPlayer();
        AnimationPlayer(const AnimationPlayer&) = delete;
        AnimationPlayer& operator=(const AnimationPlayer&) = delete;

        std::span<const JointMatrix> sample(float first_seconds, float second_seconds, float blend);

    private:
        struct State;
        std::unique_ptr<State> m_state;
    };
}
