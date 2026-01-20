#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Script/ScriptGlue/Types/Transform.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {
	void Transform_Multiply(Transform* inA, Transform* inB, Transform* outResult) {
		TransformComponent a;
		a.Translation = inA->Translation;
		a.SetRotationEuler(inA->Rotation);
		a.Scale = inA->Scale;

		TransformComponent b;
		b.Translation = inB->Translation;
		b.SetRotationEuler(inB->Rotation);
		b.Scale = inB->Scale;

		glm::mat4 transform = a.GetTransform() * b.GetTransform();
		b.SetTransform(transform);
		outResult->Translation = b.Translation;
		outResult->Rotation = b.GetRotationEuler();
		outResult->Scale = b.Scale;
	}

	void Transform_Inverse(Transform* inTransform, Transform* outResult) {
		TransformComponent transform;
		transform.Translation = inTransform->Translation;
		transform.SetRotationEuler(inTransform->Rotation);
		transform.Scale = inTransform->Scale;

		transform.SetTransform(glm::inverse(transform.GetTransform()));
		outResult->Translation = transform.Translation;
		outResult->Rotation = transform.GetRotationEuler();
		outResult->Scale = transform.Scale;
	}
}
