#pragma once

#include <algorithm>

struct CameraClip {
    float nearPlane;
    float farPlane;

    static CameraClip forView(float distance, float radius) {
        // Model units are arbitrary. An absolute near limit can clip the entire model.
        const float d = std::max(distance, 1e-8f);
        return {d * 0.005f, std::max(d * 50.0f, (d + radius) * 2.0f)};
    }
};
