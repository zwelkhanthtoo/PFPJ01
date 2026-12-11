#include "common.hlsl"

// Title/menu skinned hero: soft shading only (no Material multiply in VS).
PS_IN main(in VSONESKIN_IN In)
{
    PS_IN Out;

    float4x4 comb = (float4x4)0;
    float wsum = 0.0;
    for (int i = 0; i < 4; i++)
    {
        wsum += In.BoneWeight[i];
        comb += BoneMatrix[In.BoneIndex[i]] * In.BoneWeight[i];
    }

    float4 posSkinned;
    if (wsum < 0.001)
    {
        posSkinned = float4(In.Position.xyz, 1.0);
    }
    else
    {
        posSkinned = mul(float4(In.Position.xyz, 1.0), comb);
    }

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    float3 worldNormal = normalize(mul(In.Normal.xyz, (float3x3)World));
    float ndotl = -dot(normalize(Light.Direction.xyz), worldNormal);
    float shade = saturate(ndotl * 0.42 + 0.58);

    Out.Diffuse = float4(shade, shade, shade * 1.06, 1.0);
    Out.Position = mul(posSkinned, wvp);
    Out.TexCoord = In.TexCoord;
    return Out;
}