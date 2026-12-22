#pragma once
#include "KeyCodes.h"
#include "Vector2.hpp"
#include <bitset>
using CommonUtilities::KeyCode;
namespace CommonUtilities
{
	class InputState
	{
		friend class InputHandler;
	public:

		bool IsKeyDown(const KeyCode aKeyCode) const;
		bool IsKeyPressed(const KeyCode aKeyCode) const;
		bool IsKeyReleased(const KeyCode aKeyCode) const;

		CommonUtilities::Vector2f GetMousePosition() const;
		CommonUtilities::Vector2f GetMouseDelta() const;
		CommonUtilities::Vector2f GetMouseDeltaRaw() const;

		int GetMouseWheelDelta() const;

		void ShowMouse(bool aShow) const;

		void CaptureMouse() const;
		void ReleaseMouse() const;

		bool GetBlockMouseInput() const;
		void SetBlockMouseInput(bool aDoBlock);

		bool GetBlockKeyboardInput() const;
		void SetBlockKeyboardInput(bool aDoBlock);

		static InputState* globalInputState;
	private:
		std::bitset<256> myCurrentKeyState;
		std::bitset<256> myPreviousKeyState;
		std::bitset<256> myTentativeKeyState;

		CommonUtilities::Vector2f myMousePosistion;
		CommonUtilities::Vector2f myPreviousMousePosistion;
		CommonUtilities::Vector2i myTentativeMousePosistion;

		CommonUtilities::Vector2i myTentativeMouseDelta;
		CommonUtilities::Vector2f myMouseDelta;

		int myMouseWheelDelta = 0;
		int myMouseTentativeWheelDelta = 0;
		bool myBlockMouse = false;
		bool myBlockKeyboard = false;
	};
}



namespace Input
{
	
	inline bool GetKey(const KeyCode aKeyCode) { return CommonUtilities::InputState::globalInputState->IsKeyDown(aKeyCode); }
	inline bool IsKeyPressed(const KeyCode aKeyCode) { return CommonUtilities::InputState::globalInputState->IsKeyPressed(aKeyCode); }
	inline bool IsKeyReleased(const KeyCode aKeyCode) { return CommonUtilities::InputState::globalInputState->IsKeyReleased(aKeyCode); }


	inline CommonUtilities::Vector2f GetMousePosition() { return CommonUtilities::InputState::globalInputState->GetMousePosition(); 	}
	inline CommonUtilities::Vector2f GetMouseDelta() { return CommonUtilities::InputState::globalInputState->GetMouseDelta(); }
	inline CommonUtilities::Vector2f GetMouseDeltaRaw() { return CommonUtilities::InputState::globalInputState->GetMouseDeltaRaw(); }

	inline int GetMouseWheelDelta() { return CommonUtilities::InputState::globalInputState->GetMouseWheelDelta(); }


	inline void SetBlockMouseInput(bool aBlock) { CommonUtilities::InputState::globalInputState->SetBlockMouseInput(aBlock); }
	inline void SetBlockKeyboardInput(bool aBlock) { CommonUtilities::InputState::globalInputState->SetBlockKeyboardInput(aBlock); }

}