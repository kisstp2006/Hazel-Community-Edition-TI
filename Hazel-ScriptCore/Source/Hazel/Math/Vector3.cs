using System;
using System.Runtime.InteropServices;

namespace Hazel
{
	[StructLayout(LayoutKind.Explicit, Size = 12)]
	public struct Vector3 : IEquatable<Vector3>
	{
		public static Vector3 Zero = new Vector3(0, 0, 0);
		public static Vector3 One = new Vector3(1, 1, 1);
		public static Vector3 Forward = new Vector3(0, 0, -1);
		public static Vector3 Back = new Vector3(0, 0, 1);
		public static Vector3 Right = new Vector3(1, 0, 0);
		public static Vector3 Left = new Vector3(-1, 0, 0);
		public static Vector3 Up = new Vector3(0, 1, 0);
		public static Vector3 Down = new Vector3(0, -1, 0);

		public static Vector3 Inifinity = new Vector3(float.PositiveInfinity);

		[FieldOffset(0)] public float X;
		[FieldOffset(4)] public float Y;
		[FieldOffset(8)] public float Z;

		public Vector3(float scalar) => X = Y = Z = scalar;

		public Vector3(float x, float y, float z)
		{
			X = x;
			Y = y;
			Z = z;
		}

		public Vector3(float x, Vector2 yz)
		{
			X = x;
			Y = yz.X;
			Z = yz.Y;
		}

		public Vector3(Vector2 xy, float z)
		{
			X = xy.X;
			Y = xy.Y;
			Z = z;
		}

		public Vector3(Vector2 vector)
		{
			X = vector.X;
			Y = vector.Y;
			Z = 0.0f;
		}

		public Vector3(Vector4 vector)
		{
			X = vector.X;
			Y = vector.Y;
			Z = vector.Z;
		}

		public void Clamp(Vector3 min, Vector3 max)
		{
			X = Mathf.Clamp(X, min.X, max.X);
			Y = Mathf.Clamp(Y, min.Y, max.Y);
			Z = Mathf.Clamp(Z, min.Z, max.Z);
		}

		public float Length() => Mathf.Sqrt(X * X + Y * Y + Z * Z);

		public Vector3 Normalized()
		{
			float length = Length();
			return length > 0.0f ? New(v => v / length) : new Vector3(X, Y, Z);
		}

		public void Normalize()
		{
			float length = Length();
			if (length > 0.0f)
				Apply(v => v / length);
		}

		// Return a direction vector given euler angles rotation in radians
		// Input euler angles of (0, 0, 0) will return Vector3.Forward
		// Note that if you already have a quaternion, it'll be faster
		// to just use quaternion * Vector3.Forward directly.
		public static Vector3 DirectionFromEuler(Vector3 rotation)
		{
			Quaternion rotationQuat = new Quaternion(rotation);
			return rotationQuat * Vector3.Forward;
		}

		public static bool EpsilonEquals(Vector3 left, Vector3 right, float epsilon = Mathf.Epsilon)
		{
			return Mathf.Abs(left.X - right.X) < epsilon &&
				   Mathf.Abs(left.Y - right.Y) < epsilon &&
				   Mathf.Abs(left.Z - right.Z) < epsilon;
		}

		public bool EqualEpsilon(Vector3 other, float epsilon = Mathf.Epsilon)
		{
			return Mathf.Abs(X - other.X) < epsilon &&
				   Mathf.Abs(Y - other.Y) < epsilon &&
				   Mathf.Abs(Z - other.Z) < epsilon;
		}

		public float Distance(Vector3 other)
		{
			return Mathf.Sqrt(Mathf.Pow(other.X - X, 2.0f) + Mathf.Pow(other.Y - Y, 2.0f) + Mathf.Pow(other.Z - Z, 2.0f));
		}

		public static float Distance(Vector3 p1, Vector3 p2)
		{
			return Mathf.Sqrt(Mathf.Pow(p2.X - p1.X, 2.0f) + Mathf.Pow(p2.Y - p1.Y, 2.0f) + Mathf.Pow(p2.Z - p1.Z, 2.0f));
		}

		public static Vector3 Lerp(Vector3 p1, Vector3 p2, float t) => Interpolate.Linear(p1, p2, t);

		public const float kEpsilonNormalSqrt = 1e-15F;

		public float sqrMagnitude { get { return X * X + Y * Y + Z * Z; } }

		public static float Dot(Vector3 lhs, Vector3 rhs) { return lhs.X * rhs.X + lhs.Y * rhs.Y + lhs.Z * rhs.Z; }

