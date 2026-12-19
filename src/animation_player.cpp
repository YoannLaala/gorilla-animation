#include "animation_player.hpp"

#include <ozz/animation/runtime/animation.h>
#include <ozz/animation/runtime/blending_job.h>
#include <ozz/animation/runtime/local_to_model_job.h>
#include <ozz/animation/runtime/sampling_job.h>
#include <ozz/animation/runtime/skeleton.h>
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include <ozz/base/maths/soa_transform.h>
#include <ozz/base/maths/simd_math.h>
#include <ozz/base/span.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace Gorilla::Animation
{
    namespace
    {
        template<typename T>
        void load(const std::filesystem::path& path, T& data)
        {
            ozz::io::File file(path.string().c_str(), "rb");
            if (!file.opened())
                throw std::runtime_error("Could not open " + path.string());

            ozz::io::IArchive archive(&file);
            if (!archive.TestTag<T>())
                throw std::runtime_error("Unexpected animation archive tag in " + path.string());
            archive >> data;
        }

        float ratio(float elapsed, float duration)
        {
            const float time = std::fmod(elapsed, duration);
            return (time < 0 ? time + duration : time) / duration;
        }
    }

    struct AnimationPlayer::State
    {
        ozz::animation::Skeleton skeleton;
        ozz::animation::Animation first_clip;
        ozz::animation::Animation second_clip;
        ozz::animation::SamplingJob::Context first_context;
        ozz::animation::SamplingJob::Context second_context;
        std::vector<ozz::math::SoaTransform> first_pose;
        std::vector<ozz::math::SoaTransform> second_pose;
        std::vector<ozz::math::SoaTransform> pose;
        std::vector<ozz::math::Float4x4> model;
        std::vector<JointMatrix> matrices;
    };

    AnimationPlayer::AnimationPlayer(const std::filesystem::path& skeleton, const std::filesystem::path& first,
                                     const std::filesystem::path& second)
        : m_state(std::make_unique<State>())
    {
        auto& state = *m_state;
        load(skeleton, state.skeleton);
        load(first, state.first_clip);
        load(second, state.second_clip);
        const int joints = state.skeleton.num_joints();
        const int soa_joints = state.skeleton.num_soa_joints();
        if (joints == 0 || state.first_clip.num_tracks() != joints || state.second_clip.num_tracks() != joints
            || !(state.first_clip.duration() > 0) || !(state.second_clip.duration() > 0))
            throw std::runtime_error("Animation clips do not match the skeleton");

        state.first_context.Resize(joints);
        state.second_context.Resize(joints);
        state.first_pose.resize(soa_joints);
        state.second_pose.resize(soa_joints);
        state.pose.resize(soa_joints);
        state.model.resize(joints);
        state.matrices.resize(joints);
    }

    AnimationPlayer::~AnimationPlayer() = default;

    std::span<const JointMatrix> AnimationPlayer::sample(float first_seconds, float second_seconds, float blend)
    {
        if (!std::isfinite(first_seconds) || !std::isfinite(second_seconds) || !std::isfinite(blend))
            throw std::invalid_argument("Non-finite animation time or weight");
        blend = std::clamp(blend, 0.0f, 1.0f);
        auto& state = *m_state;

        ozz::animation::SamplingJob first;
        first.animation = &state.first_clip;
        first.context = &state.first_context;
        first.ratio = ratio(first_seconds, state.first_clip.duration());
        first.output = ozz::make_span(state.first_pose);

        ozz::animation::SamplingJob second;
        second.animation = &state.second_clip;
        second.context = &state.second_context;
        second.ratio = ratio(second_seconds, state.second_clip.duration());
        second.output = ozz::make_span(state.second_pose);
        if (!first.Run() || !second.Run())
            throw std::runtime_error("Could not sample animation clips");

        ozz::animation::BlendingJob::Layer layers[2];
        layers[0].weight = 1.0f - blend;
        layers[0].transform = ozz::make_span(state.first_pose);
        layers[1].weight = blend;
        layers[1].transform = ozz::make_span(state.second_pose);
        ozz::animation::BlendingJob blend_job;
        blend_job.layers = ozz::make_span(layers);
        blend_job.rest_pose = state.skeleton.joint_rest_poses();
        blend_job.output = ozz::make_span(state.pose);
        if (!blend_job.Run())
            throw std::runtime_error("Could not blend animation poses");

        ozz::animation::LocalToModelJob model_job;
        model_job.skeleton = &state.skeleton;
        model_job.input = ozz::make_span(state.pose);
        model_job.output = ozz::make_span(state.model);
        if (!model_job.Run())
            throw std::runtime_error("Could not evaluate the animation hierarchy");

        for (size_t joint = 0; joint < state.model.size(); ++joint)
        {
            for (size_t column = 0; column < 4; ++column)
                ozz::math::StorePtrU(state.model[joint].cols[column], state.matrices[joint].data() + column * 4);
        }
        return state.matrices;
    }
}
