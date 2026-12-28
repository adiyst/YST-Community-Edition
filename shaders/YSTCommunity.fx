// SPDX-License-Identifier: GPL-3.0-only
uniform float Saturation < hidden = true; > = 1.0;
uniform float Contrast < hidden = true; > = 1.0;
uniform float Brightness    < hidden = true; > = 1.0;
uniform float NightLift     < hidden = true; > = 0.0;
uniform float ShadowLift    < hidden = true; > = 0.0;

texture YstBackBuffer : COLOR;
sampler YstColor { Texture = YstBackBuffer; };
// Luma of the frame; the 1x1 mip holds its average.
texture YstLumaTex { Width = 256; Height = 256; Format = R16F; MipLevels = 9; };
sampler YstLuma { Texture = YstLumaTex; };
// Scene brightness smoothed over time (about half a second), so headlights do not make Brighter nights flicker.
// Two 1x1 textures because a pass cannot read the texture it writes.
texture YstAdaptTex { Format = R16F; };
sampler YstAdapt { Texture = YstAdaptTex; };
texture YstAdaptPrevTex { Format = R16F; };
sampler YstAdaptPrev { Texture = YstAdaptPrevTex; };

static const float3 LUMA = float3(0.2126, 0.7152, 0.0722);

void PostProcessVS(in uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD)
{
	uv = float2((id == 2) ? 2.0 : 0.0, (id == 1) ? 2.0 : 0.0);
	pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

float LumaPS(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	return dot(tex2D(YstColor, uv).rgb, LUMA);
}

float AdaptPS(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	const float now = tex2Dlod(YstLuma, float4(0.5, 0.5, 0, 8)).x;
	const float before = tex2Dlod(YstAdaptPrev, float4(0.5, 0.5, 0, 0)).x;
	return before <= 0.0 ? now : lerp(before, now, 0.06); // first frame: start at the real brightness, no flash
}

float AdaptCopyPS(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	return tex2Dlod(YstAdapt, float4(0.5, 0.5, 0, 0)).x;
}

float3 MainPS(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	float3 col = tex2D(YstColor, uv).rgb;

	// Brighter nights: lifts the image more the darker the scene is on average. A lit GTA night (street lights,
	// HUD) averages about 10-30% brightness and daylight 35% or more, so the lift is full at 10% and gone at 32%.
	const float scene = tex2Dlod(YstAdapt, float4(0.5, 0.5, 0, 0)).x;
	const float night = (1.0 - smoothstep(0.10, 0.32, scene)) * NightLift;
	col = pow(saturate(col), 1.0 / (1.0 + night * 1.2));

	// Lighter shadows: lifts only the dark tones.
	const float l = dot(col, LUMA);
	const float w = 1.0 - smoothstep(0.0, 0.35, l);
	col += (col * 0.9 + 0.025) * w * ShadowLift;

	col = lerp(dot(col, LUMA).xxx, col, Saturation);
	col = (col - 0.5) * Contrast + 0.5;
	return saturate(col * Brightness);
}
technique YSTCommunity < hidden = true; ui_label = "YST Community"; >
{
	pass Luma { VertexShader = PostProcessVS; PixelShader = LumaPS; RenderTarget = YstLumaTex; }
	pass Adapt { VertexShader = PostProcessVS; PixelShader = AdaptPS; RenderTarget = YstAdaptTex; }
	pass AdaptCopy { VertexShader = PostProcessVS; PixelShader = AdaptCopyPS; RenderTarget = YstAdaptPrevTex; }
	pass Main { VertexShader = PostProcessVS; PixelShader = MainPS; }
}
