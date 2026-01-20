using System;

namespace Hazel
{
	[EditorAssignable]
	public class Prefab : Asset<Prefab>
	{
		// NOTE(Emily): These appear to be redundant as they defer to the default `Object.Equals` anyway.
		//public static bool operator ==(Prefab prefabA, Prefab prefabB) => prefabA is null ? prefabB is null : prefabA.Equals(prefabB);
		//public static bool operator !=(Prefab prefabA, Prefab prefabB) => !(prefabA == prefabB);
	}
}
