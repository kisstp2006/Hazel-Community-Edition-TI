namespace Hazel
{
	[EditorAssignable]
	public class Mesh : MeshBase
	{
		internal Mesh() : base() { }
		internal Mesh(ulong handle) : base(handle) { }

		public override Material? GetMaterial(int index)
		{
			AssetHandle materialHandle = AssetHandle.Invalid;

			unsafe
			{
				ulong ret;
				if (!InternalCalls.Mesh_GetMaterialByIndex(Handle, index, &ret))
					return null;

				materialHandle = new AssetHandle(ret);
			}

			return materialHandle.IsValid() ? new Material(Handle, materialHandle, null) : null;
		}

		public override int GetMaterialCount()
		{
			unsafe
			{
				return InternalCalls.Mesh_GetMaterialCount(Handle);
			}
		}
	}
}
