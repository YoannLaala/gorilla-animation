#include "animation_player.hpp"

#include <cmath>
#include <iostream>

int main(int argc, char** argv)
{
    using namespace Gorilla::Animation;
    if (argc != 3 || std::string_view(argv[1]) != "blend")
        return 1;

    try
    {
        const std::filesystem::path fixtures = argv[2];
        AnimationPlayer player(fixtures / "skeleton.ozz", fixtures / "idle.ozz", fixtures / "walk.ozz");
        const auto pose = player.sample(0.5f, 0.5f, 0.5f);
        if (pose.size() != 2 || std::abs(pose[1][12] - 1.5f) > 0.015f
            || std::abs(pose[1][13] - 1.0f) > 0.015f)
            return 1;

        const auto looped = player.sample(1.5f, -0.5f, 0.5f);
        return std::abs(looped[0][12] - 1.5f) < 0.015f ? 0 : 1;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
