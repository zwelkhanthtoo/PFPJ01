#include "common.hlsl"
#include "hallLight.hlsli"

struct LIT_PS_IN
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldNormal : TEXCOORD1;
    float3 WorldPos : TEXCOORD2;
};

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);
Texture2D g_WindowLight : register(t1);
SamplerState g_WindowSampler : register(s1);

float CasterShadow(float3 worldPos)
{
    float4 clip = mul(float4(worldPos, 1.0f), LightVP);
    float invW = 1.0f / max(clip.w, 0.0001f);
    float2 uv = clip.xy * invW * float2(0.5f, -0.5f) + 0.5f;
    float depth = clip.z * invW;
    float2 texel = float2(2.0f / 1024.0f, 2.0f / 1024.0f);
    float lit = 0.0f;
    float weight = 0.0f;
    [unroll]
    for (int y = -2; y <= 2; ++y)
    {
        [unroll]
        for (int x = -2; x <= 2; ++x)
        {
            float2 sampleUv = uv + float2(x, y) * texel;
            if (sampleUv.x < 0.0f || sampleUv.x > 1.0f || sampleUv.y < 0.0f || sampleUv.y > 1.0f)
            {
                continue;
            }
            float caster = g_WindowLight.SampleLevel(g_WindowSampler, sampleUv, 0).a;
            if (!(caster < 0.999f && depth > caster + 0.0035f))
            {
                lit += 1.0f;
            }
            weight += 1.0f;
        }
    }
    if (weight < 0.5f)
    {
        return 0.0f;
    }
    return lit / weight;
}

float3 WindowTransmit(float3 worldPos)
{
    return CasterShadow(worldPos);
}

float LocalShadow(int index, float3 worldPos, float3 N)
{
    if (LocalDepth[index].z < 0.5f)
    {
        return 1.0f;
    }
    float4 clip = mul(float4(worldPos + N * 0.04f, 1.0f), LocalVP[index]);
    if (clip.w < 0.15f)
    {
        return 1.0f;
    }
    float2 uv = clip.xy / clip.w * float2(0.5f, -0.5f) + 0.5f;
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
    {
        return 1.0f;
    }
    // Move the point a little toward the light, in world units.
    float depth = LocalDepth[index].x + LocalDepth[index].y / max(clip.w - 0.05f, 0.1f);
    float lit = 0.0f;
    [unroll]
    for (int y = -2; y <= 2; ++y)
    {
        [unroll]
        for (int x = -2; x <= 2; ++x)
        {
            float2 at = uv + float2(x, y) * (1.3f / 1024.0f);
            lit += g_LocalShadow.SampleCmpLevelZero(g_LocalSampler, float3(at, index), depth);
        }
    }
    return lit / 25.0f;
}

float2 Disc(int i, int count, float turn)
{
    float a = i * 2.3999632f + turn;
    return float2(cos(a), sin(a)) * sqrt((i + 0.5f) / count);
}

// Sharp where the caster touches the surface, wider with the distance between them.
float SoftLocalShadow(int index, float3 worldPos, float3 N, float lightSize, float turn)
{
    if (LocalDepth[index].z < 0.5f)
    {
        return 1.0f;
    }
    float4 clip = mul(float4(worldPos + N * 0.04f, 1.0f), LocalVP[index]);
    if (clip.w < 0.15f)
    {
        return 1.0f;
    }
    float2 uv = clip.xy / clip.w * float2(0.5f, -0.5f) + 0.5f;
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
    {
        return 1.0f;
    }
    float here = clip.w - 0.05f;
    float spread = LocalDepth[index].w * lightSize;
    float search = min(spread / max(here, 0.3f), 0.04f);
    float sum = 0.0f;
    float count = 0.0f;
    [unroll]
    for (int i = 0; i < 12; ++i)
    {
        float2 at = saturate(uv + Disc(i, 12, turn) * search);
        float d = g_LocalShadow.Load(int4(min(at * 1024.0f, 1023.0f), index, 0)).r;
        float far = LocalDepth[index].y / min(d - LocalDepth[index].x, -0.00001f);
        if (far < here)
        {
            sum += far;
            count += 1.0f;
        }
    }
    if (count < 0.5f)
    {
        return 1.0f;
    }
    float caster = sum / count;
    float radius = clamp(spread * (here - caster) / max(caster * here, 0.05f), 0.0009f, 0.04f);
    float depth = LocalDepth[index].x + LocalDepth[index].y / max(here, 0.1f);
    float lit = 0.0f;
    [unroll]
    for (int j = 0; j < 20; ++j)
    {
        lit += g_LocalShadow.SampleCmpLevelZero(g_LocalSampler, float3(uv + Disc(j, 20, turn) * radius, index), depth);
    }
    return lit / 20.0f;
}

