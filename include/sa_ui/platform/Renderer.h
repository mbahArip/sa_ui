#pragma once
#include <plugin.h>
#include "RenderWare.h"
#include "CRGBA.h"
#include "CRect.h"
#include "CVector2D.h"
#include "CSprite2d.h"
#include "common.h"
#include "Events.h"
#include <d3d9.h>
#include <vector>
#include <cmath>
#include <algorithm>

namespace sa_ui {
namespace platform {

class Renderer {
private:
    static inline std::vector<RECT> m_clipStack;
    static constexpr float kPi = 3.14159265358979323846f;

    // -------------------------------------------------------------
    // Analytical SDF drop shadow (ps_2_0)
    // -------------------------------------------------------------
    // One screen-space quad, rounded-rect distance evaluated per pixel.
    // Replaces the 8-pass TRISTRIP ribbon stack: 4 vertices instead of ~464,
    // no per-call heap allocation, and a solid core (dist <= spread) so the
    // shadow can never detach from the box border.
    struct ShadowVertex {
        float x, y, z, rhw;
        float u, v;
    };

    static constexpr DWORD kShadowFvf = D3DFVF_XYZRHW | D3DFVF_TEX1;

    // Source (fxc /T ps_2_0 /E main). Bytecode is embedded so the runtime needs
    // neither d3dcompiler nor a shader file.
    //
    //   c0 : boxCenter.xy, halfSize.xy
    //   c1 : radius, spread, blur, maxAlpha
    //   c2 : shadowColor.rgb, 1.0
    //
    //   float2 p    = abs(pixelPos - c0.xy) - (c0.zw - c1.x);
    //   float  dist = length(max(p, 0.0)) + min(max(p.x, p.y), 0.0) - c1.x;
    //   float  t    = saturate((dist - c1.y) / c1.z);
    //   return float4(c2.rgb, c1.w * (1.0 - t) * (1.0 - t));
    //
    // (1.0 - t)^2, not 1.0 - t^2: alpha starts falling on the very first pixel
    // outside the box and reaches zero with a flat tangent at spread + blur.
    // The old 1.0 - t^2 kept a flat plateau and then dropped with slope -2,
    // which is what read as a hard band around the card.
    alignas(4) static inline const BYTE kShadowShaderCode[] = {
        0, 2, 255, 255, 254, 255, 42, 0, 67, 84, 65, 66,
        28, 0, 0, 0, 121, 0, 0, 0, 0, 2, 255, 255,
        3, 0, 0, 0, 28, 0, 0, 0, 0, 1, 0, 0,
        114, 0, 0, 0, 88, 0, 0, 0, 2, 0, 0, 0,
        1, 0, 2, 0, 92, 0, 0, 0, 0, 0, 0, 0,
        108, 0, 0, 0, 2, 0, 1, 0, 1, 0, 6, 0,
        92, 0, 0, 0, 0, 0, 0, 0, 111, 0, 0, 0,
        2, 0, 2, 0, 1, 0, 10, 0, 92, 0, 0, 0,
        0, 0, 0, 0, 99, 48, 0, 171, 1, 0, 3, 0,
        1, 0, 4, 0, 1, 0, 0, 0, 0, 0, 0, 0,
        99, 49, 0, 99, 50, 0, 112, 115, 95, 50, 95, 48,
        0, 77, 105, 99, 114, 111, 115, 111, 102, 116, 32, 40,
        82, 41, 32, 72, 76, 83, 76, 32, 83, 104, 97, 100,
        101, 114, 32, 67, 111, 109, 112, 105, 108, 101, 114, 32,
        49, 48, 46, 49, 0, 171, 171, 171, 81, 0, 0, 5,
        3, 0, 15, 160, 0, 0, 0, 0, 0, 0, 128, 63,
        0, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 2,
        0, 0, 0, 128, 0, 0, 3, 176, 2, 0, 0, 3,
        0, 0, 3, 128, 0, 0, 228, 176, 0, 0, 228, 161,
        35, 0, 0, 2, 0, 0, 3, 128, 0, 0, 228, 128,
        1, 0, 0, 2, 1, 0, 8, 128, 1, 0, 0, 160,
        2, 0, 0, 3, 1, 0, 1, 128, 1, 0, 255, 129,
        0, 0, 170, 160, 2, 0, 0, 3, 1, 0, 2, 128,
        1, 0, 255, 129, 0, 0, 255, 160, 2, 0, 0, 3,
        0, 0, 3, 128, 0, 0, 228, 128, 1, 0, 228, 129,
        11, 0, 0, 3, 1, 0, 3, 128, 0, 0, 228, 128,
        3, 0, 0, 160, 11, 0, 0, 3, 1, 0, 4, 128,
        0, 0, 0, 128, 0, 0, 85, 128, 10, 0, 0, 3,
        0, 0, 1, 128, 1, 0, 170, 128, 3, 0, 0, 160,
        90, 0, 0, 4, 0, 0, 2, 128, 1, 0, 228, 128,
        1, 0, 228, 128, 3, 0, 0, 160, 7, 0, 0, 2,
        0, 0, 2, 128, 0, 0, 85, 128, 6, 0, 0, 2,
        0, 0, 2, 128, 0, 0, 85, 128, 2, 0, 0, 3,
        0, 0, 1, 128, 0, 0, 0, 128, 0, 0, 85, 128,
        2, 0, 0, 3, 0, 0, 1, 128, 0, 0, 0, 128,
        1, 0, 0, 161, 2, 0, 0, 3, 0, 0, 1, 128,
        0, 0, 0, 128, 1, 0, 85, 161, 6, 0, 0, 2,
        0, 0, 2, 128, 1, 0, 170, 160, 5, 0, 0, 3,
        0, 0, 17, 128, 0, 0, 85, 128, 0, 0, 0, 128,
        2, 0, 0, 3, 0, 0, 1, 128, 0, 0, 0, 129,
        3, 0, 85, 160, 5, 0, 0, 3, 0, 0, 1, 128,
        0, 0, 0, 128, 0, 0, 0, 128, 5, 0, 0, 3,
        0, 0, 8, 128, 0, 0, 0, 128, 1, 0, 255, 160,
        1, 0, 0, 2, 0, 0, 7, 128, 2, 0, 228, 160,
        1, 0, 0, 2, 0, 8, 15, 128, 0, 0, 228, 128,
        255, 255, 0, 0
    };

