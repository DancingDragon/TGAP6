#include "CommonUtilities.pch.h"
#include "InputHandler.h"
#include <windowsx.h>
#include "Input.h"
namespace CommonUtilities
{


	InputHandler::InputHandler()
		:myState(nullptr), myHwnd(0), myWidth(0), myHeight(0)
	{
	}

	InputHandler::~InputHandler()
	{
	}

	bool InputHandler::Init(HWND aHwnd) {
		myHwnd = aHwnd;
		if (!myHwnd) return false;
		RECT rect;
		if (GetWindowRect(myHwnd, &rect))
		{
			myWidth = rect.right - rect.left;
			myHeight = rect.bottom - rect.top;
		}

		#ifndef HID_USAGE_PAGE_GENERIC
		#define HID_USAGE_PAGE_GENERIC         ((USHORT) 0x01)
		#endif
		#ifndef HID_USAGE_GENERIC_MOUSE
		#define HID_USAGE_GENERIC_MOUSE        ((USHORT) 0x02)
		#endif

		RAWINPUTDEVICE Rid[1];
		Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
		Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
		Rid[0].dwFlags = RIDEV_INPUTSINK;
		Rid[0].hwndTarget = myHwnd;
		RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));
		SetSize();
		return true;
	}

	void InputHandler::SetInputState(InputState* aState) {
		myState = aState;
	}

	void InputHandler::SetSize()
	{

		RECT rect;
		if (GetWindowRect(myHwnd, &rect))
		{
			myWidth = rect.right - rect.left;
			myHeight = rect.bottom - rect.top;
		}
	}

	bool InputHandler::UpdateEvents(HWND aHwnd, UINT aMessage, WPARAM wParam, LPARAM lParam)
	{
		aHwnd;
		if (!myState) return false;
		switch (aMessage)
		{
		case WM_LBUTTONDOWN:
		{

			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.set(static_cast<size_t>(KeyCode::MouseLeft));
			return true;
		}
		case WM_RBUTTONDOWN:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.set(static_cast<size_t>(KeyCode::MouseRight));
			return true;
		}
		case WM_MBUTTONDOWN:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.set(static_cast<size_t>(KeyCode::MouseMiddle));
			return true;
		}
		case WM_KEYDOWN:
		{
			if (myState->GetBlockKeyboardInput()) return false;
			myState->myTentativeKeyState.set(wParam);
			return true;
		}
		case WM_LBUTTONUP:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.reset(static_cast<size_t>(KeyCode::MouseLeft));
			return true;
		}
		case WM_RBUTTONUP:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.reset(static_cast<size_t>(KeyCode::MouseRight));
			return true;
		}
		case WM_MBUTTONUP:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myTentativeKeyState.reset(static_cast<size_t>(KeyCode::MouseMiddle));
			return true;
		}
		case WM_KEYUP:
		{
			if (myState->GetBlockKeyboardInput()) return false;
			myState->myTentativeKeyState.reset(wParam);
			return true;
		}
		case WM_MOUSEMOVE:
		{
			if (myState->GetBlockMouseInput()) return false;
			int xPos = GET_X_LPARAM(lParam);
			int yPos = GET_Y_LPARAM(lParam);
			myState->myTentativeMousePosistion.x = xPos;
			myState->myTentativeMousePosistion.y = yPos;

			return true;
		}
		case WM_MOUSEWHEEL:
		{
			if (myState->GetBlockMouseInput()) return false;
			myState->myMouseTentativeWheelDelta = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
			return true;
		}
		case WM_SIZE:
		{
			SetSize();
			return false;
		}
		case WM_MOVE:
		{
			SetSize();
			return false;
		}	
		case WM_INPUT:
		{
			if (myState->GetBlockMouseInput()) return false;
			UINT dwSize = sizeof(RAWINPUT);
			static BYTE lpb[sizeof(RAWINPUT)];

			GetRawInputData((HRAWINPUT)lParam, RID_INPUT, lpb, &dwSize, sizeof(RAWINPUTHEADER));

			RAWINPUT* raw = (RAWINPUT*)lpb;

			if (raw->header.dwType == RIM_TYPEMOUSE)
			{
				myState->myTentativeMouseDelta.x += raw->data.mouse.lLastX;
				myState->myTentativeMouseDelta.y += raw->data.mouse.lLastY;
			}
			return true;
		}
		default:
			return false;
		}
	}

	bool InputHandler::IsKeyDown(const KeyCode aKeyCode) const
	{
		return myState->myCurrentKeyState.test(static_cast<size_t>(aKeyCode));
	}

	bool InputHandler::IsKeyPressed(const KeyCode aKeyCode) const
	{
		return myState->myCurrentKeyState.test(static_cast<size_t>(aKeyCode)) && !myState->myPreviousKeyState.test(static_cast<size_t>(aKeyCode));
	}

	bool InputHandler::IsKeyReleased(const KeyCode aKeyCode) const
	{
		return !myState->myCurrentKeyState.test(static_cast<size_t>(aKeyCode)) && myState->myPreviousKeyState.test(static_cast<size_t>(aKeyCode));
	}
	void InputHandler::UpdateInput()
	{
		myState->myPreviousKeyState = myState->myCurrentKeyState;
		myState->myCurrentKeyState = myState->myTentativeKeyState;

		myState->myMouseDelta = { float(myState->myTentativeMouseDelta.x), float(myState->myTentativeMouseDelta.y) };
		myState->myTentativeMouseDelta = { 0, 0 };

		myState->myPreviousMousePosistion = myState->myMousePosistion;
		myState->myMousePosistion = { float(myState->myTentativeMousePosistion.x), float(myState->myTentativeMousePosistion.y) };
		myState->myMouseWheelDelta = myState->myMouseTentativeWheelDelta;
		myState->myMouseTentativeWheelDelta = 0;
	}

	Vector2f InputHandler::GetMousePosition() const
	{
		return myState->myMousePosistion;
	}

	Vector2f InputHandler::GetMouseDelta() const
	{
		return myState->myPreviousMousePosistion - myState->myMousePosistion;
	}

	Vector2f InputHandler::GetMouseDeltaRaw() const
	{
		return myState->myMouseDelta;
	}

	int InputHandler::GetMouseWheelDelta() const
	{
		return myState->myMouseWheelDelta;
	}


	void InputHandler::ShowMouse(bool aShow) const
	{
		ShowCursor(aShow);
	}

	void InputHandler::CaptureMouse() const
	{
		RECT clipRect;

		GetClientRect(myHwnd, &clipRect);

		POINT upperLeft = { clipRect.left , clipRect.top };
		POINT lowerRight = { clipRect.right , clipRect.bottom };

		MapWindowPoints(myHwnd, nullptr, &upperLeft, 1);
		MapWindowPoints(myHwnd, nullptr, &lowerRight, 1);

		clipRect.left = upperLeft.x;
		clipRect.top = upperLeft.y;
		clipRect.right = lowerRight.x;
		clipRect.bottom = lowerRight.y;

		ClipCursor(&clipRect);
	}

	void InputHandler::ReleaseMouse() const
	{
		ClipCursor(nullptr);
	}

}

