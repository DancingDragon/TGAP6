#pragma once
#include <string>
#include <functional>
#include "Vector2.hpp"

namespace CommonUtilities
{
	class InputState;
	struct WindowDesc
	{
		std::string title = "Title";
		int width = 1280;
		int height = 720;
		bool fullscreen = false;

	};

	using FileDropCallback = std::function<void(Vector2i, std::vector<std::string>)>;

	enum class WindowType
	{
		Unknown,
		Win32,
		//some other shit
	};


	class Window
	{
	public:
		virtual ~Window() = default;
		static Window* Create(const WindowDesc& aWindowDesc);

		virtual bool ShouldClose() const;
		virtual void ProcessSystemEvents() = 0;

		virtual Vector2i GetClientSize() const = 0;
		virtual Vector2i GetScreenSize() const = 0;
		virtual bool ShouldResize() const;

		virtual void SetInputState(InputState* aState) = 0;

		virtual void* GetNativeHandle() const = 0;

		virtual void SetNonExclusiveFullscreen(bool aFullscreen) = 0;
		virtual bool IsNonExclusiveFullscreen() { return myIsNonExclusiveFullscreen; }

		virtual void SetFileDropCallback(FileDropCallback&& aFileDropCallbackFunc) { myFileDropCallbackFunc = aFileDropCallbackFunc; }
		virtual void SetAcceptFileDrop(bool aAccepFileDrops) { myAccepFileDrops = aAccepFileDrops; }
		virtual bool GetAcceptFileDrop() { return myAccepFileDrops; }

		WindowType GetType() const;

		virtual void InitImGui(void* aContext) const = 0;

	protected:
		WindowType myType = WindowType::Unknown;
		bool myShouldClose = false;
		bool myIsNonExclusiveFullscreen = false;
		WindowDesc myDescription{};
		FileDropCallback myFileDropCallbackFunc = nullptr;
		bool myAccepFileDrops = false;
		bool myShouldResize = false;
		bool myDidResize = false;
		Vector2i myClientSize;
		//std::function<void(KeyCode, KeyAction)> myKeyCallback;

	};
}