    alignas(4) static inline const BYTE kRoundShaderCode[] = {
        0, 2, 255, 255, 254, 255, 42, 0, 67, 84, 65, 66, 28, 0, 0, 0,
        121, 0, 0, 0, 0, 2, 255, 255, 3, 0, 0, 0, 28, 0, 0, 0,
        0, 1, 0, 0, 114, 0, 0, 0, 88, 0, 0, 0, 2, 0, 0, 0,
        1, 0, 2, 0, 92, 0, 0, 0, 0, 0, 0, 0, 108, 0, 0, 0,
        2, 0, 1, 0, 1, 0, 6, 0, 92, 0, 0, 0, 0, 0, 0, 0,
        111, 0, 0, 0, 2, 0, 2, 0, 1, 0, 10, 0, 92, 0, 0, 0,
        0, 0, 0, 0, 99, 48, 0, 171, 1, 0, 3, 0, 1, 0, 4, 0,
        1, 0, 0, 0, 0, 0, 0, 0, 99, 49, 0, 99, 50, 0, 112, 115,
        95, 50, 95, 48, 0, 77, 105, 99, 114, 111, 115, 111, 102, 116, 32, 40,
        82, 41, 32, 72, 76, 83, 76, 32, 83, 104, 97, 100, 101, 114, 32, 67,
        111, 109, 112, 105, 108, 101, 114, 32, 49, 48, 46, 49, 0, 171, 171, 171,
        81, 0, 0, 5, 3, 0, 15, 160, 0, 0, 0, 0, 0, 0, 0, 63,
        0, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 2, 0, 0, 0, 128,
        0, 0, 3, 176, 2, 0, 0, 3, 0, 0, 8, 128, 1, 0, 85, 161,
        1, 0, 0, 160, 11, 0, 0, 3, 1, 0, 8, 128, 0, 0, 255, 128,
        3, 0, 0, 160, 1, 0, 0, 2, 0, 0, 3, 128, 1, 0, 228, 160,
        2, 0, 0, 3, 1, 0, 1, 128, 0, 0, 85, 129, 0, 0, 170, 160,
        2, 0, 0, 3, 1, 0, 2, 128, 0, 0, 85, 129, 0, 0, 255, 160,
        10, 0, 0, 3, 0, 0, 2, 128, 1, 0, 85, 128, 1, 0, 0, 128,
        10, 0, 0, 3, 2, 0, 8, 128, 0, 0, 85, 128, 1, 0, 255, 128,
        2, 0, 0, 3, 0, 0, 6, 128, 1, 0, 210, 128, 2, 0, 255, 129,
        2, 0, 0, 3, 1, 0, 3, 128, 0, 0, 228, 176, 0, 0, 228, 161,
        35, 0, 0, 2, 1, 0, 3, 128, 1, 0, 228, 128, 2, 0, 0, 3,
        0, 0, 6, 128, 0, 0, 228, 129, 1, 0, 210, 128, 11, 0, 0, 3,
        2, 0, 3, 128, 0, 0, 201, 128, 3, 0, 0, 160, 11, 0, 0, 3,
        1, 0, 4, 128, 0, 0, 85, 128, 0, 0, 170, 128, 10, 0, 0, 3,
        0, 0, 2, 128, 1, 0, 170, 128, 3, 0, 0, 160, 90, 0, 0, 4,
        0, 0, 4, 128, 2, 0, 228, 128, 2, 0, 228, 128, 3, 0, 0, 160,
        7, 0, 0, 2, 0, 0, 4, 128, 0, 0, 170, 128, 6, 0, 0, 2,
        0, 0, 4, 128, 0, 0, 170, 128, 2, 0, 0, 3, 0, 0, 2, 128,
        0, 0, 85, 128, 0, 0, 170, 128, 2, 0, 0, 3, 0, 0, 2, 128,
        2, 0, 255, 129, 0, 0, 85, 128, 2, 0, 0, 3, 0, 0, 18, 128,
        0, 0, 85, 129, 3, 0, 85, 160, 2, 0, 0, 3, 2, 0, 1, 128,
        0, 0, 0, 129, 0, 0, 170, 160, 2, 0, 0, 3, 2, 0, 2, 128,
        0, 0, 0, 129, 0, 0, 255, 160, 2, 0, 0, 3, 0, 0, 5, 128,
        1, 0, 201, 128, 2, 0, 201, 129, 11, 0, 0, 3, 1, 0, 3, 128,
        0, 0, 210, 128, 3, 0, 0, 160, 11, 0, 0, 3, 1, 0, 4, 128,
        0, 0, 170, 128, 0, 0, 0, 128, 10, 0, 0, 3, 0, 0, 1, 128,
        1, 0, 170, 128, 3, 0, 0, 160, 90, 0, 0, 4, 0, 0, 4, 128,
        1, 0, 228, 128, 1, 0, 228, 128, 3, 0, 0, 160, 7, 0, 0, 2,
        0, 0, 4, 128, 0, 0, 170, 128, 6, 0, 0, 2, 0, 0, 4, 128,
        0, 0, 170, 128, 2, 0, 0, 3, 0, 0, 1, 128, 0, 0, 0, 128,
        0, 0, 170, 128, 2, 0, 0, 3, 0, 0, 1, 128, 0, 0, 0, 128,
        1, 0, 0, 161, 2, 0, 0, 3, 0, 0, 17, 128, 0, 0, 0, 129,
        3, 0, 85, 160, 2, 0, 0, 3, 0, 0, 2, 128, 0, 0, 85, 129,
        0, 0, 0, 128, 88, 0, 0, 4, 0, 0, 1, 128, 1, 0, 85, 161,
        0, 0, 0, 128, 0, 0, 85, 128, 5, 0, 0, 3, 0, 0, 8, 128,
        0, 0, 0, 128, 2, 0, 255, 160, 1, 0, 0, 2, 0, 0, 7, 128,
        2, 0, 228, 160, 1, 0, 0, 2, 0, 8, 15, 128, 0, 0, 228, 128,
        255, 255, 0, 0,
    };

    static inline IDirect3DPixelShader9* m_shadowShader = nullptr;
    static inline bool m_shadowShaderUnavailable = false;
    static inline IDirect3DPixelShader9* m_roundShader = nullptr;
    static inline bool m_roundShaderUnavailable = false;

    // -------------------------------------------------------------
    // Backdrop blur (frosted glass): backbuffer -> downscaled RT chain ->
    // 17-tap ps_2_0 blur drawn through a rounded-corner fan. Same shader/
    // pipeline as 6hud's radar acrylic blur (compiled from BackdropBlur.hlsl).
    // -------------------------------------------------------------
    static inline IDirect3DPixelShader9* m_blurShader = nullptr;
    static inline bool m_blurShaderUnavailable = false;
    static inline IDirect3DDevice9* m_blurDevice = nullptr;

    struct BlurTarget {
        IDirect3DTexture9* texture{nullptr};
        IDirect3DSurface9* rtSurf{nullptr};
        int width{0};
        int height{0};
        D3DFORMAT format{D3DFMT_UNKNOWN};
    };
    // Power-of-two downscale chain; index i holds a target of screen size / 2^(i+1).
    static constexpr int kBlurChainMaxLevels = 5;
    static inline BlurTarget m_blurChain[kBlurChainMaxLevels];
    static inline BlurTarget m_contentDownscale[kBlurChainMaxLevels];

    // Foreground element blur ("blur this element's own content"): paints the
    // element subtree into a full-screen offscreen RT (same coordinate space
    // as the backbuffer, so absolute positioning, scissor and text all line
    // up), then composites it back through the 17-tap kernel. One target per
    // nesting level (bounded).
    static constexpr int kContentBlurMaxDepth = 3;
    static inline IDirect3DPixelShader9* m_contentBlurShader = nullptr;
    static inline bool m_contentBlurShaderUnavailable = false;
    static inline BlurTarget m_contentBlurTargets[kContentBlurMaxDepth];
    struct ContentBlurFrame {
        IDirect3DSurface9* savedRt{nullptr};
        IDirect3DSurface9* captureSurf{nullptr};
        IDirect3DTexture9* texture{nullptr};
        D3DFORMAT format{D3DFMT_UNKNOWN};
        int targetW{0};
        int targetH{0};
        CRect destRect{};
        float weight{1.0f};
        DWORD prevSeparateAlpha{FALSE};
        DWORD prevSrcAlpha{D3DBLEND_ONE};
        DWORD prevDestAlpha{D3DBLEND_INVSRCALPHA};
        DWORD prevBlendOpAlpha{D3DBLENDOP_ADD};
        bool active{false};
    };
    static inline ContentBlurFrame m_contentBlurStack[kContentBlurMaxDepth];
    static inline int m_contentBlurDepth = 0;