float SoftMoonShadow(float3 worldPos, float turn)
{
    float4 clip = mul(float4(worldPos, 1.0f), LightVP);
    float invW = 1.0f / max(clip.w, 0.0001f);
    float2 uv = clip.xy * invW * float2(0.5f, -0.5f) + 0.5f;
    float depth = clip.z * invW;
    if (uv.x < 0.0f || uv.x > 1.0f || uv.y < 0.0f || uv.y > 1.0f)
    {
        return 0.0f;
    }
    float sum = 0.0f;
    float count = 0.0f;
    [unroll]
    for (int i = 0; i < 12; ++i)
    {
        float d = g_WindowLight.SampleLevel(g_WindowSampler, uv + Disc(i, 12, turn) * (5.0f / 1024.0f), 0).a;
        if (d < 0.999f && depth > d + 0.0035f)
        {
            sum += d;
            count += 1.0f;
        }
    }
    if (count < 0.5f)
    {
        return 1.0f;
    }
    float radius = clamp((depth - sum / count) * 14.0f, 0.9f, 5.0f) / 1024.0f;
    float lit = 0.0f;
    [unroll]
    for (int j = 0; j < 20; ++j)
    {
        float d = g_WindowLight.SampleLevel(g_WindowSampler, uv + Disc(j, 20, turn) * radius, 0).a;
        lit += (d < 0.999f && depth > d + 0.0035f) ? 0.0f : 1.0f;
    }
    return lit / 20.0f;
}

// Light that comes back off the lit floor. No shadows, so it stays weak.
float3 BounceFrom(float3 from, float3 light, float falloff, float3 worldPos, float3 N)
{
    float3 d = from - worldPos;
    float dist = max(length(d), 0.001f);
    return light * (0.5f + 0.5f * dot(N, d / dist)) / (1.0f + dist * dist * falloff);
}

float ContactDark(float3 worldPos, float3 N)
{
    float open = 1.0f;
    [unroll]
    for (int i = 0; i < 2; ++i)
    {
        float2 d = worldPos.xz - Figure[i].xy;
        float near = exp(-dot(d, d) / max(Figure[i].z * Figure[i].z, 0.001f));
        open *= 1.0f - Figure[i].w * near * saturate(N.y) * saturate(1.0f - worldPos.y * 2.0f);
    }
    return open;
}

