#pragma once

#include "Window.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "InputHandler.h"
#include <functional>

namespace CommonUtilities
{
	class InputState;
	class WindowsWindow : public Window
	{
	public:
		WindowsWindow(const WindowDesc& aDescription);
		virtual ~WindowsWindow();
		void ProcessSystemEvents() override final;
		Vector2i GetScreenSize() const override;
		Vector2i GetClientSize() const override final;
		virtual void SetInputState(InputState* aState) override final;
		void* GetNativeHandle() const override final;
		void SetNonExclusiveFullscreen(bool aFullscreen) override final;
		void SetAcceptFileDrop(bool aAcceptFileDrop) override final;
		inline HWND GetHwnd() const { return myWindowHandle; }

		void InitImGui(void* aContext) const override;

		void SetInputCallback(std::function<bool(HWND, UINT, WPARAM, LPARAM)> aInputCallback);

	private:
		HWND myWindowHandle;
		InputHandler myInputHandler;
		void HandleFiles(WPARAM wParam);
		LRESULT ProcessMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
		std::function<bool(HWND, UINT, WPARAM, LPARAM)> myInputCallback;
		static LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	};
}
