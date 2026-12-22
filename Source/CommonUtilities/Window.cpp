#include "CommonUtilities.pch.h"
#include "Window.h"
#include "WindowsWindow.h"

namespace CommonUtilities
{


Window* Window::Create(const WindowDesc& aWindowDesc)
{
#ifdef _WIN32
	return new WindowsWindow(aWindowDesc);
#else // _WIN32
	//LOG error
	return nullptr;
#endif 

}

bool Window::ShouldClose() const
{
	return myShouldClose;
}

bool Window::ShouldResize() const
{
	return myShouldResize;
}

WindowType Window::GetType() const
{
	return myType;
}





}