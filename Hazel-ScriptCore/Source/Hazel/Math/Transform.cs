using System.Runtime.InteropServices;
using System.Runtime.CompilerServices;

namespace Hazel
{
	[StructLayout(LayoutKind.Explicit, Size = 36)]
	public struct Transform
	{
		[FieldOffset(0)] public Vector3 Position;
		[FieldOffset(12)] public Vector3 Rotation;
		[FieldOffset(24)] public Vector3 Scale;

		public Vector3 Up { get => new Quaternion(Rotation) * Vector3.Up; }
		public Vector3 Right { get => new Quaternion(Rotation) * Vector3.Right; }
		public Vector3 Forward { get => new Quaternion(Rotation) * Vector3.Forward; }

		public Transform(Vector3 position, Vector3 rotation, Vector3 scale)
		{
			Position = position;
			Rotation = rotation;
			Scale = scale;
		}

		public Transform Inverse
		{
			get
			{
				Transform result;
				unsafe
				{
					fixed (Transform* thisPtr = &this)
					{
						InternalCalls.Transform_Inverse(thisPtr, &result);
					}
				}
				return result;
			}
		}

		public static Transform operator *(Transform a, Transform b)
		{
			Transform result;
			unsafe { InternalCalls.Transform_Multiply(&a, &b, &result); }
			return result;
		}
		public override bool Equals(object? obj) => obj is Transform other && Equals(other);
		public bool Equals(Transform right) => Position.X == right.Position.X && Position.Y == right.Position.Y && Position.Z == right.Position.Z && Rotation.X == right.Rotation.X && Rotation.Y == right.Rotation.Y && Rotation.Z == right.Rotation.Z && Scale.X == right.Scale.X && Scale.Y == right.Scale.Y && Scale.Z == right.Scale.Z;
		public override int GetHashCode() => (Position.X, Position.Y, Position.Z, Rotation.X, Rotation.Y, Rotation.Z, Scale.X, Scale.Y, Scale.Z).GetHashCode();
		public static bool operator ==(Transform left, Transform right) => left.Equals(right);
		public static bool operator !=(Transform left, Transform right) => !(left == right);

	}
}
