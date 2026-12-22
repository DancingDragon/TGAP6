#include "CommonUtilities.pch.h"
#include "Input.h"
namespace CommonUtilities{

InputState* InputState::globalInputState = nullptr;

bool InputState::IsKeyDown(const KeyCode aKeyCode) const
{
	return myCurrentKeyState.test(static_cast<size_t>(aKeyCode));
}

bool InputState::IsKeyPressed(const KeyCode aKeyCode) const
{
	return myCurrentKeyState.test(static_cast<size_t>(aKeyCode)) && !myPreviousKeyState.test(static_cast<size_t>(aKeyCode));
}

bool InputState::IsKeyReleased(const KeyCode aKeyCode) const
{
	return !myCurrentKeyState.test(static_cast<size_t>(aKeyCode)) && myPreviousKeyState.test(static_cast<size_t>(aKeyCode));
}

int InputState::GetMouseWheelDelta() const
{
	return myMouseWheelDelta;
}

Vector2f InputState::GetMouseDeltaRaw() const
{
	return myMouseDelta;
}

Vector2f InputState::GetMousePosition() const
{
	return myMousePosistion;
}

bool InputState::GetBlockMouseInput() const
{
	return myBlockMouse;
}

void InputState::SetBlockMouseInput(bool aDoBlock)
{
	myBlockMouse = aDoBlock;
}

bool InputState::GetBlockKeyboardInput() const
{
	return myBlockKeyboard;
}

void InputState::SetBlockKeyboardInput(bool aDoBlock)
{
	myBlockKeyboard = aDoBlock;
}

}