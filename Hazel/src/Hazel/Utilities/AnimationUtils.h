#pragma once

#include "Hazel/Scene/Components.h"
#include "Hazel/Scene/Entity.h"

#include <glm/gtc/quaternion.hpp>

namespace Hazel::Utils {

	void ReorientAnimation(Entity& entity, const glm::quat& oldRotation, const glm::quat& newRotation);

}
