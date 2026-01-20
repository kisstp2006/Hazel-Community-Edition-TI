using System;
using System.Runtime.InteropServices;

using Hazel.Interop;
using Coral.Managed.Interop;

namespace Hazel
{
	public struct SceneQueryHit
	{
		public SceneQueryHit(Entity entity, Vector3 position, Vector3 normal, float distance, Collider hitCollider)
		{
			Entity = entity;
			Position = position;
			Normal = normal;
			Distance = distance;
			HitCollider = hitCollider;
		}

		public readonly Entity Entity;
		public readonly Vector3 Position;
		public readonly Vector3 Normal;
		public readonly float Distance;
		public readonly Collider HitCollider;
	}

	[StructLayout(LayoutKind.Explicit, Size = 56)]
	internal struct SceneQueryHitInterop : IDisposable
	{
		[FieldOffset(0)] public readonly ulong EntityID;
		[FieldOffset(8)] public readonly Vector3 Position;
		[FieldOffset(20)] public readonly Vector3 Normal;
		[FieldOffset(32)] public readonly float Distance;
		[FieldOffset(40)] public readonly NativeInstance<Collider> HitCollider;

		public SceneQueryHitInterop()
		{
			HitCollider = new();
		}

		public void Dispose()
		{
		}

		public Entity Entity
		{
			get
			{
				Entity? entity = Scene.FindEntityByID(EntityID);

				if (entity == null)
				{
					throw new InvalidOperationException("Could not find hit entity ID");
				}

				return entity;
			}
		}
	}

	[StructLayout(LayoutKind.Explicit, Size = 96)]
	public struct RaycastData
	{
		[FieldOffset(0)] public Vector3 Origin;
		[FieldOffset(12)] public Vector3 Direction;
		[FieldOffset(24)] public float MaxDistance;
		[FieldOffset(32)] public NativeTypeArray RequiredComponents;
		[FieldOffset(64)] public NativeArray<ulong> ExcludedEntities;
	}

	[StructLayout(LayoutKind.Explicit, Size = 112)]
	public struct ShapeQueryData
	{
		[FieldOffset(0)] public Vector3 Origin;
		[FieldOffset(12)] public Vector3 Direction;
		[FieldOffset(24)] public float MaxDistance;
		[FieldOffset(32)] public NativeInstance<Shape> ShapeData;
		[FieldOffset(48)] public NativeTypeArray RequiredComponents;
		[FieldOffset(80)] public NativeArray<ulong> ExcludedEntities;
	}

	public enum EActorAxis : uint
	{
		TranslationX = 1 << 0,
		TranslationY = 1 << 1,
		TranslationZ = 1 << 2,
		TranslationXYZ = TranslationX | TranslationY | TranslationZ,

		RotationX = 1 << 3,
		RotationY = 1 << 4,
		RotationZ = 1 << 5,
		RotationXYZ = RotationX | RotationY | RotationZ
	}

	public enum EFalloffMode { Constant, Linear }

	public static class Physics
	{
		public static Vector3 Gravity
		{
			get
			{
				Vector3 gravity;
				unsafe { InternalCalls.Physics_GetGravity(&gravity); }
				return gravity;
			}

			set
			{
				unsafe { InternalCalls.Physics_SetGravity(&value); }
			}
		}

		/// <summary>
		/// Adds a radial impulse to the scene. Any entity within the radius of the origin will be pushed/pulled according to the strength.
		/// You'd use this method for something like an explosion.
		/// </summary>
		/// <param name="origin">The origin of the impulse in world space</param>
		/// <param name="radius">The radius of the area affected by the impulse (1 unit = 1 meter radius)</param>
		/// <param name="strength">The strength of the impulse</param>
		/// <param name="falloff">The falloff method used when calculating force over distance</param>
		/// <param name="velocityChange">Setting this value to <b>true</b> will make this impulse ignore an actors mass</param>
		public static void AddRadialImpulse(Vector3 origin, float radius, float strength, EFalloffMode falloff = EFalloffMode.Constant, bool velocityChange = false)
		{
			unsafe { InternalCalls.Physics_AddRadialImpulse(&origin, radius, strength, falloff, velocityChange); }
		}

		public static bool CastRay(RaycastData raycastData, out SceneQueryHit hit)
		{
			unsafe
			{
				using (SceneQueryHitInterop hitInterop = new())
				{
					if (InternalCalls.Physics_CastRay(&raycastData, &hitInterop))
					{
						hit = new SceneQueryHit(
							hitInterop.Entity,
							hitInterop.Position,
							hitInterop.Normal,
							hitInterop.Distance,
							hitInterop.HitCollider!
						);
						return true;
					}
					else
					{
						hit = default;
						return false;
					}
				}
			}
		}

		public static bool CastShape(ShapeQueryData shapeCastData, out SceneQueryHit outHit)
		{
			unsafe
			{
				using (SceneQueryHitInterop hitInterop = new())
				{
					if (InternalCalls.Physics_CastShape(&shapeCastData, &hitInterop))
					{
						outHit = new SceneQueryHit(
							hitInterop.Entity,
							hitInterop.Position,
							hitInterop.Normal,
							hitInterop.Distance,
							hitInterop.HitCollider!
						);
						return true;
					}
					else
					{
						outHit = default;
						return false;
					}
				}
			}
		}

#if false
		/// <summary>
		/// Performs an overlap scene query, returning an array of any colliders that the provided shape overlaps.
		/// Only allocates when necessary, you should preferably provide a pre-allocated array to the <paramref name="outHits"/> parameter.
		/// </summary>
		/// <param name="shapeQueryData"></param>
		/// <param name="outHits"></param>
		/// <returns></returns>
		public static int OverlapShapeNonAlloc(ShapeQueryData shapeQueryData, ref SceneQueryHit[] outHits)
		{
			unsafe
			{
				var mappedArray = NativeArray<SceneQueryHit>.Map(outHits);
				int length = InternalCalls.Physics_OverlapShape(&shapeQueryData, &mappedArray);

				if (length > outHits.Length)
				{
					// Array was resized
					outHits = mappedArray;
				}

				NativeArray<SceneQueryHit>.Unmap(ref mappedArray);
				return length;
			}
		}
#endif

		/// <summary>
		/// Performs an overlap scene query, returning an array of any colliders that the provided shape overlaps.
		/// Always allocates.
		/// </summary>
		/// <param name="shapeQueryData"></param>
		/// <param name="outHits"></param>
		/// <returns></returns>
		public static int OverlapShape(ShapeQueryData shapeQueryData, out SceneQueryHit[] outHits)
		{
			unsafe
			{
				NativeArray<SceneQueryHitInterop> hits;
				int length = InternalCalls.Physics_OverlapShape(&shapeQueryData, &hits);
				if (length == 0)
				{
					outHits = Array.Empty<SceneQueryHit>();
					hits.Dispose();
					return 0;
				}

				outHits = new SceneQueryHit[length];
				for (int i = 0; i < length; i++)
				{
					outHits[i] = new SceneQueryHit(
						hits[i].Entity,
						hits[i].Position,
						hits[i].Normal,
						hits[i].Distance,
						hits[i].HitCollider!
					);
					hits[i].Dispose();
				}
				hits.Dispose();
				return length;
			}
		}
	}
}
