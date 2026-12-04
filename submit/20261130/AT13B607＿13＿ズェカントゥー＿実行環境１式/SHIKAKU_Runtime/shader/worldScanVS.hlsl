#include "common.hlsl"

struct SCAN_VS_OUT
{
    float4 Position : SV_POSITION;
    float ClipW : TEXCOORD0;
};

SCAN_VS_OUT main(in VS_IN In)
{
    SCAN_VS_OUT Out;

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);

    Out.Position = mul(In.Position, wvp);
    Out.ClipW = Out.Position.w;
    return Out;
}
