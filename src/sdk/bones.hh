#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

enum class Bones : uint8_t {
    Bip01,
    Pelvis,
    Spine,
    Spine1,
    Spine2,
    Spine3,
    Neck,
    L_Clavicle,
    L_UpperArm,
    L_Forearm,
    L_Hand,
    R_Clavicle,
    R_UpperArm,
    R_Forearm,
    R_Hand,
    R_Thigh,
    R_Calf,
    R_Foot,
    L_Thigh,
    L_Calf,
    L_Foot,
    Head,
};

inline constexpr size_t body_bone_count = std::to_underlying(Bones::Head) + 1;
