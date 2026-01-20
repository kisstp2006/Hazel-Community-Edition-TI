#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	void Matrix4_LookAt(glm::vec3* eye, glm::vec3* center, glm::vec3* up, glm::mat4* outMatrix)
	{
		*outMatrix = glm::lookAt(*eye, *center, *up);
	}

	void Matrix4_Inverse(glm::mat4* inMatrix, glm::mat4* outMatrix)
	{
		*outMatrix = glm::inverse(*inMatrix);
	}

	void Matrix4_MultiplyPoint(glm::mat4* inMatrix, glm::vec3* inPoint, glm::vec3* outPoint)
	{
		*outPoint = (*inMatrix) * glm::vec4(*inPoint, 1.0f);
	}

	void Matrix4_MultiplyVector(glm::mat4* inMatrix, glm::vec3* inVector, glm::vec3* outVector)
	{
		*outVector = (*inMatrix) * glm::vec4(*inVector, 0.0f);
	}
}
