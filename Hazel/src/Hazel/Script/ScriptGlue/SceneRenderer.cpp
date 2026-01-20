#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	using namespace InternalCallsHelpers;

	float SceneRenderer_GetOpacity()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetOpacity();
	}

	void SceneRenderer_SetOpacity(float opacity)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->SetOpacity(opacity);
	}

	Coral::Bool32 SceneRenderer_DepthOfField_IsEnabled()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetDOFSettings().Enabled;
	}

	void SceneRenderer_DepthOfField_SetEnabled(Coral::Bool32 enabled)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetDOFSettings().Enabled = enabled;
	}

	float SceneRenderer_DepthOfField_GetFocusDistance()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetDOFSettings().FocusDistance;
	}

	void SceneRenderer_DepthOfField_SetFocusDistance(float focusDistance)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetDOFSettings().FocusDistance = focusDistance;
	}

	float SceneRenderer_DepthOfField_GetBlurSize()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetDOFSettings().BlurSize;
	}

	void SceneRenderer_DepthOfField_SetBlurSize(float blurSize)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetDOFSettings().BlurSize = blurSize;
	}

	void SceneRenderer_GTAO_SetEffectRadius(float effectRadius)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().EffectRadius = effectRadius;
	}

	float SceneRenderer_GTAO_GetEffectRadius()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().EffectRadius;
	}

	void SceneRenderer_GTAO_SetEffectFalloffRange(float effectFalloffRange)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().EffectFalloffRange = effectFalloffRange;
	}

	float SceneRenderer_GTAO_GetEffectFalloffRange()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().EffectFalloffRange;
	}

	void SceneRenderer_GTAO_SetRadiusMultiplier(float radiusMultiplier)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().RadiusMultiplier = radiusMultiplier;
	}

	float SceneRenderer_GTAO_GetRadiusMultiplier()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().RadiusMultiplier;
	}

	void SceneRenderer_GTAO_SetDenoiseBlurBeta(float denoiseBlurBeta)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().DenoiseBlurBeta = denoiseBlurBeta;
	}

	float SceneRenderer_GTAO_GetDenoiseBlurBeta()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().DenoiseBlurBeta;
	}

	void SceneRenderer_GTAO_SetHalfRes(Coral::Bool32 halfRes)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().HalfRes = halfRes;
	}

	Coral::Bool32 SceneRenderer_GTAO_GetHalfRes()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().HalfRes;
	}

	void SceneRenderer_GTAO_SetSampleDistributionPower(float sampleDistributionPower)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().SampleDistributionPower = sampleDistributionPower;
	}

	float SceneRenderer_GTAO_GetSampleDistributionPower()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().SampleDistributionPower;
	}

	void SceneRenderer_GTAO_SetThinOccluderCompensation(float thinOccluderCompensation)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().ThinOccluderCompensation = thinOccluderCompensation;
	}

	float SceneRenderer_GTAO_GetThinOccluderCompensation()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().ThinOccluderCompensation;
	}

	void SceneRenderer_GTAO_SetDepthMIPSamplingOffset(float depthMIPSamplingOffset)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().DepthMIPSamplingOffset = depthMIPSamplingOffset;
	}

	float SceneRenderer_GTAO_GetDepthMIPSamplingOffset()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().DepthMIPSamplingOffset;
	}

	void SceneRenderer_GTAO_SetShadowTolerance(float shadowTolerance)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetGTAOSettings().ShadowTolerance = shadowTolerance;
	}

	float SceneRenderer_GTAO_GetShadowTolerance()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetGTAOSettings().ShadowTolerance;
	}

	void SceneRenderer_Bloom_SetEnabled(Coral::Bool32 enabled)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().Enabled = enabled;
	}

	Coral::Bool32 SceneRenderer_Bloom_GetEnabled()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().Enabled;
	}

	void SceneRenderer_Bloom_SetThreshold(float threshold)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().Threshold = threshold;
	}

	float SceneRenderer_Bloom_GetThreshold()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().Threshold;
	}

	void SceneRenderer_Bloom_SetKnee(float knee)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().Knee = knee;
	}

	float SceneRenderer_Bloom_GetKnee()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().Knee;
	}

	void SceneRenderer_Bloom_SetUpsampleScale(float upsampleScale)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().UpsampleScale = upsampleScale;
	}

	float SceneRenderer_Bloom_GetUpsampleScale()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().UpsampleScale;
	}

	void SceneRenderer_Bloom_SetIntensity(float intensity)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().Intensity = intensity;
	}

	float SceneRenderer_Bloom_GetIntensity()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().Intensity;
	}

	void SceneRenderer_Bloom_SetDirtIntensity(float dirtIntensity)
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		sceneRenderer->GetBloomSettings().DirtIntensity = dirtIntensity;
	}

	float SceneRenderer_Bloom_GetDirtIntensity()
	{
		Ref<SceneRenderer> sceneRenderer = ScriptEngine::GetInstance().GetSceneRenderer();
		HZ_CORE_VERIFY(sceneRenderer);
		return sceneRenderer->GetBloomSettings().DirtIntensity;
	}
}
