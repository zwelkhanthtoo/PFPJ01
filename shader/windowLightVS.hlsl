#include "common.hlsl"

struct WINDOW_VS_OUT
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

WINDOW_VS_OUT main(in VS_IN In)
{
    WINDOW_VS_OUT Out;
    matrix wvp = mul(World, View);
    wvp = mul(wvp, Projection);
    Out.Position = mul(In.Position, wvp);
    Out.TexCoord = In.TexCoord;
    return Out;
}
