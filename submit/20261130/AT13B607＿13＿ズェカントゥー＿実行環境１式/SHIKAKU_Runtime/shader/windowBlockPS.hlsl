struct WINDOW_PS_IN
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

float4 main(in WINDOW_PS_IN In) : SV_Target
{
    return float4(0.0f, 0.0f, 0.0f, In.Position.z);
}
