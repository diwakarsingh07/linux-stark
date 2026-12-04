#version 300 es
#define ALLOW_INCLUDES
#extension GL_ARB_shading_language_include : enable

precision     highp float;
in vec2       v_texcoord;

uniform mat3  targetPrimariesXYZ;

uniform vec2  fullSizeUntransformed;
uniform float radiusOuter;
uniform float thick;

// Gradients are in OkLabA!!!! {l, a, b, alpha}
uniform vec4  gradient[10];
uniform vec4  gradient2[10];
uniform int   gradientLength;
uniform int   gradient2Length;
uniform float angle;
uniform float angle2;
uniform float gradientLerp;
uniform float alpha;

uniform float radius;
uniform float roundingPower;
uniform vec2  topLeft;
uniform vec2  fullSize;
#include "defines.h"

const int sourceTF = SOURCE_TF;
const int targetTF = TARGET_TF;

#include "rounding.glsl"
#include "CM.glsl"
#include "border.glsl"

layout(location = 0) out vec4 fragColor;
#if USE_MIRROR
layout(location = 1) out vec4 mirrorColor;
#endif
void main() {
#if USE_MIRROR
    vec4[2] pixColors =
#else
    fragColor =
#endif
        getBorder(v_texcoord, alpha, fullSizeUntransformed, radiusOuter, thick, radius, roundingPower, topLeft, fullSize, gradientLength, gradient, angle, gradient2Length,
                  gradient2, angle2, gradientLerp
#if USE_CM
                  ,
                  sourceTF, targetTF, convertMatrix, srcTFRange, dstTFRange
#if USE_ICC
                  ,
                  iccLut3D, iccLutSize
#else
#if USE_TONEMAP || USE_SDR_MOD
                  ,
                  targetPrimariesXYZ
#endif
#if USE_TONEMAP
                  ,
                  maxLuminance, dstMaxLuminance, dstRefLuminance, srcRefLuminance, tonemapMode
#endif
#if USE_SDR_MOD
                  ,
                  sdrSaturation, sdrBrightnessMultiplier
#endif
#endif
#endif
        );
#if USE_MIRROR
    fragColor   = pixColors[0];
    mirrorColor = pixColors[1];
#endif
    vec2 px = v_texcoord * fullSizeUntransformed;
    vec2 edge = min(px, fullSizeUntransformed - px);
    float depth = min(edge.x, edge.y) / max(thick, 1.0);
    float along = px.y < fullSizeUntransformed.y * 0.5 ? px.x : fullSizeUntransformed.x - px.x;
    float unit = max(thick, 1.0);
    float ramp = clamp(along / unit - 14.0, 0.0, 0.32);
    float outer = 1.0 - smoothstep(0.10, 0.24, abs(depth - 0.18));
    float inner = 1.0 - smoothstep(0.08, 0.18, abs(depth - 0.62 - ramp));
    float stripe = step(2.0, along/unit) * step(along/unit, 12.0)
                 * step(0.48, fract((along / unit - depth) * 0.85))
                 * step(edge.y, edge.x);
    float gain = mix(0.22, 1.0, max(stripe, max(outer, inner)));
    fragColor.rgb *= gain;
#if USE_MIRROR
    mirrorColor.rgb *= gain;
#endif
}
