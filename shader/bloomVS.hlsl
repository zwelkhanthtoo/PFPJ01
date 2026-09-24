#include "common.hlsl"

PS_IN main(in VS_IN In)
{
    PS_IN Out;
    Out.Position = float4(In.Position.xy, 0.0, 1.0);
    Out.TexCoord = In.TexCoord;
    Out.Diffuse = float4(1.0, 1.0, 1.0, 1.0);
    return Out;
}
