#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bitset>
#include "KeyCodes.h"
#include "Vector2.hpp"

namespace CommonUtilities
{
	
	class InputState;
	class InputHandler
	{

	public:
		InputHandler();
		~InputHandler();

		bool Init(HWND aHwnd);
		void SetInputState(InputState* aState);
		void SetSize();

		bool UpdateEvents(HWND aHwnd, UINT aMessage, WPARAM wParam, LPARAM lParam);

		bool IsKeyDown(const KeyCode aKeyCode) const;
		bool IsKeyPressed(const KeyCode aKeyCode) const;
		bool IsKeyReleased(const KeyCode aKeyCode) const;

		void UpdateInput();

		Vector2f GetMousePosition() const;
		Vector2f GetMouseDelta() const;
		Vector2f GetMouseDeltaRaw() const;

		int GetMouseWheelDelta() const;

		void ShowMouse(bool aShow) const;

		void CaptureMouse() const;
		void ReleaseMouse() const;

	private:
		InputState* myState;
		HWND myHwnd;
		int myWidth;
		int myHeight;
	};

}
