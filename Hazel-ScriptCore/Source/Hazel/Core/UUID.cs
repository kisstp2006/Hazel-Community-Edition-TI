using System;
using System.Diagnostics.CodeAnalysis;
using System.Runtime.InteropServices;

namespace Hazel
{
	[StructLayout(LayoutKind.Sequential)]
	public struct UUID : IEquatable<UUID>
	{
		public static readonly UUID Invalid = new UUID(0);

		internal readonly ulong m_ID;
		public ulong ID { get => m_ID; }

		public UUID()
		{
			unsafe { m_ID = InternalCalls.UUID_Generate(); }
		}

		public UUID(ulong id) { m_ID = id; }

		public bool IsValid() => this != Invalid;

		public static implicit operator bool(UUID uuid) => uuid.IsValid();

		public override string ToString() => m_ID.ToString();
		public override int GetHashCode() => m_ID.GetHashCode();

		public bool Equals(UUID other) => m_ID == other.m_ID;
		public override bool Equals([NotNullWhen(true)] object? obj) => obj is UUID uuid && Equals(uuid);

		public static bool operator ==(UUID? a, UUID? b) => a is null ? b is null : a.Equals(b);
		public static bool operator !=(UUID? a, UUID? b) => !(a == b);

		public static bool operator ==(UUID a, ulong b) => a.m_ID == b;
		public static bool operator !=(UUID a, ulong b) => a.m_ID != b;

		public static bool operator ==(ulong a, UUID b) => a == b.m_ID;
		public static bool operator !=(ulong a, UUID b) => a != b.m_ID;

	}
}