    // Compiled ps_2_0 bytecode of ContentBlur.hlsl: identical 17-tap kernel to
    // kBlurShaderCode, but preserves sampled alpha (col.a *= vColor.a) so the
    // element's own transparency survives the blur.
    alignas(4) static inline const BYTE kContentBlurShaderCode[] = {
        0, 2, 255, 255, 254, 255, 41, 0, 67, 84, 65, 66,
        28, 0, 0, 0, 119, 0, 0, 0, 0, 2, 255, 255,
        2, 0, 0, 0, 28, 0, 0, 0, 0, 1, 0, 0,
        112, 0, 0, 0, 68, 0, 0, 0, 2, 0, 0, 0,
        1, 0, 2, 0, 76, 0, 0, 0, 0, 0, 0, 0,
        92, 0, 0, 0, 3, 0, 0, 0, 1, 0, 2, 0,
        96, 0, 0, 0, 0, 0, 0, 0, 99, 79, 102, 102,
        115, 101, 116, 0, 1, 0, 3, 0, 1, 0, 4, 0,
        1, 0, 0, 0, 0, 0, 0, 0, 115, 48, 0, 171,
        4, 0, 12, 0, 1, 0, 1, 0, 1, 0, 0, 0,
        0, 0, 0, 0, 112, 115, 95, 50, 95, 48, 0, 77,
        105, 99, 114, 111, 115, 111, 102, 116, 32, 40, 82, 41,
        32, 72, 76, 83, 76, 32, 83, 104, 97, 100, 101, 114,
        32, 67, 111, 109, 112, 105, 108, 101, 114, 32, 49, 48,
        46, 49, 0, 171, 81, 0, 0, 5, 1, 0, 15, 160,
        205, 204, 12, 63, 0, 0, 0, 0, 143, 194, 117, 61,
        10, 215, 35, 62, 81, 0, 0, 5, 2, 0, 15, 160,
        142, 30, 199, 62, 142, 30, 199, 190, 142, 30, 199, 62,
        236, 81, 56, 61, 81, 0, 0, 5, 3, 0, 15, 160,
        242, 210, 147, 63, 145, 237, 244, 62, 145, 237, 244, 190,
        242, 210, 147, 63, 81, 0, 0, 5, 4, 0, 15, 160,
        145, 237, 244, 62, 242, 210, 147, 63, 0, 0, 0, 0,
        0, 0, 0, 0, 31, 0, 0, 2, 0, 0, 0, 128,
        0, 0, 3, 176, 31, 0, 0, 2, 0, 0, 0, 128,
        0, 0, 15, 144, 31, 0, 0, 2, 0, 0, 0, 144,
        0, 8, 15, 160, 1, 0, 0, 2, 0, 0, 8, 128,
        1, 0, 85, 160, 5, 0, 0, 3, 0, 0, 3, 128,
        0, 0, 170, 160, 0, 0, 228, 160, 4, 0, 0, 4,
        1, 0, 1, 128, 0, 0, 0, 128, 1, 0, 0, 160,
        0, 0, 0, 176, 2, 0, 0, 3, 1, 0, 2, 128,
        0, 0, 255, 128, 0, 0, 85, 176, 4, 0, 0, 4,
        2, 0, 1, 128, 0, 0, 0, 128, 1, 0, 0, 161,
        0, 0, 0, 176, 2, 0, 0, 3, 2, 0, 2, 128,
        0, 0, 255, 129, 0, 0, 85, 176, 2, 0, 0, 3,
        3, 0, 1, 128, 0, 0, 255, 128, 0, 0, 0, 176,
        4, 0, 0, 4, 3, 0, 2, 128, 0, 0, 85, 128,
        1, 0, 0, 160, 0, 0, 85, 176, 2, 0, 0, 3,
        4, 0, 1, 128, 0, 0, 255, 129, 0, 0, 0, 176,
        4, 0, 0, 4, 4, 0, 2, 128, 0, 0, 85, 128,
        1, 0, 0, 161, 0, 0, 85, 176, 4, 0, 0, 4,
        5, 0, 3, 128, 0, 0, 228, 128, 2, 0, 0, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 6, 0, 3, 128,
        0, 0, 228, 128, 2, 0, 0, 161, 0, 0, 228, 176,
        4, 0, 0, 4, 7, 0, 3, 128, 0, 0, 228, 128,
        2, 0, 201, 160, 0, 0, 228, 176, 4, 0, 0, 4,
        8, 0, 3, 128, 0, 0, 228, 128, 2, 0, 228, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 9, 0, 3, 128,
        0, 0, 228, 128, 3, 0, 228, 160, 0, 0, 228, 176,
        66, 0, 0, 3, 10, 0, 15, 128, 0, 0, 228, 176,
        0, 8, 228, 160, 66, 0, 0, 3, 1, 0, 15, 128,
        1, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        2, 0, 15, 128, 2, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 4, 0, 15, 128, 4, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 3, 0, 15, 128,
        3, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        5, 0, 15, 128, 5, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 6, 0, 15, 128, 6, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 7, 0, 15, 128,
        7, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        8, 0, 15, 128, 8, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 9, 0, 15, 128, 9, 0, 228, 128,
        0, 8, 228, 160, 5, 0, 0, 3, 1, 0, 15, 128,
        1, 0, 228, 128, 1, 0, 170, 160, 4, 0, 0, 4,
        1, 0, 15, 128, 10, 0, 228, 128, 1, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 15, 128,
        2, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 15, 128, 3, 0, 228, 128,
        1, 0, 170, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 15, 128, 4, 0, 228, 128, 1, 0, 170, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 15, 128,
        5, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 15, 128, 6, 0, 228, 128,
        1, 0, 170, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 15, 128, 7, 0, 228, 128, 1, 0, 170, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 15, 128,
        8, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 15, 128, 9, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        2, 0, 3, 128, 0, 0, 228, 128, 3, 0, 228, 161,
        0, 0, 228, 176, 4, 0, 0, 4, 3, 0, 3, 128,
        0, 0, 228, 128, 3, 0, 210, 160, 0, 0, 228, 176,
        4, 0, 0, 4, 4, 0, 3, 128, 0, 0, 228, 128,
        3, 0, 210, 161, 0, 0, 228, 176, 4, 0, 0, 4,
        5, 0, 3, 128, 0, 0, 228, 128, 4, 0, 228, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 6, 0, 3, 128,
        0, 0, 228, 128, 4, 0, 228, 161, 0, 0, 228, 176,
        4, 0, 0, 4, 7, 0, 3, 128, 0, 0, 228, 128,
        3, 0, 27, 161, 0, 0, 228, 176, 4, 0, 0, 4,
        0, 0, 3, 128, 0, 0, 228, 128, 3, 0, 27, 160,
        0, 0, 228, 176, 66, 0, 0, 3, 2, 0, 15, 128,
        2, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        3, 0, 15, 128, 3, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 4, 0, 15, 128, 4, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 5, 0, 15, 128,
        5, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        6, 0, 15, 128, 6, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 0, 0, 15, 128, 0, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 7, 0, 15, 128,
        7, 0, 228, 128, 0, 8, 228, 160, 4, 0, 0, 4,
        1, 0, 15, 128, 2, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 15, 128,
        3, 0, 228, 128, 2, 0, 255, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 15, 128, 4, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 15, 128, 5, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 15, 128,
        6, 0, 228, 128, 2, 0, 255, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 15, 128, 7, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        0, 0, 15, 128, 0, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 5, 0, 0, 3, 1, 0, 15, 128,
        0, 0, 228, 128, 0, 0, 228, 144, 1, 0, 0, 2,
        0, 8, 15, 128, 1, 0, 228, 128, 255, 255, 0, 0,
    };
    struct BlurVertex {
        float x, y, z, rhw;
        DWORD color;
        float u, v;
    };
    static constexpr DWORD kBlurFvf = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

