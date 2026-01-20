using System;
using System.Runtime.InteropServices;

using Coral.Managed.Interop;

namespace Hazel
{
	[StructLayout(LayoutKind.Explicit, Size = 56)]
	public struct RaycastData2D
	{
		[FieldOffset(0)] public Vector2 Origin;
		[FieldOffset(8)] public Vector2 Direction;
		[FieldOffset(16)] public float MaxDistance;
		[FieldOffset(24)] public NativeArray<ReflectionType> RequiredComponents;
	}

	[StructLayout(LayoutKind.Explicit, Size = 32)]
	public struct RaycastHit2D
	{
		[FieldOffset(0)] public readonly ulong EntityID;
		[FieldOffset(8)] public readonly Vector2 Position;
		[FieldOffset(16)] public readonly Vector2 Normal;
		[FieldOffset(24)] public readonly float Distance;

		public Entity? Entity => Scene.FindEntityByID(EntityID);
	}

	public static class Physics2D
	{
		public static RaycastHit2D[] Raycast2D(RaycastData2D raycastData)
		{
			unsafe { return InternalCalls.Physics_Raycast2D(&raycastData); }
		}

		public static RaycastHit2D[] Raycast2D(Vector2 origin, Vector2 direction, float maxDistance, params ReflectionType[] componentFilters)
		{
			Console.WriteLine($"Origin: {Marshal.OffsetOf<RaycastData2D>("Origin")}");
			Console.WriteLine($"Direction: {Marshal.OffsetOf<RaycastData2D>("Direction")}");
			Console.WriteLine($"MaxDistance: {Marshal.OffsetOf<RaycastData2D>("MaxDistance")}");
			Console.WriteLine($"RequiredComponents: {Marshal.OffsetOf<RaycastData2D>("RequiredComponents")}");

			s_RaycastData2D.Origin = origin;
			s_RaycastData2D.Direction = direction;
			s_RaycastData2D.MaxDistance = maxDistance;
			s_RaycastData2D.RequiredComponents = componentFilters;

			unsafe
			{
				fixed (RaycastData2D* data = &s_RaycastData2D)
				{
					using var result = InternalCalls.Physics_Raycast2D(data);
					return result;
				}
			}
		}

		private static RaycastData2D s_RaycastData2D;
	}
}