		public static float Angle(Vector3 from, Vector3 to)
		{
			// sqrt(a) * sqrt(b) = sqrt(a * b) -- valid for real numbers
			float denominator = Mathf.Sqrt(from.sqrMagnitude * to.sqrMagnitude);
			if (denominator < kEpsilonNormalSqrt)
				return 0F;

			float dot = Mathf.Clamp(Dot(from, to) / denominator, -1F, 1F);
			return (Mathf.Acos(dot)) * Mathf.Rad2Deg;
		}

		public static float SignedAngle(Vector3 from, Vector3 to, Vector3 axis)
		{
			float unsignedAngle = Angle(from, to);
			var cross = Cross(from, to);
			float sign = Mathf.Sign(axis.X * cross.X + axis.Y * cross.Y + axis.Z * cross.Z);
			return unsignedAngle * sign;
		}

		/// <summary>
		/// Allows you to pass in a delegate that takes in
		/// a double to process the vector per axis.
		/// i.e. (Mathf.Cos) or a lambda (v => v * 3)
		/// </summary>
		/// <param name="func">Delegate 'float' method to act as a scalar to process X, Y and Z</param>
		public void Apply(Func<float, float> func)
		{
			X = func(X);
			Y = func(Y);
			Z = func(Z);
		}

		/// <summary>
		/// Allows you to pass in a delegate that takes in and returns
		/// a new Vector processed per axis.
		/// i.e. (float.Cos) or a lambda (v => v * 3)
		/// </summary>
		/// <param name="func">Delegate 'float' method to act as a scalar to process X, Y and Z</param>
		public Vector3 New(Func<float, float> func) => new Vector3(func(X), func(Y), func(Z));

		public static Vector3 operator *(Vector3 left, float scalar) => new Vector3(left.X * scalar, left.Y * scalar, left.Z * scalar);
		public static Vector3 operator *(float scalar, Vector3 right) => new Vector3(scalar * right.X, scalar * right.Y, scalar * right.Z);
		public static Vector3 operator *(Vector3 left, Vector3 right) => new Vector3(left.X * right.X, left.Y * right.Y, left.Z * right.Z);
		public static Vector3 operator /(Vector3 left, Vector3 right) => new Vector3(left.X / right.X, left.Y / right.Y, left.Z / right.Z);
		public static Vector3 operator /(Vector3 left, float scalar) => new Vector3(left.X / scalar, left.Y / scalar, left.Z / scalar);
		public static Vector3 operator /(float scalar, Vector3 right) => new Vector3(scalar / right.X, scalar / right.Y, scalar / right.Z);
		public static Vector3 operator +(Vector3 left, Vector3 right) => new Vector3(left.X + right.X, left.Y + right.Y, left.Z + right.Z);
		public static Vector3 operator +(Vector3 left, float right) => new Vector3(left.X + right, left.Y + right, left.Z + right);
		public static Vector3 operator -(Vector3 left, Vector3 right) => new Vector3(left.X - right.X, left.Y - right.Y, left.Z - right.Z);
		public static Vector3 operator -(Vector3 left, float right) => new Vector3(left.X - right, left.Y - right, left.Z - right);
		public static Vector3 operator -(Vector3 vector) => new Vector3(-vector.X, -vector.Y, -vector.Z);

		public static Vector3 Cross(Vector3 x, Vector3 y)
		{
			return new Vector3(
				x.Y * y.Z - y.Y * x.Z,
				x.Z * y.X - y.Z * x.X,
				x.X * y.Y - y.X * x.Y
			);
		}

		public override bool Equals(object? obj) => obj != null && obj is Vector3 other && Equals(other);
		public bool Equals(Vector3 right) => X == right.X && Y == right.Y && Z == right.Z;

		public override int GetHashCode() => (X, Y, Z).GetHashCode();

		public static bool operator ==(Vector3 left, Vector3 right) => left.Equals(right);
		public static bool operator !=(Vector3 left, Vector3 right) => !(left == right);

		public static Vector3 Cos(Vector3 vector) => vector.New(Mathf.Cos);
		public static Vector3 Sin(Vector3 vector) => vector.New(Mathf.Sin);

		public static Vector3 Abs(Vector3 vector) => vector.New(Mathf.Abs);

		public static Vector3 ClampLength(Vector3 vector, float maxLength)
		{
			if (vector.Length() <= maxLength)
				return vector;

			return vector.Normalized() * maxLength;
		}

		public override string ToString() => $"Vector3[{X}, {Y}, {Z}]";

		public Vector2 XY
		{
			get => new Vector2(X, Y);
			set { X = value.X; Y = value.Y; }
		}

		public Vector2 XZ
		{
			get => new Vector2(X, Z);
			set { X = value.X; Z = value.Y; }
		}

		public Vector2 YZ
		{
			get => new Vector2(Y, Z);
			set { Y = value.X; Z = value.Y; }
		}
	}
}