    // Compiled ps_2_0 bytecode of 6hud's BackdropBlur.hlsl (17-tap blur):
    //   c0 : texelX, texelY, blurIntensity, alpha
    alignas(4) static inline const BYTE kBlurShaderCode[] = {
        0, 2, 255, 255, 254, 255, 41, 0, 67, 84, 65, 66,
        28, 0, 0, 0, 119, 0, 0, 0, 0, 2, 255, 255,
        2, 0, 0, 0, 28, 0, 0, 0, 0, 1, 0, 0,
        112, 0, 0, 0, 68, 0, 0, 0, 2, 0, 0, 0,
        1, 0, 2, 0, 76, 0, 0, 0, 0, 0, 0, 0,
        92, 0, 0, 0, 3, 0, 0, 0, 1, 0, 2, 0,
        96, 0, 0, 0, 0, 0, 0, 0, 99, 79, 102, 102,
        115, 101, 116, 0, 1, 0, 3, 0, 1, 0, 4, 0,
        1, 0, 0, 0, 0, 0, 0, 0, 115, 48, 0, 171,
        4, 0, 12, 0, 1, 0, 1, 0, 1, 0, 0, 0,
        0, 0, 0, 0, 112, 115, 95, 50, 95, 48, 0, 77,
        105, 99, 114, 111, 115, 111, 102, 116, 32, 40, 82, 41,
        32, 72, 76, 83, 76, 32, 83, 104, 97, 100, 101, 114,
        32, 67, 111, 109, 112, 105, 108, 101, 114, 32, 49, 48,
        46, 49, 0, 171, 81, 0, 0, 5, 1, 0, 15, 160,
        205, 204, 12, 63, 0, 0, 0, 0, 143, 194, 117, 61,
        10, 215, 35, 62, 81, 0, 0, 5, 2, 0, 15, 160,
        142, 30, 199, 62, 142, 30, 199, 190, 142, 30, 199, 62,
        236, 81, 56, 61, 81, 0, 0, 5, 3, 0, 15, 160,
        242, 210, 147, 63, 145, 237, 244, 62, 145, 237, 244, 190,
        242, 210, 147, 63, 81, 0, 0, 5, 4, 0, 15, 160,
        145, 237, 244, 62, 242, 210, 147, 63, 0, 0, 0, 0,
        0, 0, 0, 0, 31, 0, 0, 2, 0, 0, 0, 128,
        0, 0, 3, 176, 31, 0, 0, 2, 0, 0, 0, 128,
        0, 0, 15, 144, 31, 0, 0, 2, 0, 0, 0, 144,
        0, 8, 15, 160, 1, 0, 0, 2, 0, 0, 8, 128,
        1, 0, 85, 160, 5, 0, 0, 3, 0, 0, 3, 128,
        0, 0, 170, 160, 0, 0, 228, 160, 4, 0, 0, 4,
        1, 0, 1, 128, 0, 0, 0, 128, 1, 0, 0, 160,
        0, 0, 0, 176, 2, 0, 0, 3, 1, 0, 2, 128,
        0, 0, 255, 128, 0, 0, 85, 176, 4, 0, 0, 4,
        2, 0, 1, 128, 0, 0, 0, 128, 1, 0, 0, 161,
        0, 0, 0, 176, 2, 0, 0, 3, 2, 0, 2, 128,
        0, 0, 255, 129, 0, 0, 85, 176, 2, 0, 0, 3,
        3, 0, 1, 128, 0, 0, 255, 128, 0, 0, 0, 176,
        4, 0, 0, 4, 3, 0, 2, 128, 0, 0, 85, 128,
        1, 0, 0, 160, 0, 0, 85, 176, 2, 0, 0, 3,
        4, 0, 1, 128, 0, 0, 255, 129, 0, 0, 0, 176,
        4, 0, 0, 4, 4, 0, 2, 128, 0, 0, 85, 128,
        1, 0, 0, 161, 0, 0, 85, 176, 4, 0, 0, 4,
        5, 0, 3, 128, 0, 0, 228, 128, 2, 0, 0, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 6, 0, 3, 128,
        0, 0, 228, 128, 2, 0, 0, 161, 0, 0, 228, 176,
        4, 0, 0, 4, 7, 0, 3, 128, 0, 0, 228, 128,
        2, 0, 201, 160, 0, 0, 228, 176, 4, 0, 0, 4,
        8, 0, 3, 128, 0, 0, 228, 128, 2, 0, 228, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 9, 0, 3, 128,
        0, 0, 228, 128, 3, 0, 228, 160, 0, 0, 228, 176,
        66, 0, 0, 3, 10, 0, 15, 128, 0, 0, 228, 176,
        0, 8, 228, 160, 66, 0, 0, 3, 1, 0, 15, 128,
        1, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        2, 0, 15, 128, 2, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 4, 0, 15, 128, 4, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 3, 0, 15, 128,
        3, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        5, 0, 15, 128, 5, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 6, 0, 15, 128, 6, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 7, 0, 15, 128,
        7, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        8, 0, 15, 128, 8, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 9, 0, 15, 128, 9, 0, 228, 128,
        0, 8, 228, 160, 5, 0, 0, 3, 1, 0, 7, 128,
        1, 0, 228, 128, 1, 0, 170, 160, 4, 0, 0, 4,
        1, 0, 7, 128, 10, 0, 228, 128, 1, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 7, 128,
        2, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 7, 128, 3, 0, 228, 128,
        1, 0, 170, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 7, 128, 4, 0, 228, 128, 1, 0, 170, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 7, 128,
        5, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 7, 128, 6, 0, 228, 128,
        1, 0, 170, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 7, 128, 7, 0, 228, 128, 1, 0, 170, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 7, 128,
        8, 0, 228, 128, 1, 0, 170, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 7, 128, 9, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        2, 0, 3, 128, 0, 0, 228, 128, 3, 0, 228, 161,
        0, 0, 228, 176, 4, 0, 0, 4, 3, 0, 3, 128,
        0, 0, 228, 128, 3, 0, 210, 160, 0, 0, 228, 176,
        4, 0, 0, 4, 4, 0, 3, 128, 0, 0, 228, 128,
        3, 0, 210, 161, 0, 0, 228, 176, 4, 0, 0, 4,
        5, 0, 3, 128, 0, 0, 228, 128, 4, 0, 228, 160,
        0, 0, 228, 176, 4, 0, 0, 4, 6, 0, 3, 128,
        0, 0, 228, 128, 4, 0, 228, 161, 0, 0, 228, 176,
        4, 0, 0, 4, 7, 0, 3, 128, 0, 0, 228, 128,
        3, 0, 27, 161, 0, 0, 228, 176, 4, 0, 0, 4,
        0, 0, 3, 128, 0, 0, 228, 128, 3, 0, 27, 160,
        0, 0, 228, 176, 66, 0, 0, 3, 2, 0, 15, 128,
        2, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        3, 0, 15, 128, 3, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 4, 0, 15, 128, 4, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 5, 0, 15, 128,
        5, 0, 228, 128, 0, 8, 228, 160, 66, 0, 0, 3,
        6, 0, 15, 128, 6, 0, 228, 128, 0, 8, 228, 160,
        66, 0, 0, 3, 0, 0, 15, 128, 0, 0, 228, 128,
        0, 8, 228, 160, 66, 0, 0, 3, 7, 0, 15, 128,
        7, 0, 228, 128, 0, 8, 228, 160, 4, 0, 0, 4,
        1, 0, 7, 128, 2, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 7, 128,
        3, 0, 228, 128, 2, 0, 255, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 7, 128, 4, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        1, 0, 7, 128, 5, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 4, 0, 0, 4, 1, 0, 7, 128,
        6, 0, 228, 128, 2, 0, 255, 160, 1, 0, 228, 128,
        4, 0, 0, 4, 1, 0, 7, 128, 7, 0, 228, 128,
        2, 0, 255, 160, 1, 0, 228, 128, 4, 0, 0, 4,
        0, 0, 7, 128, 0, 0, 228, 128, 2, 0, 255, 160,
        1, 0, 228, 128, 5, 0, 0, 3, 0, 0, 7, 128,
        0, 0, 228, 128, 0, 0, 228, 144, 5, 0, 0, 3,
        0, 0, 8, 128, 0, 0, 255, 144, 0, 0, 255, 160,
        1, 0, 0, 2, 0, 8, 15, 128, 0, 0, 228, 128,
        255, 255, 0, 0
    };

    static void ReleaseBlurTarget(BlurTarget& t) {
        if (t.rtSurf) { t.rtSurf->Release(); t.rtSurf = nullptr; }
        if (t.texture) { t.texture->Release(); t.texture = nullptr; }
        t.width = 0;
        t.height = 0;
        t.format = D3DFMT_UNKNOWN;
    }

    static void ReleaseBlurChain() {
        for (auto& t : m_blurChain) ReleaseBlurTarget(t);
    }

    static void ReleaseContentBlurTargets() {
        for (auto& t : m_contentBlurTargets) ReleaseBlurTarget(t);
        for (auto& t : m_contentDownscale) ReleaseBlurTarget(t);
        for (auto& f : m_contentBlurStack) f = ContentBlurFrame{};
        m_contentBlurDepth = 0;
    }

    // Lazily (re)creates a render-target texture at w x h in fmt.
    static bool AcquireBlurTarget(IDirect3DDevice9* dev, BlurTarget& t, int w, int h, D3DFORMAT fmt) {
        if (t.texture && t.rtSurf && t.width == w && t.height == h && t.format == fmt) return true;
        ReleaseBlurTarget(t);
        if (FAILED(dev->CreateTexture(static_cast<UINT>(w), static_cast<UINT>(h), 1, D3DUSAGE_RENDERTARGET,
                                      fmt, D3DPOOL_DEFAULT, &t.texture, nullptr)) || !t.texture) {
            t.texture = nullptr;
            return false;
        }
        if (FAILED(t.texture->GetSurfaceLevel(0, &t.rtSurf)) || !t.rtSurf) {
            t.texture->Release();
            t.texture = nullptr;
            return false;
        }
        t.width = w;
        t.height = h;
        t.format = fmt;
        return true;
    }

