using System;
using System.Runtime.InteropServices;

namespace Hazel
{
	[StructLayout(LayoutKind.Explicit, Size = 8)]
	public struct Vector2i
	{
		public static Vector2i Zero = new Vector2i(0, 0);
		public static Vector2i One = new Vector2i(1, 1);
		public static Vector2i Right = new Vector2i(1, 0);
		public static Vector2i Left = new Vector2i(-1, 0);
		public static Vector2i Up = new Vector2i(0, 1);
		public static Vector2i Down = new Vector2i(0, -1);

		[FieldOffset(0)] public int X;
		[FieldOffset(4)] public int Y;

		public Vector2i(int scalar) => X = Y = scalar;

		public Vector2i(int x, int y)
		{
			X = x;
			Y = y;
		}

		public float Distance(Vector2i other)
		{
			return Mathf.Sqrt(Mathf.Pow(other.X - X, 2.0f) + Mathf.Pow(other.Y - Y, 2.0f));
		}

		public static float Distance(Vector2i p1, Vector2i p2)
		{
			return Mathf.Sqrt(Mathf.Pow(p2.X - p1.X, 2.0f) + Mathf.Pow(p2.Y - p1.Y, 2.0f));
		}

		//Lerps from p1 to p2
		public static Vector2i Lerp(Vector2i p1, Vector2i p2, int t)
		{
			if (t < 0.0f)
				return p1;
			if (t > 1.0f)
				return p2;

			return p1 + ((p2 - p1) * t);
		}

		/// <summary>
		/// Allows you to pass in a delegate that takes in
		/// a double to process the vector per axis.
		/// i.e. (v => v * 3)
		/// </summary>
		/// <param name="func">Delegate 'int' method to act as a scalar to process X and Y</param>
		public void Apply(Func<int, int> func)
		{
			X = func(X);
			Y = func(Y);
		}

		/// <summary>
		/// Allows you to pass in a delegate that takes in and returns
		/// a new Vector processed per axis.
		/// i.e. (v => v * 3)
		/// </summary>
		/// <param name="func">Delegate 'int' method to act as a scalar to process X and Y</param>
		public Vector2i New(Func<int, int> func) => new Vector2i(func(X), func(Y));

		public static Vector2i operator *(Vector2i left, int scalar) => new Vector2i(left.X * scalar, left.Y * scalar);
		public static Vector2i operator *(int scalar, Vector2i right) => new Vector2i(scalar * right.X, scalar * right.Y);
		public static Vector2i operator *(Vector2i left, Vector2i right) => new Vector2i(left.X * right.X, left.Y * right.Y);
		public static Vector2i operator /(Vector2i left, Vector2i right) => new Vector2i(left.X / right.X, left.Y / right.Y);
		public static Vector2i operator /(Vector2i left, int scalar) => new Vector2i(left.X / scalar, left.Y / scalar);
		public static Vector2i operator /(int scalar, Vector2i right) => new Vector2i(scalar / right.X, scalar / right.Y);
		public static Vector2i operator +(Vector2i left, Vector2i right) => new Vector2i(left.X + right.X, left.Y + right.Y);
		public static Vector2i operator +(Vector2i left, int right) => new Vector2i(left.X + right, left.Y + right);
		public static Vector2i operator -(Vector2i left, Vector2i right) => new Vector2i(left.X - right.X, left.Y - right.Y);
		public static Vector2i operator -(Vector2i left, int right) => new Vector2i(left.X - right, left.Y - right);
		public static Vector2i operator -(Vector2i vector) => new Vector2i(-vector.X, -vector.Y);
		public override bool Equals(object? obj) => obj != null && obj is Vector2i other && Equals(other);
		public bool Equals(Vector2i right) => X == right.X && Y == right.Y;
		public override int GetHashCode() => (X, Y).GetHashCode();
		public static bool operator ==(Vector2i left, Vector2i right) => left.Equals(right);
		public static bool operator !=(Vector2i left, Vector2i right) => !(left == right);

		public override string ToString() => "Vector2i[" + X + ", " + Y + "]";
	}
}
