cbuffer FrameConstant : register(b0)
{
    float4x4 view;
    float4x4 projection;
};

cbuffer ObjectConstant : register(b1)
{
    float4x4 world;
    float4 color;
};

struct VSInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
};

struct PSInput
{
    float4 position : SV_Position;
    float3 normalW : NORMAL;
};

PSInput VSMain(VSInput input)
{
    PSInput o;
    float4 posW = mul(float4(input.position, 1.0f), world);
    float4 posV = mul(posW, view);
    o.position = mul(posV, projection);
    o.normalW = mul(input.normal, (float3x3)world);
    return o;
}

// Simple directional light (ambient + Lambert diffuse)
float4 PSMain(PSInput input) : SV_Target
{
    const float3 lightDir = normalize(float3(-0.4f, -1.0f, 0.6f));
    const float ambient = 0.3f;

    float3 n = normalize(input.normalW);
    float diffuse = saturate(dot(n, -lightDir));
    float3 lit = color.rgb * (ambient + (1.0f - ambient) * diffuse);
    return float4(lit, color.a);
}

// Unlit: outputs the object color as-is (selection wireframe)
float4 PSUnlit(PSInput input) : SV_Target
{
    return color;
}
