using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

using Coral.Managed.Interop;

namespace Hazel.Interop
{
	[StructLayout(LayoutKind.Explicit, Size = 24)]
	public struct NativeTypeArray
	{
		[FieldOffset(0)] private NativeArray<ReflectionType> m_Array;

		public static implicit operator NativeTypeArray(Type[] types)
		{
			List<ReflectionType> list = [];
			foreach (var type in types)
			{
				list.Add(type);
			}

			return new() { m_Array = list.ToArray() };
		}
	}

}
