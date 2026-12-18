// Light-space slice rendering adapted from G-String's gstring_light_volumetrics.
#include "../cpp_lux_shared.h"
#include "lux_volumetric_light_vs30.inc"
#include "lux_volumetric_light_ps30.inc"

BEGIN_VS_SHADER(LUX_VolumetricLight, "Projected texture scattering in air")
SHADER_INFO_GEOMETRY("Light-space slices from env_projectedtexture.")
SHADER_INFO_D3D(LUX_SHADERINFO_SM30)
BEGIN_SHADER_PARAMS
END_SHADER_PARAMS

SHADER_INIT_PARAMS()
{
	SetFlag(MATERIAL_VAR_NO_DEBUG_OVERRIDE);
}

SHADER_FALLBACK
{
	return 0;
}

SHADER_INIT
{
}

SHADER_DRAW
{
	SHADOW_STATE
	{
		SetInitialShadowState();
		DisableFog();
		EnableAlphaBlending(SHADER_BLEND_ONE, SHADER_BLEND_ONE);
		pShaderShadow->EnableAlphaWrites(false);
		pShaderShadow->EnableSRGBWrite(true);
		// Position alone is below Source's 16-byte minimum vertex stride.
		pShaderShadow->VertexShaderVertexFormat(VERTEX_POSITION, 1, NULL, 0);

		EnableSampler(SHADER_SAMPLER0, true);
		EnableSampler(SHADER_SAMPLER1, false);
		pShaderShadow->SetShadowDepthFiltering(SHADER_SAMPLER1);
		EnableSampler(SHADER_SAMPLER2, false);

		DECLARE_STATIC_VERTEX_SHADER(lux_volumetric_light_vs30);
		SET_STATIC_VERTEX_SHADER(lux_volumetric_light_vs30);
		DECLARE_STATIC_PIXEL_SHADER(lux_volumetric_light_ps30);
		SET_STATIC_PIXEL_SHADER_COMBO(FLASHLIGHTDEPTHFILTERMODE, GetDesiredShadowFilter());
		SET_STATIC_PIXEL_SHADER(lux_volumetric_light_ps30);
	}

	DYNAMIC_STATE
	{
		if (!pShaderAPI->InFlashlightMode())
		{
			Draw(false);
			return;
		}

		VMatrix worldToTexture;
		ITexture *pDepth = NULL;
		const FlashlightState_t &light = pShaderAPI->GetFlashlightStateEx(worldToTexture, &pDepth);
		if (!pDepth || !light.m_pSpotlightTexture)
		{
			Draw(false);
			return;
		}

		BindTexture(SHADER_SAMPLER0, light.m_pSpotlightTexture, light.m_nSpotlightTextureFrame);
		BindTexture(SHADER_SAMPLER1, pDepth, 0);
		BindTexture(SHADER_SAMPLER2, TEXTURE_FRAME_BUFFER_FULL_DEPTH);

		LoadViewportTransformScaledIntoVertexShaderConstant(LUX_VS_FLOAT_SET0_0);
		pShaderAPI->SetVertexShaderConstant(LUX_VS_FLOAT_SET1_0, worldToTexture.Base(), 4);
		pShaderAPI->SetPixelShaderConstant(REGISTER_FLOAT_000, light.m_Color);
		const float attenuation[4] = { light.m_fConstantAtten, light.m_fLinearAtten, light.m_fQuadraticAtten, light.m_FarZ };
		pShaderAPI->SetPixelShaderConstant(REGISTER_FLOAT_001, attenuation);
		pShaderAPI->SetDepthFeatheringPixelShaderConstant(REGISTER_FLOAT_003, 32.0f);

		DECLARE_DYNAMIC_VERTEX_SHADER(lux_volumetric_light_vs30);
		SET_DYNAMIC_VERTEX_SHADER(lux_volumetric_light_vs30);
		DECLARE_DYNAMIC_PIXEL_SHADER(lux_volumetric_light_ps30);
		SET_DYNAMIC_PIXEL_SHADER(lux_volumetric_light_ps30);
	}
	Draw();
}
END_SHADER