    // Halves src through `levels` linear-downscaled steps into pool[0..levels-1].
    // Each step is a 2:1 box downsample, so the 17-tap kernel keeps a small texel
    // footprint relative to its spread even at large weights.
    static bool DownscaleChain(IDirect3DDevice9* dev, IDirect3DSurface9* srcSurf, int srcW, int srcH,
                               D3DFORMAT fmt, int levels, BlurTarget* pool) {
        IDirect3DSurface9* cur = srcSurf;
        int cw = srcW;
        int ch = srcH;
        for (int i = 0; i < levels; ++i) {
            const int tw = (std::max)(2, cw / 2);
            const int th = (std::max)(2, ch / 2);
            if (!AcquireBlurTarget(dev, pool[i], tw, th, fmt)) return false;
            if (FAILED(dev->StretchRect(cur, nullptr, pool[i].rtSurf, nullptr, D3DTEXF_LINEAR))) return false;
            cur = pool[i].rtSurf;
            cw = tw;
            ch = th;
        }
        return true;
    }

    // Number of 2x downscale steps needed to keep the kernel's outer tap
    // (1.25 * weight * 3.5 screen px) under ~3.3 source texels; beyond that the
    // fixed 17 taps stop overlapping smoothly. minLevels lets callers keep a
    // minimum divisor (backdrop blur always captures at least 2x).
    static int BlurDownscaleLevels(float weight, int minLevels) {
        const float spreadPx = weight * 3.5f * 1.25f;
        int levels = 0;
        while (levels < kBlurChainMaxLevels && spreadPx / static_cast<float>(1 << levels) > 3.3f) ++levels;
        return (std::max)(levels, minLevels);
    }

    static IDirect3DPixelShader9* GetContentBlurShader(IDirect3DDevice9* dev) {
        if (m_contentBlurShader) return m_contentBlurShader;
        if (m_contentBlurShaderUnavailable || !dev) return nullptr;
        if (FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(kContentBlurShaderCode), &m_contentBlurShader))) {
            m_contentBlurShader = nullptr;
            m_contentBlurShaderUnavailable = true;
        }
        return m_contentBlurShader;
    }

    static IDirect3DPixelShader9* GetBlurShader(IDirect3DDevice9* dev) {
        if (m_blurShader) return m_blurShader;
        if (m_blurShaderUnavailable || !dev) return nullptr;
        if (FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(kBlurShaderCode), &m_blurShader))) {
            m_blurShader = nullptr;
            m_blurShaderUnavailable = true;
        }
        return m_blurShader;
    }

    // Copies the current backbuffer into the downscaled blur chain. Captured
    // per blur draw so later blur layers see everything already painted.
    static bool CaptureBackbuffer(IDirect3DDevice9* dev, int levels) {
        const int sw = static_cast<int>(RsGlobal.maximumWidth);
        const int sh = static_cast<int>(RsGlobal.maximumHeight);
        if (sw < 64 || sh < 64) return false;
        levels = (std::max)(1, (std::min)(levels, kBlurChainMaxLevels));

        IDirect3DSurface9* back = nullptr;
        if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back) return false;
        D3DSURFACE_DESC desc{};
        if (FAILED(back->GetDesc(&desc))) { back->Release(); return false; }
        const bool ok = DownscaleChain(dev, back, sw, sh, desc.Format, levels, m_blurChain);
        back->Release();
        return ok;
    }

    static void ReleaseShadowShader() {
        if (m_shadowShader) {
            m_shadowShader->Release();
            m_shadowShader = nullptr;
        }
        m_shadowShaderUnavailable = false;
        if (m_roundShader) {
            m_roundShader->Release();
            m_roundShader = nullptr;
        }
        m_roundShaderUnavailable = false;
        ReleaseBlurChain();
        ReleaseContentBlurTargets();
        if (m_blurShader) {
            m_blurShader->Release();
            m_blurShader = nullptr;
        }
        m_blurShaderUnavailable = false;
        if (m_contentBlurShader) {
            m_contentBlurShader->Release();
            m_contentBlurShader = nullptr;
        }
        m_contentBlurShaderUnavailable = false;
        m_blurDevice = nullptr;
    }

    // Lazy per-device creation; retried after a device reset.
    static IDirect3DPixelShader9* GetShadowShader(IDirect3DDevice9* dev) {
        if (m_shadowShader) return m_shadowShader;
        if (m_shadowShaderUnavailable || !dev) return nullptr;
        if (FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(kShadowShaderCode), &m_shadowShader))) {
            m_shadowShader = nullptr;
            m_shadowShaderUnavailable = true;
        }
        return m_shadowShader;
    }

    // ps_2_0 rounded rect fill/border SDF shader:
    //   c0: boxCenter.xy, halfSize.xy
    //   c1: radius, thickness (0 = fill), 0, 0
    //   c2: color.rgb, color.a
    static IDirect3DPixelShader9* GetRoundShader(IDirect3DDevice9* dev) {
        if (m_roundShader) return m_roundShader;
        if (m_roundShaderUnavailable || !dev) return nullptr;
        if (FAILED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(kRoundShaderCode), &m_roundShader))) {
            m_roundShader = nullptr;
            m_roundShaderUnavailable = true;
        }
        return m_roundShader;
    }

    // Analytical rounded-rect quad; 1px SDF coverage gives clean edges at any
    // radius without polygon segment aliasing or per-side coverage differences.
    static void DrawRoundQuad(CRect rect, CRGBA col, float radius, float thickness, IDirect3DPixelShader9* shader) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        const float z = RwIm2DGetNearScreenZ();
        const float rhw = 1.0f / (z > 0.0f ? z : 1.0f);

        const ShadowVertex verts[4] = {
            { rect.left,  rect.top,    z, rhw, rect.left,  rect.top    },
            { rect.right, rect.top,    z, rhw, rect.right, rect.top    },
            { rect.left,  rect.bottom, z, rhw, rect.left,  rect.bottom },
            { rect.right, rect.bottom, z, rhw, rect.right, rect.bottom },
        };
        const float constants[12] = {
            rect.left + w * 0.5f, rect.top + h * 0.5f, w * 0.5f, h * 0.5f,
            radius, thickness, 0.0f, 0.0f,
            col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, col.a / 255.0f,
        };

        RwD3D9SetVertexShader(nullptr);
        RwD3D9SetFVF(kShadowFvf);
        RwD3D9SetPixelShader(shader);
        RwD3D9SetPixelShaderConstant(0, constants, 3);
        RwD3D9DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(ShadowVertex));
        RwD3D9SetPixelShader(nullptr);
    }

    static void SetVertex(RwIm2DVertex& v, float x, float y, const CRGBA& col) {
        RwIm2DVertexSetScreenX(&v, x);
        RwIm2DVertexSetScreenY(&v, y);
        RwIm2DVertexSetScreenZ(&v, RwIm2DGetNearScreenZ());
        RwIm2DVertexSetRecipCameraZ(&v, 1.0f / (RwIm2DGetNearScreenZ() > 0.0f ? RwIm2DGetNearScreenZ() : 1.0f));
        RwIm2DVertexSetIntRGBA(&v, col.r, col.g, col.b, col.a);
        RwIm2DVertexSetU(&v, 0.0f, 1.0f);
        RwIm2DVertexSetV(&v, 0.0f, 1.0f);
    }

    static void PrepareRenderState() {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)NULL);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEGOURAUD);
    }

