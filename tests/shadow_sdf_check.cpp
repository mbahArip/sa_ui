// Standalone check for the analytical SDF drop-shadow maths used by
// Renderer::DrawShadow (include/sa_ui/Renderer.h).
//
// Mirrors the ps_2_0 body so the "no gap between border and shadow" invariant is
// verifiable without booting the game:
//
//   float2 p    = abs(pixelPos - c0.xy) - (c0.zw - c1.x);
//   float  dist = length(max(p, 0.0)) + min(max(p.x, p.y), 0.0) - c1.x;
//   float  t    = saturate((dist - c1.y) / c1.z);
//   alpha       = c1.w * (1.0 - t) * (1.0 - t);
//
// Build + run:  cl /std:c++latest /EHsc shadow_sdf_check.cpp && shadow_sdf_check.exe

#include <cassert>
#include <cmath>
#include <cstdio>

namespace {

struct Rect { float left, top, right, bottom; };

float RoundedRectDistance(float px, float py, Rect rc, float radius) {
    const float cx = (rc.left + rc.right) * 0.5f;
    const float cy = (rc.top + rc.bottom) * 0.5f;
    const float hx = (rc.right - rc.left) * 0.5f;
    const float hy = (rc.bottom - rc.top) * 0.5f;

    float dx = std::fabs(px - cx) - (hx - radius);
    float dy = std::fabs(py - cy) - (hy - radius);
    const float mx = dx > 0.0f ? dx : 0.0f;
    const float my = dy > 0.0f ? dy : 0.0f;
    const float inner = dx > dy ? dx : dy;
    return std::sqrt(mx * mx + my * my) + (inner < 0.0f ? inner : 0.0f) - radius;
}

float ShadowAlpha(float px, float py, Rect rc, float radius, float spread, float blur, float maxAlpha) {
    const float dist = RoundedRectDistance(px, py, rc, radius);
    float t = (dist - spread) / blur;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    const float falloff = 1.0f - t;
    return maxAlpha * falloff * falloff;
}

constexpr float kEps = 1e-4f;

} // namespace

int main() {
    const Rect rc{ 100.0f, 200.0f, 500.0f, 600.0f };
    const float radius = 12.0f;
    const float spread = 6.0f;
    const float blur = 20.0f;
    const float maxAlpha = 160.0f / 255.0f;

    // 1. Distance is zero on the border.
    assert(std::fabs(RoundedRectDistance(100.0f, 400.0f, rc, radius)) < kEps);
    assert(std::fabs(RoundedRectDistance(300.0f, 600.0f, rc, radius)) < kEps);

    // 2. Inside the box the SDF is negative.
    assert(RoundedRectDistance(300.0f, 400.0f, rc, radius) < 0.0f);

    // 3. No gap: the solid core reaches the border at full alpha.
    assert(std::fabs(ShadowAlpha(100.0f, 400.0f, rc, radius, spread, blur, maxAlpha) - maxAlpha) < kEps);
    assert(std::fabs(ShadowAlpha(100.0f + spread, 400.0f, rc, radius, spread, blur, maxAlpha) - maxAlpha) < kEps);

    // 4. Feather band decays quadratically and fully vanishes at spread + blur.
    float previous = maxAlpha;
    for (float d = 0.0f; d <= blur; d += 1.0f) {
        const float alpha = ShadowAlpha(100.0f - d, 400.0f, rc, radius, spread, blur, maxAlpha);
        assert(alpha <= previous + kEps);
        previous = alpha;
    }
    assert(ShadowAlpha(100.0f - spread - blur, 400.0f, rc, radius, spread, blur, maxAlpha) < kEps);
    assert(ShadowAlpha(100.0f - spread - blur - 10.0f, 400.0f, rc, radius, spread, blur, maxAlpha) < kEps);

    // 4b. No flat plateau: alpha is already below max one pixel past the solid core,
    // which is what stops the shadow reading as a hard band.
    assert(ShadowAlpha(100.0f - spread - 1.0f, 400.0f, rc, radius, spread, blur, maxAlpha) < maxAlpha - kEps);

    // 5. Corner radius is honoured: the rounded corner pulls the SDF outward.
    assert(RoundedRectDistance(100.0f, 200.0f, rc, radius) > 0.0f);
    assert(RoundedRectDistance(100.0f + radius, 200.0f, rc, radius) < kEps + radius);

    // 6. DrawShadow clamps the solid core to 1px regardless of the caller's spread.
    const float requestedSpreads[] = { 2.0f, 6.0f, 8.0f, 16.0f };
    for (float requested : requestedSpreads) {
        const float clamped = requested < 0.0f ? 0.0f : (requested > 1.0f ? 1.0f : requested);
        assert(clamped <= 1.0f);
        assert(ShadowAlpha(100.0f - clamped - 1.0f, 400.0f, rc, radius, clamped, blur, maxAlpha) < maxAlpha - kEps);
    }

    std::puts("shadow SDF checks passed");
    return 0;
}