float3 LanternLight(float3 worldPos, float3 N, float3 albedo, float turn, out float3 limitLine)
{
    limitLine = float3(0.0f, 0.0f, 0.0f);
    if (LanternPos.w <= 0.0f)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }
    float3 toLamp = LanternPos.xyz - worldPos;
    float lampDist = max(length(toLamp), 0.001f);
    float facing = dot(N, toLamp / lampDist);

    // A small warm pool around the lantern itself.
    float glow = saturate(1.0f - lampDist / max(LanternShape.y, 0.001f));
    float light = glow * glow * saturate(0.3f + 0.7f * facing) * 1.6f;

    float2 away = worldPos.xz - LanternEye.xz;
    float dist = length(away);
    float ang = atan2(-away.y, away.x + (dist < 0.001f ? 0.001f : 0.0f)) - LanternEye.w;
    ang -= 6.2831853f * round(ang / 6.2831853f);
    float halfAngle = max(LanternShape.x, 0.001f);
    float off = abs(ang) / halfAngle;
    float edgeLine = 0.0f;
    if (off < 1.0f)
    {
        float ray = (ang / halfAngle * 0.5f + 0.5f) * 63.0f;
        int first = (int)floor(ray);
        float reach = lerp(LanternReachAt(first), LanternReachAt(first + 1), ray - first);
        float range = max(LanternColor.w, 0.001f);
        // A little past the cut, so the face of a wall is lit too.
        bool open = dist < reach + 0.2f;
        if (open && dist < range)
        {
            float side = 1.0f - smoothstep(0.72f, 1.0f, off);
            float fade = 1.0f - 0.6f * dist / range;
            fade *= 1.0f - smoothstep(0.86f, 1.0f, dist / range);
            // The beam opens upward only a little, so it does not climb a wall to the ceiling.
            float rise = (worldPos.y - LanternPos.y) / max(length(LanternPos.xz - worldPos.xz), 0.4f);
            fade *= 1.0f - smoothstep(0.25f, 0.85f, rise);
            light += side * fade * saturate(0.45f + 0.55f * facing) * smoothstep(0.2f, 1.0f, dist);
        }

        // On the floor, a thin line marks how far he can see the player right now.
        // It goes past the light of the lantern when the player stands in a lit place.
        float limit = LanternEye.y;
        if (open && N.y > 0.7f && worldPos.y < 0.5f && dist < limit)
        {
            float rim = max(
                smoothstep(limit - 0.12f, limit - 0.06f, dist),
                smoothstep(0.10f, 0.05f, (1.0f - off) * halfAngle * dist));
            edgeLine = rim * LanternShape.z * smoothstep(0.6f, 1.6f, dist);
        }
    }
    limitLine = (LanternColor.rgb * 0.6f + 0.4f) * edgeLine;
    if (light <= 0.0f)
    {
        return float3(0.0f, 0.0f, 0.0f);
    }
    if (Mood > 0.5f)
    {
        return albedo * ToLight(LanternColor.rgb) * light * LanternPos.w * SoftLocalShadow(2, worldPos, N, 0.16f, turn);
    }
    return albedo * LanternColor.rgb * light * LocalShadow(2, worldPos, N) * LanternPos.w;
}

// ---- Surfaces the shader paints. DojoScene marks them in Material.Emission.a. ----
static const int kMarkPaper = 2;
static const int kMarkWall = 3;
static const int kMarkSky = 5;

float Hash21(float2 p)
{
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

float Noise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0f - 2.0f * f);
    return lerp(lerp(Hash21(i), Hash21(i + float2(1.0f, 0.0f)), f.x),
        lerp(Hash21(i + float2(0.0f, 1.0f)), Hash21(i + 1.0f), f.x), f.y);
}

// Plaster between timber: a post every 6 units, the beam over the window, the ceiling beam, the skirting.
float3 WallAlbedo(float3 p, float3 N)
{
    float along = abs(N.z) > 0.5f ? p.x : p.z;
    float post = abs(frac(along / 6.0f + 0.5f) - 0.5f) * 6.0f;
    float beam = min(abs(p.y - 5.95f) - 0.20f, min(p.y - 0.32f, 7.75f - p.y));
    float timber = min(post - 0.22f, beam);
    float grain = Noise(float2(along * 0.7f, p.y * 11.0f)) * 0.6f + Noise(float2(along * 3.1f, p.y * 40.0f)) * 0.4f;
    float3 wood = float3(0.26f, 0.17f, 0.11f) * (0.75f + 0.45f * grain);
    float blot = 0.90f + 0.08f * Noise(float2(along, p.y) * 1.3f) + 0.04f * Noise(float2(along, p.y) * 9.0f);
    float seam = lerp(0.55f, 1.0f, smoothstep(0.0f, 0.05f, timber));
    return timber < 0.0f ? wood : float3(0.58f, 0.54f, 0.46f) * blot * seam;
}

