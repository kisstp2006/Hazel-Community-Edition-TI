using System;
using System.Runtime.InteropServices;

namespace Hazel
{
	public static class Mathf
	{

		public const float Epsilon = 0.00001f;
		public const float PI = float.Pi;
		public const float PIonTwo = float.Pi / 2.0f;
		public const float TwoPI = float.Pi * 2.0f;

		public const float Deg2Rad = PI / 180.0f;
		public const float Rad2Deg = 180.0f / PI;

		public static float Sin(float value) => float.Sin(value);
		public static float Cos(float value) => float.Cos(value);
		public static float Tan(float value) => float.Tan(value);

		public static float Clamp(float value, float min, float max) => float.Clamp(value, min, max);

		public static int Clamp(int value, int min, int max) => int.Clamp(value, min, max);

		public static float Asin(float value) => float.Asin(value);
		public static float Acos(float value) => float.Acos(value);
		public static float Atan(float value) => float.Atan(value);
		public static float Atan2(float v0, float v1) => float.Atan2(v0, v1);

		public static float Sinh(float value) => float.Sinh(value);
		public static float Cosh(float value) => float.Cosh(value);
		public static float Tanh(float value) => float.Tanh(value);

		public static float Sign(float value) { return float.Sign(value); }

		public static float Log(float value) => float.Log(value);
		public static float Log10(float value) => float.Log10(value);
		public static float Log10(float value, float newBase) => float.Log(value, newBase);

		public static float Exp(float value) => float.Exp(value);
		public static float Pow(float v0, float v1) => float.Pow(v0, v1);

		public static float Min(float v0, float v1) => float.Min(v0, v1);
		public static float Max(float v0, float v1) => float.Max(v0, v1);

		public static float Sqrt(float value) => float.Sqrt(value);

		public static float Abs(float value) => float.Abs(value);
		public static int Abs(int value) => int.Abs(value);

		public static bool EqualEpsilon(float v0, float v1) { return Math.Abs(v0 - v1) < Mathf.Epsilon; }

		public static float Lerp(float p1, float p2, float t) => Interpolate.Linear(p1, p2, t);

		public static float Ceil(float value) => float.Ceiling(value);
		public static float Floor(float value) => float.Floor(value);

		// not the same as a%b
		public static float Modulo(float v0, float v1) => v0 - v1 * float.Floor(v0 / v1);

		public static float Distance(float p1, float p2) => float.Abs(p1 - p2);

		public static float PerlinNoise(float v0, float v1) => Noise.Perlin(v0, v1);

		public static int CeilToInt(float value) => (int)float.Ceiling(value);
		public static int FloorToInt(float value) => (int)float.Floor(value);

		public static float Round(float value) => float.Round(value);

		public static int DivRem(int v0, int v1)
		{
			Math.DivRem(v0, v1, out int result);
			return result;
		}

	}
}
