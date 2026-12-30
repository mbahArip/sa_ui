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

    static void DrawBackdropOverlay(CRect screenRect, CRGBA tintCol = {6, 8, 12, 50}) {
        DrawRect(screenRect, tintCol);
    }

    static void DrawCheckmark(CVector2D pos, float size, CRGBA col, float thickness = 1.8f) {
        PrepareRenderState();
        float x1 = pos.x + size * 0.22f, y1 = pos.y + size * 0.52f;
        float x2 = pos.x + size * 0.44f, y2 = pos.y + size * 0.76f;
        float x3 = pos.x + size * 0.80f, y3 = pos.y + size * 0.26f;

        auto DrawSegment = [&](float ax, float ay, float bx, float by) {
            float dx = bx - ax;
            float dy = by - ay;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len <= 0.0001f) return;
            float nx = (-dy / len) * (thickness * 0.5f);
            float ny = (dx / len) * (thickness * 0.5f);

            RwIm2DVertex v[4];
            SetVertex(v[0], ax - nx, ay - ny, col);
            SetVertex(v[1], ax + nx, ay + ny, col);
            SetVertex(v[2], bx - nx, by - ny, col);
            SetVertex(v[3], bx + nx, by + ny, col);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v, 4);
        };

        DrawSegment(x1, y1, x2, y2);
        DrawSegment(x2, y2, x3, y3);
    }

    static void DrawDot(CVector2D center, float radius, CRGBA col, int segments = 12) {
        if (radius <= 0.0f) return;
        segments = (std::max)(3, segments);
        PrepareRenderState();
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

    enum class ChevronDir {
        Up,
        Down,
        Left,
        Right
    };

    static void DrawChevron(CVector2D center, float size, ChevronDir dir, CRGBA col, float thickness = 1.3f) {
        PrepareRenderState();
        float w = size * 0.45f;
        float h = size * 0.50f;
        float t = thickness;

        CVector2D ptTip(0, 0), ptArm1(0, 0), ptArm2(0, 0);
        CVector2D inTip(0, 0), inArm1(0, 0), inArm2(0, 0);

        switch (dir) {
        case ChevronDir::Left:
            ptTip  = { center.x - w, center.y };
            ptArm1 = { center.x + w * 0.6f, center.y - h };
            ptArm2 = { center.x + w * 0.6f, center.y + h };
            inTip  = { center.x - w + t * 1.6f, center.y };
            inArm1 = { center.x + w * 0.6f, center.y - h + t * 1.4f };
            inArm2 = { center.x + w * 0.6f, center.y + h - t * 1.4f };
            break;
        case ChevronDir::Right:
            ptTip  = { center.x + w, center.y };
            ptArm1 = { center.x - w * 0.6f, center.y - h };
            ptArm2 = { center.x - w * 0.6f, center.y + h };
            inTip  = { center.x + w - t * 1.6f, center.y };
            inArm1 = { center.x - w * 0.6f, center.y - h + t * 1.4f };
            inArm2 = { center.x - w * 0.6f, center.y + h - t * 1.4f };
            break;
        case ChevronDir::Up:
            ptTip  = { center.x, center.y - h };
            ptArm1 = { center.x - w, center.y + h * 0.6f };
            ptArm2 = { center.x + w, center.y + h * 0.6f };
            inTip  = { center.x, center.y - h + t * 1.6f };
            inArm1 = { center.x - w + t * 1.4f, center.y + h * 0.6f };
            inArm2 = { center.x + w - t * 1.4f, center.y + h * 0.6f };
            break;
        case ChevronDir::Down:
            ptTip  = { center.x, center.y + h };
            ptArm1 = { center.x - w, center.y - h * 0.6f };
            ptArm2 = { center.x + w, center.y - h * 0.6f };
            inTip  = { center.x, center.y + h - t * 1.6f };
            inArm1 = { center.x - w + t * 1.4f, center.y - h * 0.6f };
            inArm2 = { center.x + w - t * 1.4f, center.y - h * 0.6f };
            break;
        }

        RwIm2DVertex v[6];
        SetVertex(v[0], ptArm1.x, ptArm1.y, col);
        SetVertex(v[1], inArm1.x, inArm1.y, col);
        SetVertex(v[2], ptTip.x,  ptTip.y,  col);
        SetVertex(v[3], inTip.x,  inTip.y,  col);
        SetVertex(v[4], ptArm2.x, ptArm2.y, col);
        SetVertex(v[5], inArm2.x, inArm2.y, col);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, v, 6);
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