// The night outside the window: sky, stars, the moon and two ridges of hills.
// The backdrop is a plane far behind the window, so x and y on it are enough.
float3 SkyLight(float3 p)
{
    float3 sky = lerp(float3(0.030f, 0.046f, 0.095f), float3(0.006f, 0.009f, 0.026f), saturate((p.y + 1.0f) / 11.0f));
    float2 cell = floor(p.xy * 2.5f);
    float2 inCell = frac(p.xy * 2.5f) - 0.5f + (float2(Hash21(cell + 7.1f), Hash21(cell + 3.3f)) - 0.5f) * 0.6f;
    sky += step(0.975f, Hash21(cell)) * smoothstep(0.07f, 0.0f, length(inCell)) * 0.55f * saturate(p.y * 0.5f);

    float2 toMoon = p.xy - float2(-14.0f, 2.3f);
    float d = length(toMoon);
    sky += kMoonTint * 0.10f * exp(-d * 0.9f);
    float disc = smoothstep(0.78f, 0.74f, d);
    float spots = 1.0f - 0.18f * Noise(toMoon * 3.0f + 4.0f) - 0.10f * Noise(toMoon * 7.0f);
    sky = lerp(sky, float3(1.10f, 1.05f, 0.90f) * 2.4f * spots, disc);

    float far = -0.1f + 0.9f * Noise(float2(p.x * 0.17f, 1.7f)) + 0.35f * Noise(float2(p.x * 0.60f, 5.3f));
    float nearRidge = -1.3f + 1.0f * Noise(float2(p.x * 0.24f, 9.1f)) + 0.25f * Noise(float2(p.x * 1.10f, 2.9f));
    if (p.y < far)
    {
        // Mist lies in front of the far hills, a little lit by the moon.
        sky = lerp(float3(0.010f, 0.016f, 0.034f), float3(0.024f, 0.034f, 0.062f), saturate((p.y - far + 1.2f) / 1.2f));
    }
    if (p.y < nearRidge)
    {
        sky = float3(0.003f, 0.005f, 0.010f);
    }
    return sky;
}

