#include "common.hlsl"

struct LIT_VS_OUT
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldNormal : TEXCOORD1;
    float3 WorldPos : TEXCOORD2;
};

LIT_VS_OUT main(in VSONESKIN_IN In)
{
    LIT_VS_OUT Out;

    float4x4 comb = (float4x4)0;
    float wsum = 0.0;
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        wsum += In.BoneWeight[i];
        comb += BoneMatrix[In.BoneIndex[i]] * In.BoneWeight[i];
    }

    float4 pos = float4(In.Position.xyz, 1.0);
    float3 nrm = In.Normal.xyz;
    if (wsum >= 0.001)
    {
        pos = mul(pos, comb);
        nrm = mul(nrm, (float3x3)comb);
    }

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                             World._21, World._22, World._23,
                                             World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);
    float3 worldNormal = normalize(mul(normalize(nrm), normalMatrix));

    Out.Diffuse = In.Diffuse;
    Out.Position = mul(pos, wvp);
    Out.TexCoord = In.TexCoord;
    Out.WorldNormal = worldNormal;
    Out.WorldPos = mul(pos, World).xyz;
    return Out;
}