public:
    // Explicit hook IDs so Shutdown() can unsubscribe before the ASI unloads
    // (a bare `+=` callback would stay registered and dangle after FreeLibrary).
    static constexpr unsigned int kHookD3DLost = 0x5A010001u;
    static constexpr unsigned int kHookShutdownRw = 0x5A010002u;

    static void OnDeviceLost() { ReleaseShadowShader(); }

    static inline bool s_hooksRegistered{false};

    static void Init() {
        if (s_hooksRegistered) return;
        s_hooksRegistered = true;

        // Shaders live in D3DPOOL_DEFAULT: drop them with the device, recreate lazily.
        plugin::Events::d3dLostEvent.AddAfterAtId(kHookD3DLost, [] { OnDeviceLost(); });
        plugin::Events::shutdownRwEvent.AddAfterAtId(kHookShutdownRw, [] { ReleaseShadowShader(); });
    }

    static void Shutdown() {
        plugin::Events::d3dLostEvent.RemoveAfterById(kHookD3DLost);
        plugin::Events::shutdownRwEvent.RemoveAfterById(kHookShutdownRw);
        s_hooksRegistered = false;
        ReleaseShadowShader();
    }

    static void DrawRect(CRect rect, CRGBA col) {
        CSprite2d::DrawRect(rect, col);
    }

    static void DrawBorder(CRect rect, CRGBA col, float thickness = 1.0f) {
        // Top
        DrawRect(CRect(rect.left, rect.top, rect.right, rect.top + thickness), col);
        // Bottom
        DrawRect(CRect(rect.left, rect.bottom - thickness, rect.right, rect.bottom), col);
        // Left
        DrawRect(CRect(rect.left, rect.top + thickness, rect.left + thickness, rect.bottom - thickness), col);
        // Right
        DrawRect(CRect(rect.right - thickness, rect.top + thickness, rect.right, rect.bottom - thickness), col);
    }

    // Rounded filled rect: analytical SDF shader when available (smooth 1px AA
    // on all sides/corners), otherwise adaptive-segment TRIFAN fallback.
    static void DrawRoundedRect(CRect rect, CRGBA col, float radius, int segments = 0) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        if (w <= 0.0f || h <= 0.0f || col.a == 0) return;
        if (radius <= 0.0f) {
            DrawRect(rect, col);
            return;
        }

        radius = (std::min)({radius, w * 0.5f, h * 0.5f});
        PrepareRenderState();

        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (IDirect3DPixelShader9* shader = GetRoundShader(dev)) {
            DrawRoundQuad(rect, col, radius, 0.0f, shader);
            return;
        }

        if (segments <= 0) {
            segments = (std::max)(4, (std::min)(24, static_cast<int>(std::ceil(radius * 1.5f))));
        }
        segments = (std::max)(1, segments);

        std::vector<RwIm2DVertex> verts;
        verts.reserve(segments * 4 + 3);

        RwIm2DVertex centerV;
        SetVertex(centerV, rect.left + w * 0.5f, rect.top + h * 0.5f, col);
        verts.push_back(centerV);

        auto AddArc = [&](float cx, float cy, float startAngle, float endAngle) {
            float step = (endAngle - startAngle) / static_cast<float>(segments);
            for (int i = 0; i <= segments; ++i) {
                float a = startAngle + step * i;
                RwIm2DVertex v;
                SetVertex(v, cx + std::cos(a) * radius, cy + std::sin(a) * radius, col);
                verts.push_back(v);
            }
        };

        // 1. Top-Right Corner (-PI/2 -> 0)
        AddArc(rect.right - radius, rect.top + radius, -kPi * 0.5f, 0.0f);
        // 2. Bottom-Right Corner (0 -> PI/2)
        AddArc(rect.right - radius, rect.bottom - radius, 0.0f, kPi * 0.5f);
        // 3. Bottom-Left Corner (PI/2 -> PI)
        AddArc(rect.left + radius, rect.bottom - radius, kPi * 0.5f, kPi);
        // 4. Top-Left Corner (PI -> 3PI/2)
        AddArc(rect.left + radius, rect.top + radius, kPi, kPi * 1.5f);

        // Close perimeter fan
        verts.push_back(verts[1]);

        RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, verts.data(), static_cast<int32_t>(verts.size()));
    }

    // Rounded border: SDF shader (outer coverage - inner coverage gives a smooth
    // 1px-feathered ring), otherwise adaptive continuous TRISTRIP fallback.
    static void DrawRoundedBorder(CRect rect, CRGBA col, float radius, float thickness = 1.0f, int segments = 0) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        if (w <= 0.0f || h <= 0.0f || col.a == 0 || thickness <= 0.0f) return;
        if (radius <= 0.0f) {
            DrawBorder(rect, col, thickness);
            return;
        }

        radius = (std::min)({radius, w * 0.5f, h * 0.5f});
        thickness = (std::min)(thickness, (std::min)(w * 0.5f, h * 0.5f));
        PrepareRenderState();

        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (IDirect3DPixelShader9* shader = GetRoundShader(dev)) {
            DrawRoundQuad(rect, col, radius, thickness, shader);
            return;
        }

        if (segments <= 0) {
            segments = (std::max)(4, (std::min)(24, static_cast<int>(std::ceil(radius * 1.5f))));
        }
        segments = (std::max)(1, segments);
        float innerRadius = (std::max)(0.0f, radius - thickness);

        std::vector<RwIm2DVertex> verts;
        verts.reserve((segments * 4 + 5) * 2);

        auto AddArcPair = [&](float cx, float cy, float startAngle, float endAngle) {
            float step = (endAngle - startAngle) / static_cast<float>(segments);
            for (int i = 0; i <= segments; ++i) {
                float a = startAngle + step * i;
                float cosA = std::cos(a);
                float sinA = std::sin(a);

                RwIm2DVertex vOuter, vInner;
                SetVertex(vOuter, cx + cosA * radius, cy + sinA * radius, col);
                SetVertex(vInner, cx + cosA * innerRadius, cy + sinA * innerRadius, col);

                verts.push_back(vOuter);
                verts.push_back(vInner);
            }
        };

        // 1. Top-Right Corner (-PI/2 -> 0)
        AddArcPair(rect.right - radius, rect.top + radius, -kPi * 0.5f, 0.0f);
        // 2. Bottom-Right Corner (0 -> PI/2)
        AddArcPair(rect.right - radius, rect.bottom - radius, 0.0f, kPi * 0.5f);
        // 3. Bottom-Left Corner (PI/2 -> PI)
        AddArcPair(rect.left + radius, rect.bottom - radius, kPi * 0.5f, kPi);
        // 4. Top-Left Corner (PI -> 3PI/2)
        AddArcPair(rect.left + radius, rect.top + radius, kPi, kPi * 1.5f);

        // Close the ribbon loop
        verts.push_back(verts[0]);
        verts.push_back(verts[1]);

        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, verts.data(), static_cast<int32_t>(verts.size()));
    }

    // Analytical SDF drop shadow: single quad, one pixel-shader pass.
    // `spread` is the solid halo width (dist <= spread is fully opaque) and is
    // clamped to 1px so the shadow never reads as a hard band around the box;
    // `blur` is the quadratic feather band after it.
    static void DrawShadow(CRect rect, float radius, float offsetY = 1.0f, CRGBA shadowCol = {0, 0, 0, 160}, float blur = 20.0f) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        if (w <= 0.0f || h <= 0.0f || shadowCol.a == 0) return;

        const float spread = 0.0f;
        blur = (std::max)(blur, 0.001f);

        const CRect baseRc(rect.left, rect.top + offsetY, rect.right, rect.bottom + offsetY);

        const float halfW = w * 0.5f;
        const float halfH = h * 0.5f;
        const float r = (std::min)({ radius, halfW, halfH });

        PrepareRenderState();

        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        IDirect3DPixelShader9* shader = GetShadowShader(dev);
        if (!shader) {
            // ps_2_0 unavailable: still fill the solid core so the border never floats.
            DrawRoundedRect(CRect(baseRc.left - spread, baseRc.top - spread,
                                  baseRc.right + spread, baseRc.bottom + spread),
                            shadowCol, r + spread);
            return;
        }

        // Quad covers the solid core plus the whole feather band.
        const float pad = spread + blur + 1.0f;
        const float left = baseRc.left - pad;
        const float top = baseRc.top - pad;
        const float right = baseRc.right + pad;
        const float bottom = baseRc.bottom + pad;

        const float z = RwIm2DGetNearScreenZ();
        const float rhw = 1.0f / (z > 0.0f ? z : 1.0f);

        // XYZRHW + TEX1: the position doubles as the pixel coordinate for the SDF.
        const ShadowVertex verts[4] = {
            { left,  top,    z, rhw, left,  top    },
            { right, top,    z, rhw, right, top    },
            { left,  bottom, z, rhw, left,  bottom },
            { right, bottom, z, rhw, right, bottom },
        };

        const float constants[12] = {
            baseRc.left + halfW, baseRc.top + halfH, halfW, halfH,
            r, spread, blur, shadowCol.a / 255.0f,
            shadowCol.r / 255.0f, shadowCol.g / 255.0f, shadowCol.b / 255.0f, 1.0f,
        };

        // RwD3D9* helpers keep RenderWare's state cache in sync, so the following
        // RwIm2D draws are unaffected.
        RwD3D9SetVertexShader(nullptr);
        RwD3D9SetFVF(kShadowFvf);
        RwD3D9SetPixelShader(shader);
        RwD3D9SetPixelShaderConstant(0, constants, 3);
        RwD3D9DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, verts, sizeof(ShadowVertex));

        // Back to fixed-function 2D.
        RwD3D9SetPixelShader(nullptr);
    }

    // Frosted-glass backdrop blur: samples a fresh 2x downscaled capture of
    // the current backbuffer with a 17-tap ps_2_0 kernel, masked to the rounded
    // rect. Returns false when the device/shader/capture is unavailable.
    static bool DrawBackdropBlur(CRect rect, float radius, float weight, float opacity = 1.0f) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        if (w <= 0.0f || h <= 0.0f || weight <= 0.0f || opacity <= 0.0f) return false;
        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (!dev) return false;

        if (m_blurDevice != dev) {
            if (m_blurDevice != nullptr) {
                // Device swapped without a lost event: forget stale interfaces.
                m_blurShader = nullptr;
                m_blurShaderUnavailable = false;
                m_contentBlurShader = nullptr;
                m_contentBlurShaderUnavailable = false;
                for (auto& t : m_blurChain) t = BlurTarget{};
                for (auto& t : m_contentBlurTargets) t = BlurTarget{};
                for (auto& t : m_contentDownscale) t = BlurTarget{};
            }
            m_blurDevice = dev;
        }

        IDirect3DPixelShader9* shader = GetBlurShader(dev);
        if (!shader) return false;
        const int levels = BlurDownscaleLevels(weight, 1);
        if (!CaptureBackbuffer(dev, levels)) return false;

        const float screenW = static_cast<float>(RsGlobal.maximumWidth);
        const float screenH = static_cast<float>(RsGlobal.maximumHeight);
        const float r = (std::min)({ radius, w * 0.5f, h * 0.5f });

        const DWORD color = D3DCOLOR_ARGB(
            static_cast<DWORD>(255.0f * (std::min)(1.0f, opacity)), 255, 255, 255);
        const float z = RwIm2DGetNearScreenZ();
        const float rhw = 1.0f / (z > 0.0f ? z : 1.0f);

        std::vector<BlurVertex> verts;
        verts.reserve(64);
        auto push = [&](float px, float py) {
            verts.push_back(BlurVertex{px, py, z, rhw, color, px / screenW, py / screenH});
        };
        push(rect.left + w * 0.5f, rect.top + h * 0.5f);
        if (r > 0.0f) {
            const int segments = 12;
            auto arc = [&](float cx, float cy, float start, float end) {
                for (int i = 0; i <= segments; ++i) {
                    const float a = start + (end - start) * static_cast<float>(i) / static_cast<float>(segments);
                    push(cx + std::cos(a) * r, cy + std::sin(a) * r);
                }
            };
            arc(rect.right - r, rect.top + r, -kPi * 0.5f, 0.0f);
            arc(rect.right - r, rect.bottom - r, 0.0f, kPi * 0.5f);
            arc(rect.left + r, rect.bottom - r, kPi * 0.5f, kPi);
            arc(rect.left + r, rect.top + r, kPi, kPi * 1.5f);
        } else {
            push(rect.right, rect.top);
            push(rect.right, rect.bottom);
            push(rect.left, rect.bottom);
            push(rect.left, rect.top);
        }
        push(verts[1].x, verts[1].y);

        // Capture the device state, draw with raw D3D9 (RenderWare's 2D path
        // keeps its own cached state; restoring the state block keeps it in sync).
        IDirect3DStateBlock9* stateBlock = nullptr;
        if (FAILED(dev->CreateStateBlock(D3DSBT_ALL, &stateBlock)) || !stateBlock) return false;
        if (FAILED(stateBlock->Capture())) { stateBlock->Release(); return false; }

        dev->SetVertexShader(nullptr);
        dev->SetVertexDeclaration(nullptr);
        dev->SetFVF(kBlurFvf);
        dev->SetPixelShader(shader);
        const float constants[4] = { 1.0f / screenW, 1.0f / screenH, weight * 3.5f, 1.0f };
        dev->SetPixelShaderConstantF(0, constants, 1);

        for (DWORD stage = 1; stage < 4; ++stage) {
            dev->SetTextureStageState(stage, D3DTSS_COLOROP, D3DTOP_DISABLE);
            dev->SetTextureStageState(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        }
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        dev->SetTexture(0, m_blurChain[levels - 1].texture);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

        dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(verts.size() - 2), verts.data(), sizeof(BlurVertex));

        stateBlock->Apply();
        stateBlock->Release();
        return true;
    }

    // -------------------------------------------------------------
    // Foreground element blur: render the element's own content into a
    // full-screen offscreen target (same coordinate space as the backbuffer,
    // so absolute positioning, scissor and text all line up), then composite
    // it back through the 17-tap kernel. Depth is capped; deeper calls fall
    // back to no blur.
    // -------------------------------------------------------------
    static bool BeginElementBlur(CRect rect, float weight) {
        const float w = rect.right - rect.left;
        const float h = rect.bottom - rect.top;
        if (w <= 1.0f || h <= 1.0f || weight <= 0.0f) return false;
        if (m_contentBlurDepth >= kContentBlurMaxDepth) return false;

        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (!dev) return false;
        if (m_blurDevice != dev) {
            if (m_blurDevice != nullptr) {
                // Device swapped without a lost event: forget stale interfaces.
                m_blurShader = nullptr;
                m_blurShaderUnavailable = false;
                m_contentBlurShader = nullptr;
                m_contentBlurShaderUnavailable = false;
                for (auto& t : m_blurChain) t = BlurTarget{};
                for (auto& t : m_contentBlurTargets) t = BlurTarget{};
                for (auto& t : m_contentDownscale) t = BlurTarget{};
            }
            m_blurDevice = dev;
        }
        if (!GetContentBlurShader(dev)) return false;

        const int sw = static_cast<int>(RsGlobal.maximumWidth);
        const int sh = static_cast<int>(RsGlobal.maximumHeight);
        if (sw < 64 || sh < 64) return false;

        IDirect3DSurface9* back = nullptr;
        if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back) return false;
        D3DSURFACE_DESC backDesc{};
        const HRESULT descHr = back->GetDesc(&backDesc);
        back->Release();
        if (FAILED(descHr)) return false;

        BlurTarget& target = m_contentBlurTargets[m_contentBlurDepth];
        if (!AcquireBlurTarget(dev, target, sw, sh, backDesc.Format)) return false;

        ContentBlurFrame& frame = m_contentBlurStack[m_contentBlurDepth];
        frame = ContentBlurFrame{};
        IDirect3DSurface9* savedRt = nullptr;
        if (FAILED(dev->GetRenderTarget(0, &savedRt)) || !savedRt) return false;
        if (FAILED(dev->SetRenderTarget(0, target.rtSurf))) {
            savedRt->Release();
            return false;
        }

        // Clear the whole capture with scissor disabled, then restore it so the
        // element's own clipping still applies while it paints into the target.
        BOOL scissorEnabled = FALSE;
        RECT scissorRect{};
        dev->GetRenderState(D3DRS_SCISSORTESTENABLE, reinterpret_cast<DWORD*>(&scissorEnabled));
        dev->GetScissorRect(&scissorRect);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_ARGB(0, 0, 0, 0), 1.0f, 0);
        if (scissorEnabled) {
            dev->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
            dev->SetScissorRect(&scissorRect);
        }

        // Composite into the transparent capture: RGB premultiplies through
        // SRCALPHA while alpha accumulates coverage (ONE / INVSRCALPHA), so a
        // translucent background still stores full alpha. Save the previous
        // alpha-blend states so nested captures restore them correctly.
        dev->GetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, &frame.prevSeparateAlpha);
        dev->GetRenderState(D3DRS_SRCBLENDALPHA, &frame.prevSrcAlpha);
        dev->GetRenderState(D3DRS_DESTBLENDALPHA, &frame.prevDestAlpha);
        dev->GetRenderState(D3DRS_BLENDOPALPHA, &frame.prevBlendOpAlpha);
        dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
        dev->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_INVSRCALPHA);
        dev->SetRenderState(D3DRS_BLENDOPALPHA, D3DBLENDOP_ADD);

        frame.savedRt = savedRt;
        frame.captureSurf = target.rtSurf;
        frame.texture = target.texture;
        frame.format = target.format;
        frame.targetW = sw;
        frame.targetH = sh;
        frame.destRect = rect;
        frame.weight = weight;
        frame.active = true;
        ++m_contentBlurDepth;
        return true;
    }

    static void EndElementBlur() {
        if (m_contentBlurDepth <= 0) return;
        --m_contentBlurDepth;
        ContentBlurFrame& frame = m_contentBlurStack[m_contentBlurDepth];
        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (!dev || !frame.savedRt || !frame.texture || !frame.active) {
            if (dev && frame.savedRt) {
                dev->SetRenderTarget(0, frame.savedRt);
                frame.savedRt->Release();
            }
            frame = ContentBlurFrame{};
            return;
        }

        dev->SetRenderTarget(0, frame.savedRt);
        frame.savedRt->Release();
        frame.savedRt = nullptr;
        dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, frame.prevSeparateAlpha);
        dev->SetRenderState(D3DRS_SRCBLENDALPHA, frame.prevSrcAlpha);
        dev->SetRenderState(D3DRS_DESTBLENDALPHA, frame.prevDestAlpha);
        dev->SetRenderState(D3DRS_BLENDOPALPHA, frame.prevBlendOpAlpha);

        IDirect3DPixelShader9* shader = GetContentBlurShader(dev);
        if (!shader) { frame = ContentBlurFrame{}; return; }

        // Halve the capture until the 17-tap kernel keeps a small texel footprint
        // (smooth at any weight instead of showing the 8+8 rings at large radii).
        IDirect3DTexture9* blurTex = frame.texture;
        int levels = BlurDownscaleLevels(frame.weight, 0);
        if (levels > 0 && frame.captureSurf) {
            if (DownscaleChain(dev, frame.captureSurf, frame.targetW, frame.targetH, frame.format, levels, m_contentDownscale)) {
                blurTex = m_contentDownscale[levels - 1].texture;
            } else {
                levels = 0;
            }
        }

        const float screenW = static_cast<float>(RsGlobal.maximumWidth);
        const float screenH = static_cast<float>(RsGlobal.maximumHeight);
        const float z = RwIm2DGetNearScreenZ();
        const float rhw = 1.0f / (z > 0.0f ? z : 1.0f);
        const DWORD color = D3DCOLOR_ARGB(255, 255, 255, 255);
        // Pad the composite fan by the kernel's spread (outer ring = 1.25 * weight * 3.5 px)
        // plus the downscaled tap footprint, so the blurred capture feathers past the
        // element's rect instead of being cut off at its edges.
        const float pad = frame.weight * 3.5f * 1.25f + static_cast<float>(1 << levels) + 2.0f;
        const CRect rect = frame.destRect;
        const CRect fanRect{rect.left - pad, rect.top - pad, rect.right + pad, rect.bottom + pad};
        const float w = fanRect.right - fanRect.left;
        const float h = fanRect.bottom - fanRect.top;

        std::vector<BlurVertex> verts;
        verts.reserve(64);
        auto push = [&](float px, float py) {
            verts.push_back(BlurVertex{px, py, z, rhw, color, px / screenW, py / screenH});
        };
        push(fanRect.left + w * 0.5f, fanRect.top + h * 0.5f);
        push(fanRect.right, fanRect.top);
        push(fanRect.right, fanRect.bottom);
        push(fanRect.left, fanRect.bottom);
        push(fanRect.left, fanRect.top);
        push(verts[1].x, verts[1].y);

        IDirect3DStateBlock9* stateBlock = nullptr;
        if (FAILED(dev->CreateStateBlock(D3DSBT_ALL, &stateBlock)) || !stateBlock) {
            frame = ContentBlurFrame{};
            return;
        }
        if (FAILED(stateBlock->Capture())) {
            stateBlock->Release();
            frame = ContentBlurFrame{};
            return;
        }

        dev->SetVertexShader(nullptr);
        dev->SetVertexDeclaration(nullptr);
        dev->SetFVF(kBlurFvf);
        dev->SetPixelShader(shader);
        const float constants[4] = { 1.0f / screenW, 1.0f / screenH, frame.weight * 3.5f, 1.0f };
        dev->SetPixelShaderConstantF(0, constants, 1);

        for (DWORD stage = 1; stage < 4; ++stage) {
            dev->SetTextureStageState(stage, D3DTSS_COLOROP, D3DTOP_DISABLE);
            dev->SetTextureStageState(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        }
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        // Captured RGB is already premultiplied; composite over the scene.
        dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        dev->SetTexture(0, blurTex);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

        dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(verts.size() - 2), verts.data(), sizeof(BlurVertex));

        stateBlock->Apply();
        stateBlock->Release();
        frame = ContentBlurFrame{};
    }

    static void DrawBackdropOverlay(CRect screenRect, CRGBA tintCol = {6, 8, 12, 50}) {
        DrawRect(screenRect, tintCol);
    }

    static void DrawDot(CVector2D center, float radius, CRGBA col, int segments = 12) {
        if (radius <= 0.0f || col.a == 0) return;
        PrepareRenderState();
        IDirect3DDevice9* dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (IDirect3DPixelShader9* shader = GetRoundShader(dev)) {
            CRect rc(center.x - radius, center.y - radius, center.x + radius, center.y + radius);
            DrawRoundQuad(rc, col, radius, 0.0f, shader);
            return;
        }
        segments = (std::max)(3, segments);
        std::vector<RwIm2DVertex> verts;
        verts.reserve(segments + 2);

        RwIm2DVertex centerV;
        SetVertex(centerV, center.x, center.y, col);
        verts.push_back(centerV);

        float step = (kPi * 2.0f) / static_cast<float>(segments);
        for (int i = 0; i <= segments; ++i) {
            float a = step * i;
            RwIm2DVertex v;
            SetVertex(v, center.x + std::cos(a) * radius, center.y + std::sin(a) * radius, col);
            verts.push_back(v);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, verts.data(), static_cast<int32_t>(verts.size()));
    }

    static void DrawRectGradientV(CRect rect, CRGBA topCol, CRGBA botCol) {
        PrepareRenderState();
        RwIm2DVertex v[4];
        SetVertex(v[0], rect.left, rect.top, topCol);
        SetVertex(v[1], rect.right, rect.top, topCol);
        SetVertex(v[2], rect.left, rect.bottom, botCol);
        SetVertex(v[3], rect.right, rect.bottom, botCol);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v, 4);
    }

    static void DrawLine(CVector2D a, CVector2D b, CRGBA col, float thickness = 1.0f) {
        const float dx = b.x - a.x;
        const float dy = b.y - a.y;
        const float len = std::sqrt(dx * dx + dy * dy);
        if (len <= 0.0001f) return;
        const float nx = (-dy / len) * (thickness * 0.5f);
        const float ny = (dx / len) * (thickness * 0.5f);
        PrepareRenderState();
        RwIm2DVertex v[4];
        SetVertex(v[0], a.x - nx, a.y - ny, col);
        SetVertex(v[1], a.x + nx, a.y + ny, col);
        SetVertex(v[2], b.x - nx, b.y - ny, col);
        SetVertex(v[3], b.x + nx, b.y + ny, col);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v, 4);
    }

    static void PushClipRect(CRect rect) {
        auto dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (!dev) return;

        RECT rc = { static_cast<LONG>(rect.left), static_cast<LONG>(rect.top), static_cast<LONG>(rect.right), static_cast<LONG>(rect.bottom) };
        m_clipStack.push_back(rc);

        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, TRUE);
        dev->SetScissorRect(&rc);
    }

    static void PopClipRect() {
        auto dev = reinterpret_cast<IDirect3DDevice9*>(GetD3DDevice());
        if (!dev) return;

        if (!m_clipStack.empty()) {
            m_clipStack.pop_back();
        }

        if (m_clipStack.empty()) {
            dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        } else {
            dev->SetScissorRect(&m_clipStack.back());
        }
    }
};

} // namespace platform
} // namespace sa_ui