// floorShine: the floor is waxed, so the moon and the lamps shine on it where they light it.
float3 MoodLight(float3 albedo, float3 worldPos, float3 N, float turn, bool floorShine)
{
    float3 base = ToLight(albedo);
    // Firelight on warm wood turns red quickly, so take some colour out of the surface.
    base = lerp(dot(base, float3(0.3f, 0.59f, 0.11f)).xxx, base, 0.72f);
    float3 lightDir = normalize(Light.Direction.xyz);
    float3 moon = ToLight(Light.Diffuse.rgb) * kMoonTint;
    float contact = ContactDark(worldPos, N);

    float3 direct = float3(0.0f, 0.0f, 0.0f);
    float3 shine = float3(0.0f, 0.0f, 0.0f);
    float3 view = normalize(CameraPos.xyz - worldPos);
    float toMoon = saturate(dot(-lightDir, N));
    if (toMoon > 0.0f)
    {
        float lit = ShojiShadow > 0.5f ? SoftMoonShadow(worldPos, turn) : 1.0f;
        direct += moon * toMoon * lit;
        if (floorShine)
        {
            shine += moon * lit * 0.30f * pow(saturate(dot(N, normalize(view - lightDir))), 48.0f);
        }
    }

    float3 edge = float3(0.0f, 0.0f, 0.0f);
    // Night air: never quite black, so the player can be found in the dark.
    float3 soft = kMoonTint * (0.034f + 0.022f * N.y) + ToLight(Light.Ambient.rgb) * 0.5f;
    soft += BounceFrom(float3(MoonPool.x, 0.1f, MoonPool.y), moon * 0.06f, 0.10f, worldPos, N);

    if (Mood > 1.5f)
    {
        // The player must stay easy to find in the dark: more night light, and a cold edge.
        bool player = Mood > 2.5f;
        if (player)
        {
            soft += float3(0.07f, 0.12f, 0.21f) * (0.55f + 0.45f * N.y - 0.25f * N.z);
        }
        float side = 1.0f - saturate(dot(N, float3(0.0f, 0.22f, -0.975f)));
        edge = kMoonTint * (pow(side, 2.5f) * (0.35f + 0.65f * saturate(N.y + 0.2f)) * (player ? 0.16f : 0.025f));
    }

    [unroll]
    for (int i = 0; i < 2; ++i)
    {
        float power = LampPosIntensity[i].w;
        float3 fire = ToLight(LampColorRange[i].rgb) * kFireTint * power;
        float3 toLamp = LampPosIntensity[i].xyz - worldPos;
        float dist = max(length(toLamp), 0.001f);
        float facing = saturate(dot(N, toLamp / dist));
        float atten = saturate(1.0f - dist / max(LampColorRange[i].w, 0.001f));
        // The hiding rule (DojoScene::LightAt) calls less than about 0.5 dark. Let it look dark too.
        float level = atten * atten * power;
        float light = facing * atten * atten * smoothstep(0.25f, 1.5f, level);
        if (light * power > 0.0005f)
        {
            float3 reach = fire * light * SoftLocalShadow(i, worldPos, N, 0.30f, turn);
            direct += reach;
            if (floorShine)
            {
                shine += reach * 0.55f * pow(saturate(dot(N, normalize(view + toLamp / dist))), 14.0f) / max(facing, 0.25f);
            }
        }
        float3 pool = float3(LampPosIntensity[i].x, 0.1f, LampPosIntensity[i].z - 2.2f);
        soft += BounceFrom(pool, fire * 0.012f, 0.14f, worldPos, N);
    }
    return base * (direct * lerp(1.0f, contact, 0.5f) + soft * contact) + edge + shine * contact;
}

// Shoji paper: dark bars, and light from behind. Whoever stands between shows as a shadow on it.
float3 PaperLight(float3 albedo, float3 worldPos, float3 N, float turn, out float bars)
{
    float2 cell = abs(frac(float2(worldPos.y / 0.43f, worldPos.z / 0.56f)) - 0.5f);
    bars = (cell.x > 0.465f || cell.y > 0.465f) ? 0.22f : 1.0f;

    float3 back = worldPos - N * 0.34f;
    float3 through = float3(0.0f, 0.0f, 0.0f);
    [unroll]
    for (int i = 0; i < 2; ++i)
    {
        float power = LampPosIntensity[i].w;
        float3 toLamp = LampPosIntensity[i].xyz - back;
        float dist = max(length(toLamp), 0.001f);
        float facing = saturate(dot(-N, toLamp / dist));
        float atten = saturate(1.0f - dist / max(LampColorRange[i].w, 0.001f));
        float light = facing * atten * atten * power;
        if (light > 0.001f)
        {
            through += ToLight(LampColorRange[i].rgb) * kFireTint * light * 0.80f
                * SoftLocalShadow(i, back, -N, 0.30f, turn);
        }
    }
    if (LanternPos.w > 0.0f)
    {
        float3 toLantern = LanternPos.xyz - back;
        float dist = max(length(toLantern), 0.001f);
        float3 dir = toLantern / dist;
        float ahead = saturate(dot(-dir, float3(cos(LanternEye.w), 0.0f, -sin(LanternEye.w))));
        through += ToLight(LanternColor.rgb) * saturate(dot(-N, dir)) * LanternPos.w
            * lerp(0.06f, 0.60f, ahead) / (1.0f + dist * dist * 0.30f)
            * SoftLocalShadow(2, back, -N, 0.16f, turn);
    }
    return ToLight(albedo) * through;
}

