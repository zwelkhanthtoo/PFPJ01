#include "common.hlsl"

struct LIT_VS_OUT
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldNormal : TEXCOORD1;
    float3 WorldPos : TEXCOORD2;
};

LIT_VS_OUT main(in VS_IN In)
{
    LIT_VS_OUT Out;

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                             World._21, World._22, World._23,
                                             World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));

    Out.Diffuse = In.Diffuse;
    Out.Position = mul(In.Position, wvp);
    Out.TexCoord = In.TexCoord;
    Out.WorldNormal = worldNormal;
    Out.WorldPos = mul(In.Position, World).xyz;
    return Out;
}
