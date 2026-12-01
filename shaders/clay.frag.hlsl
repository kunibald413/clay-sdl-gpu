Texture2D<float4> u_tex : register(t0, space2);
SamplerState u_sampler  : register(s0, space2);

struct PSInput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
    float4 color    : TEXCOORD1;
    float2 size     : TEXCOORD2;
    float4 radii    : TEXCOORD3;
    float4 borders  : TEXCOORD4;
    nointerpolation uint type : TEXCOORD5;
};

// p = point relative to box center (+X right, +Y down)
// b = half box size
// r = (bottomRight, topRight, bottomLeft, topLeft)
float sdRoundedBox(float2 p, float2 b, float4 r) {
    float2 rx = (p.x > 0.0f) ? r.xy : r.zw;
    float radius = (p.y > 0.0f) ? rx.x : rx.y;
    radius = min(radius, min(b.x, b.y));
    float2 q = abs(p) - b + radius;
    return min(max(q.x, q.y), 0.0f) + length(max(q, 0.0f)) - radius;
}

float4 main(PSInput input) : SV_Target0 {
    if (input.type == 1u) {
        float alpha = u_tex.Sample(u_sampler, input.uv).r;
        return float4(input.color.rgb, input.color.a * alpha);
    }

    if (input.type == 2u) {
        return u_tex.Sample(u_sampler, input.uv) * input.color;
    }

    // Local coordinates relative to box center in logical pixels (+X right, +Y down)
    float2 half_size = input.size * 0.5f;
    float2 p = (input.uv - 0.5f) * input.size;

    // input.radii is (topLeft, topRight, bottomRight, bottomLeft)
    // Reorder to (bottomRight, topRight, bottomLeft, topLeft) for +Y down
    float4 r = float4(input.radii.z, input.radii.y, input.radii.w, input.radii.x);
    float d_outer = sdRoundedBox(p, half_size, r);

    float aa = max(fwidth(d_outer), 0.5f);
    float alpha = 1.0f - smoothstep(-aa, aa, d_outer);

    if (any(input.borders > float4(0.0f, 0.0f, 0.0f, 0.0f))) {
        float2 inner_offset = float2(input.borders.x - input.borders.y, input.borders.z - input.borders.w) * 0.5f;
        float2 inner_half   = half_size - float2(input.borders.x + input.borders.y, input.borders.z + input.borders.w) * 0.5f;
        float4 inner_r      = max(r - float4(
            max(input.borders.y, input.borders.w),
            max(input.borders.y, input.borders.z),
            max(input.borders.x, input.borders.w),
            max(input.borders.x, input.borders.z)
        ), 0.0f);

        float d_inner = sdRoundedBox(p - inner_offset, max(inner_half, 0.0f), inner_r);
        float inner_alpha = smoothstep(-aa, aa, d_inner);
        alpha *= inner_alpha;
    }

    return float4(input.color.rgb, input.color.a * alpha);
}
