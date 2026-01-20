#include "hzpch.h"
#include "Hazel/Script/ScriptGlueHelpers.h"

#include "Hazel/Core/Application.h"
#include "Hazel/ImGui/ImGuiEx.h"

#include <Coral/Type.hpp>

namespace Hazel::InternalCalls {

	Coral::Bool32 Input_IsKeyPressed(KeyCode keycode)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsKeyPressed(keycode);
#endif
	}

	Coral::Bool32 Input_IsKeyHeld(KeyCode keycode)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsKeyHeld(keycode);
#endif
	}

	Coral::Bool32 Input_IsKeyDown(KeyCode keycode)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsKeyDown(keycode);
#endif
	}

	Coral::Bool32 Input_IsKeyReleased(KeyCode keycode)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsKeyReleased(keycode);
#endif
	}

	Coral::Bool32 Input_IsKeyToggledOn(KeyCode keycode)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsKeyToggledOn(keycode);
#endif
	}

	Coral::Bool32 Input_IsMouseButtonPressed(MouseButton button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		bool isPressed = Input::IsMouseButtonPressed(button);

		bool enableImGui = Application::Get().GetSpecification().EnableImGui;
		if (isPressed && enableImGui && GImGui->HoveredWindow != nullptr)
		{
			// Make sure we're in the viewport panel
			ImGuiWindow* viewportWindow = ImGui::FindWindowByName("Viewport");
			if (viewportWindow != nullptr)
				isPressed = GImGui->HoveredWindow->ID == viewportWindow->ID;
		}

		return isPressed;
#endif
	}

	Coral::Bool32 Input_IsMouseButtonHeld(MouseButton button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		bool isHeld = Input::IsMouseButtonHeld(button);

		bool enableImGui = Application::Get().GetSpecification().EnableImGui;
		if (isHeld && enableImGui && GImGui->HoveredWindow != nullptr)
		{
			// Make sure we're in the viewport panel
			ImGuiWindow* viewportWindow = ImGui::FindWindowByName("Viewport");
			if (viewportWindow != nullptr)
				isHeld = GImGui->HoveredWindow->ID == viewportWindow->ID;
		}

		return isHeld;
#endif
	}

	Coral::Bool32 Input_IsMouseButtonDown(MouseButton button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		bool isDown = Input::IsMouseButtonDown(button);

		bool enableImGui = Application::Get().GetSpecification().EnableImGui;
		if (isDown && enableImGui && GImGui->HoveredWindow != nullptr)
		{
			// Make sure we're in the viewport panel
			ImGuiWindow* viewportWindow = ImGui::FindWindowByName("Viewport");
			if (viewportWindow != nullptr)
				isDown = GImGui->HoveredWindow->ID == viewportWindow->ID;
		}

		return isDown;
#endif
	}

	Coral::Bool32 Input_IsMouseButtonReleased(MouseButton button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		bool released = Input::IsMouseButtonReleased(button);

		bool enableImGui = Application::Get().GetSpecification().EnableImGui;
		if (released && enableImGui && GImGui->HoveredWindow != nullptr)
		{
			// Make sure we're in the viewport panel
			ImGuiWindow* viewportWindow = ImGui::FindWindowByName("Viewport");
			if (viewportWindow != nullptr)
				released = GImGui->HoveredWindow->ID == viewportWindow->ID;
		}

		return released;
#endif
	}

	void Input_GetMousePosition(glm::vec2* outPosition)
	{
#ifndef HZ_HEADLESS
		auto [x, y] = Input::GetMousePosition();
		*outPosition = { x, y };
#endif
	}

	void Input_SetCursorMode(CursorMode mode)
	{
		HZ_NOT_HEADLESS(Input::SetCursorMode(mode);)
	}

	CursorMode Input_GetCursorMode()
	{
#ifdef HZ_HEADLESS
		return CursorMode::Normal;
#else
		return Input::GetCursorMode();
#endif
	}

	Coral::Bool32 Input_IsControllerPresent(int id)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsControllerPresent(id);
#endif
	}

	Coral::Array<int32_t> Input_GetConnectedControllerIDs()
	{
#ifdef HZ_HEADLESS
		return {};
#else
		return Coral::Array<int32_t>::New(Input::GetConnectedControllerIDs());
#endif
	}

	Coral::String Input_GetControllerName(int id)
	{
#ifdef HZ_HEADLESS
		return {};
#else
		auto name = Input::GetControllerName(id);
		if (name.empty())
			return {};
		return Coral::String::New(name);
#endif
	}

	Coral::Bool32 Input_IsControllerButtonPressed(int id, int button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsControllerButtonPressed(id, button);
#endif
	}

	Coral::Bool32 Input_IsControllerButtonHeld(int id, int button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsControllerButtonHeld(id, button);
#endif
	}

	Coral::Bool32 Input_IsControllerButtonDown(int id, int button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsControllerButtonDown(id, button);
#endif
	}

	Coral::Bool32 Input_IsControllerButtonReleased(int id, int button)
	{
#ifdef HZ_HEADLESS
		return false;
#else
		return Input::IsControllerButtonReleased(id, button);
#endif
	}

	float Input_GetControllerAxis(int id, int axis)
	{
#ifdef HZ_HEADLESS
		return 0.0f;
#else
		return Input::GetControllerAxis(id, axis);
#endif
	}

	uint8_t Input_GetControllerHat(int id, int hat)
	{
#ifdef HZ_HEADLESS
		return 0;
#else
		return Input::GetControllerHat(id, hat);
#endif
	}

	float Input_GetControllerDeadzone(int id, int axis)
	{
#ifdef HZ_HEADLESS
		return 0.0f;
#else
		return Input::GetControllerDeadzone(id, axis);
#endif
	}

	void Input_SetControllerDeadzone(int id, int axis, float deadzone)
	{
		HZ_NOT_HEADLESS(Input::SetControllerDeadzone(id, axis, deadzone);)
	}
}
