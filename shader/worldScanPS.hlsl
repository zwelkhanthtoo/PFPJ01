Texture2D SceneDepth : register(t1);
SamplerState DepthSampler : register(s1);

cbuffer ScanBuffer : register(b7)
{
    float4 ScanColor;
    float ScanThickness;
    float ScanPower;
    float ScanNear;
    float ScanFar;
    float2 ScreenSize;
    float InteriorStrength;
    float Padding;
};

struct SCAN_PS_IN
{
    float4 Position : SV_POSITION;
    float ClipW : TEXCOORD0;
};

float LinearEyeDepth(float hwDepth)
{
    float z = saturate(hwDepth);
    return (ScanNear * ScanFar) / (ScanFar - z * (ScanFar - ScanNear));
}

float4 main(SCAN_PS_IN In) : SV_Target
{
    float2 uv = In.Position.xy / ScreenSize;
    float sceneZ = SceneDepth.Sample(DepthSampler, uv).r;
    float sceneEye = LinearEyeDepth(sceneZ);
    float sphereEye = max(In.ClipW, ScanNear);

    float thickness = max(ScanThickness, 0.01);
    float rim = saturate(1.0 - abs(sceneEye - sphereEye) / thickness);
    rim = pow(rim, max(ScanPower, 0.01));

    float interior = 0.0;
    if (sceneEye > sphereEye)
    {
        interior = InteriorStrength;
    }

    float alpha = saturate(rim + interior);
    float3 rgb = ScanColor.rgb * (rim * 1.35 + interior);
    return float4(rgb, alpha * ScanColor.a);
}
