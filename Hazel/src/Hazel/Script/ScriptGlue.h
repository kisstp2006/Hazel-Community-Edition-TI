#pragma once

#include "Hazel/Asset/Asset.h"
#include "Hazel/Scene/Components.h"
#include "Hazel/Physics/PhysicsScene.h"
#include "Hazel/Physics/PhysicsTypes.h"
#include "Hazel/Core/KeyCodes.h"

#include <Coral/Assembly.hpp>
#include <Coral/String.hpp>
#include <Coral/Array.hpp>

#include <glm/glm.hpp>

#include <concepts>

/// For information on using ScriptGen, see
/// https://docs.hazelengine.com/HazelForEngineers/Scripting/Extending/ScriptGlue

namespace Hazel::Audio
{
	class CommandID;
}

namespace Hazel {

	// Forward declarations
	class Noise;

	class ScriptGlue
	{
	public:
		static void RegisterGlue(Coral::ManagedAssembly& coreAssembly);

	private:
		static void RegisterComponentTypes(Coral::ManagedAssembly& coreAssembly);
	};

	namespace InternalCalls {
		void RegisterInternalCalls(Coral::ManagedAssembly& coreAssembly);
	}
}
