#include "common.hlsl"

cbuffer PointLight : register(b8)
{
    float3 PointLightPos;
    float PointLightIntensity;
    float3 PointLightColor;
    float PointLightAtten;
};

PS_IN main(in VS_IN In)
{
    PS_IN Out;

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    float3x3 normalMatrix = Inverse3x3(float3x3(World._11, World._12, World._13,
                                             World._21, World._22, World._23,
                                             World._31, World._32, World._33));
    normalMatrix = transpose(normalMatrix);

    float3 worldNormal = normalize(mul(In.Normal.xyz, normalMatrix));
    float3 worldPos = mul(In.Position, World).xyz;

    float fill = saturate(-dot(Light.Direction.xyz, worldNormal));
    Out.Diffuse.xyz = In.Diffuse.xyz * Material.Diffuse.xyz * fill * Light.Diffuse.xyz;
    Out.Diffuse.xyz += In.Diffuse.xyz * Material.Ambient.xyz * Light.Ambient.xyz;
    Out.Diffuse.xyz += Material.Emission.xyz;

    float3 toLight = PointLightPos - worldPos;
    float dist = length(toLight);
    float3 L = toLight / max(dist, 0.0001);
    float ndl = saturate(dot(worldNormal, L));
    float atten = PointLightIntensity / (1.0 + PointLightAtten * dist * dist);
    Out.Diffuse.xyz += In.Diffuse.xyz * Material.Diffuse.xyz * PointLightColor * ndl * atten;

    Out.Diffuse.a = In.Diffuse.a * Material.Diffuse.a;
    Out.Position = mul(In.Position, wvp);
    Out.TexCoord = In.TexCoord;
    return Out;
}
