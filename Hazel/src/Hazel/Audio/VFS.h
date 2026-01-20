#pragma once

#include "Hazel/Serialization/StreamReader.h"

#include "MiniaudioCpp/StreamReader.h"
#include "MiniaudioCpp/VFS.h"

namespace Hazel::Audio
{
	// Plugging in Hazel's StreamReader
	struct VFSTraits
	{
		using TStreamReader = JPL::StreamReader<Hazel::StreamReader>;
	};

	using VFS = JPL::VFS<VFSTraits>;

} // namespace Hazel::Audio