float4 main(in LIT_PS_IN In) : SV_Target
{
    float2 uv = In.TexCoord;
    if (Material.Dummy.x > 0.5f)
    {
        float scale = max(Material.Dummy.y, 0.001f);
        float3 p = In.WorldPos * scale;
        float3 n = abs(normalize(In.WorldNormal));
        if (n.y >= n.x && n.y >= n.z)
        {
            uv = p.xz;
        }
        else if (n.x >= n.z)
        {
            uv = float2(p.z, p.y);
        }
        else
        {
            uv = float2(p.x, p.y);
        }
    }

    float4 albedo = In.Diffuse * Material.Diffuse;
    float3 ambientTint = In.Diffuse.rgb * Material.Ambient.rgb;
    if (Material.TextureEnable)
    {
        float4 tex = g_Texture.Sample(g_SamplerState, uv);
        albedo *= tex;
        ambientTint *= tex.rgb;
    }

    if (Mood > 0.5f)
    {
        int mark = (int)round(Material.Emission.a);
        if (mark == kMarkSky)
        {
            return float4(ToScreen(SkyLight(In.WorldPos)), 1.0f);
        }
        float3 normal = normalize(In.WorldNormal);
        if (mark == kMarkWall)
        {
            albedo.rgb = WallAlbedo(In.WorldPos, normal);
        }
        float turn = PixelTurn(In.Position.xy);
        float3 limit;
        bool floorShine = Mood < 1.5f && normal.y > 0.9f && In.WorldPos.y < 0.16f;
        float3 light = MoodLight(albedo.rgb, In.WorldPos, normal, turn, floorShine);
        light += LanternLight(In.WorldPos, normal, ToLight(albedo.rgb), turn, limit);
        light += ToLight(Material.Emission.rgb);
        if (mark == kMarkPaper && abs(normal.x) > 0.5f)
        {
            float bars;
            float3 paper = PaperLight(albedo.rgb, In.WorldPos, normal, turn, bars);
            light = (light + paper) * bars;
        }
        return float4(ToScreen(light) + limit, albedo.a);
    }

    float3 N = normalize(In.WorldNormal);
    float3 lightDir = normalize(Light.Direction.xyz);
    float ndotl = saturate(dot(-lightDir, N));
    float ndl = saturate(ndotl * 0.80f + 0.20f);
    float3 transmit = float3(1.0f, 1.0f, 1.0f);
    if (ShojiShadow > 0.5f)
    {
        transmit = WindowTransmit(In.WorldPos);
        ndl = ndotl;
    }

    float3 color = albedo.rgb * (ndl * transmit * Light.Diffuse.rgb);
    color += ambientTint * Light.Ambient.rgb;
    if (ShojiShadow > 0.5f)
    {
        color += albedo.rgb * float3(0.045f, 0.050f, 0.065f);
    }

    [unroll]
    for (int i = 0; i < 2; ++i)
    {
        float3 toLamp = LampPosIntensity[i].xyz - In.WorldPos;
        float dist = length(toLamp);
        float3 L = toLamp / max(dist, 0.001f);
        float facing = saturate(dot(N, L));
        float range = max(LampColorRange[i].w, 0.001f);
        float atten = saturate(1.0f - dist / range);
        atten *= atten;
        color += albedo.rgb * LampColorRange[i].rgb * facing * atten * LampPosIntensity[i].w * LocalShadow(i, In.WorldPos, N);
    }

    float3 limitLine;
    color += LanternLight(In.WorldPos, N, albedo.rgb, 0.0f, limitLine);
    color += limitLine;
    color += Material.Emission.rgb;
    return float4(color, albedo.a);
}
