#include "common.hlsl"

struct BLOOM_LIT_PS_IN
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldPos : TEXCOORD1;
    float3 Normal : TEXCOORD2;
};

BLOOM_LIT_PS_IN main(in VS_IN In)
{
    BLOOM_LIT_PS_IN Out;

    matrix wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    float3x3 normalMatrix = Inverse3x3(float3x3(
        World._11, World._12, World._13,
        World._21, World._22, World._23,
        World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    Out.Position = mul(In.Position, wvp);
    Out.WorldPos = mul(In.Position, World).xyz;
    Out.Normal = normalize(mul(In.Normal.xyz, normalMatrix));
    Out.TexCoord = In.TexCoord;
    Out.Diffuse = In.Diffuse;
    return Out;
}
