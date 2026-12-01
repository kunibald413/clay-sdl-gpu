cbuffer UniformBlock : register(b0, space1) {
    float4x4 proj;
};

struct VSInput {
    [[vk::location(0)]] float2 pos     : TEXCOORD0;
    [[vk::location(1)]] float2 uv      : TEXCOORD1;
    [[vk::location(2)]] float4 color   : TEXCOORD2;
    [[vk::location(3)]] float4 rect    : TEXCOORD3;
    [[vk::location(4)]] float4 radii   : TEXCOORD4;
    [[vk::location(5)]] float4 borders : TEXCOORD5;
    [[vk::location(6)]] uint   type    : TEXCOORD6;
};

struct VSOutput {
    float4 position : SV_Position;
    float2 uv       : TEXCOORD0;
    float4 color    : TEXCOORD1;
    float2 size     : TEXCOORD2;
    float4 radii    : TEXCOORD3;
    float4 borders  : TEXCOORD4;
    nointerpolation uint type : TEXCOORD5;
};

VSOutput main(VSInput input) {
    VSOutput output;
    output.position = mul(proj, float4(input.pos, 0.0f, 1.0f));
    output.uv       = input.uv;
    output.color    = input.color;
    output.size     = input.rect.zw;
    output.radii    = input.radii;
    output.borders  = input.borders;
    output.type     = input.type;
    return output;
}
