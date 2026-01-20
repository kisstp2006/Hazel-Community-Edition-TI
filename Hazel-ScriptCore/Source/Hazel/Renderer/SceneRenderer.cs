using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace Hazel
{
	public class SceneRenderer
	{

		public static float Opacity
		{
			get { unsafe { return InternalCalls.SceneRenderer_GetOpacity(); } }
			set { unsafe { InternalCalls.SceneRenderer_SetOpacity(value); } }
		}

		public class DepthOfField
		{ 
			public static bool IsEnabled
			{
				get { unsafe { return InternalCalls.SceneRenderer_DepthOfField_IsEnabled(); } }
				set { unsafe { InternalCalls.SceneRenderer_DepthOfField_SetEnabled(value); } }
			}

			public static float FocusDistance
			{
				get { unsafe { return InternalCalls.SceneRenderer_DepthOfField_GetFocusDistance(); } }
				set { unsafe { InternalCalls.SceneRenderer_DepthOfField_SetFocusDistance(value); } }
			}

			public static float BlurSize
			{
				get { unsafe { return InternalCalls.SceneRenderer_DepthOfField_GetBlurSize(); } }
				set { unsafe { InternalCalls.SceneRenderer_DepthOfField_SetBlurSize(value); } }
			}
		}

		public class GTAO
		{
			public static float EffectRadius
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetEffectRadius(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetEffectRadius(); } }
			}

			public static float EffectFalloffRange
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetEffectFalloffRange(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetEffectFalloffRange(); } }
			}

			public static float RadiusMultiplier
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetRadiusMultiplier(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetRadiusMultiplier(); } }
			}

			public static float DenoiseBlurBeta
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetDenoiseBlurBeta(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetDenoiseBlurBeta(); } }
			}

			public static bool HalfRes
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetHalfRes(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetHalfRes(); } }
			}

			public static float SampleDistributionPower
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetSampleDistributionPower(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetSampleDistributionPower(); } }
			}

			public static float ThinOccluderCompensation
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetThinOccluderCompensation(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetThinOccluderCompensation(); } }
			}

			public static float DepthMIPSamplingOffset
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetDepthMIPSamplingOffset(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetDepthMIPSamplingOffset(); } }
			}

			public static float ShadowTolerance
			{
				set { unsafe { InternalCalls.SceneRenderer_GTAO_SetShadowTolerance(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_GTAO_GetShadowTolerance(); } }
			}
		}

		public class Bloom
		{
			public static bool Enabled
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetEnabled(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetEnabled(); } }
			}

			public static float Threshold
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetThreshold(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetThreshold(); } }
			}

			public static float Knee
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetKnee(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetKnee(); } }
			}

			public static float UpsampleScale
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetUpsampleScale(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetUpsampleScale(); } }
			}

			public static float Intensity
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetIntensity(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetIntensity(); } }
			}

			public static float DirtIntensity
			{
				set { unsafe { InternalCalls.SceneRenderer_Bloom_SetDirtIntensity(value); } }
				get { unsafe { return InternalCalls.SceneRenderer_Bloom_GetDirtIntensity(); } }
			}

		}
	}
}
