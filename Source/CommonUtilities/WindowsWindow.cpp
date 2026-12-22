#include "CommonUtilities.pch.h"
#include "WindowsWindow.h"
#include "StringHelpers.h"
#include <shellapi.h>		// We need to include windows.h
namespace CommonUtilities
{


WindowsWindow::WindowsWindow(const WindowDesc& aDescription)
{
	myType = WindowType::Win32;
	myDescription = aDescription;
	
	int screenWidth = GetSystemMetrics(SM_CXSCREEN);
	int screenHeight = GetSystemMetrics(SM_CYSCREEN);


	int width = myDescription.width > 0 ? myDescription.width : screenWidth;
	int height = myDescription.height > 0 ? myDescription.height : screenHeight;
	myDescription.width = width;
	myDescription.height = height;

	const wchar_t CLASS_NAME[] = L"WindowClass";
	
	WNDCLASS wc = { };
	
	wc.style = CS_VREDRAW | CS_HREDRAW | CS_OWNDC;
	wc.lpfnWndProc = WindowProc;
	wc.cbClsExtra = NULL;
	wc.cbWndExtra = NULL;
	wc.hInstance = GetModuleHandle(nullptr);
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = NULL;
	wc.lpszMenuName = NULL;
	wc.lpszClassName = CLASS_NAME;
	
	RegisterClass(&wc);
	

	
	DWORD dwExStyle;
	DWORD dwStyle;
	
	bool shouldBeFullscreen = myDescription.fullscreen;
	
	if (shouldBeFullscreen)
	{
		dwExStyle = WS_EX_APPWINDOW;
		dwStyle = WS_POPUP | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
	}
	else
	{
		dwExStyle = WS_EX_APPWINDOW | WS_EX_WINDOWEDGE;
		dwStyle = WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
	}
	
	
	RECT windowRect = {
			0L,
			0L,
			shouldBeFullscreen ? (long)screenWidth : (long)width,
			shouldBeFullscreen ? (long)screenHeight : (long)height
	};
	
	AdjustWindowRectEx(&windowRect, dwStyle, FALSE, dwExStyle);
	
	std::wstring title = str::StringToWide(myDescription.title);
	
	HWND hWnd = CreateWindowEx(
		dwExStyle,                              // Optional window styles.
		CLASS_NAME,                     // Window class
		title.c_str(),    // Window text
		dwStyle,            // Window style
	
		// Size and position
		CW_USEDEFAULT, CW_USEDEFAULT,
		windowRect.right - windowRect.left,
		windowRect.bottom - windowRect.top,
	
		NULL,       // Parent window    
		NULL,       // Menu
		wc.hInstance,  // Instance handle
		NULL        // Additional application data
	);
	
	
	if (SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)this))
	{
		//success
	}
	
	
	ShowWindow(hWnd, SW_SHOW);
	SetForegroundWindow(hWnd);
	myWindowHandle = hWnd;
	
	myShouldClose = false;
	SetNonExclusiveFullscreen(shouldBeFullscreen);

	myInputHandler.Init(myWindowHandle);
}



WindowsWindow::~WindowsWindow()
{

}

void WindowsWindow::SetNonExclusiveFullscreen(bool aFullscreen)
{

	if(aFullscreen && !myIsNonExclusiveFullscreen)
	{
		int w = GetSystemMetrics(SM_CXSCREEN);
		int h = GetSystemMetrics(SM_CYSCREEN);
		SetWindowLongPtr(myWindowHandle, GWL_STYLE, WS_VISIBLE | WS_POPUP);
		SetWindowPos(myWindowHandle, HWND_TOP, 0, 0, w, h, SWP_FRAMECHANGED);
		myIsNonExclusiveFullscreen = aFullscreen;
		//myClientSize = { w, h };
	}
	else if (!aFullscreen && myIsNonExclusiveFullscreen)
	{
		SetWindowLongPtr(myWindowHandle, GWL_STYLE, WS_VISIBLE | WS_OVERLAPPEDWINDOW);
		//static_cast<UINT>(myDescription.width);
		//static_cast<UINT>(myDescription.height);a
		//center it?
		SetWindowPos(myWindowHandle, NULL, 0, 0, myDescription.width, myDescription.height, SWP_FRAMECHANGED /*|SWP_NOSIZE | SWP_NOMOVE*/);
		myIsNonExclusiveFullscreen = aFullscreen;

		RECT rcClient, rcWind;
		POINT diff{};
		GetClientRect(myWindowHandle, &rcClient);
		GetWindowRect(myWindowHandle, &rcWind);
		diff.x = (rcWind.right - rcWind.left) - rcClient.right;
		diff.y = (rcWind.bottom - rcWind.top) - rcClient.bottom;

		int screenWidth = GetSystemMetrics(SM_CXSCREEN);
		int screenHeight = GetSystemMetrics(SM_CYSCREEN);
		int centerX = screenWidth / 2 - (myDescription.width + diff.x) / 2;
		//asteatically move it up a bit...
		int centerY = screenHeight / 2 - static_cast<int>(static_cast<float>(myDescription.height + diff.y) / 1.8f);



		MoveWindow(myWindowHandle, centerX, centerY, myDescription.width + diff.x, myDescription.height + diff.y, TRUE);
		//myClientSize = { myDescription.width + diff.x, myDescription.height + diff.y};
		//MoveWindow(myWindowHandle, rcWind.left, rcWind.top, myDescription.width + diff.x, myDescription.height + diff.y, TRUE);
	}
	
}

void WindowsWindow::SetAcceptFileDrop(bool aAcceptFileDrop)
{
	Window::SetAcceptFileDrop(aAcceptFileDrop);
	DragAcceptFiles(myWindowHandle, myAccepFileDrops);
}

void WindowsWindow::InitImGui(void* aContext) const
{
	auto func = static_cast<void(*)(HWND)>(aContext);
	func(myWindowHandle);
}

void WindowsWindow::SetInputCallback(std::function<bool(HWND, UINT, WPARAM, LPARAM)> aInputCallback)
{
	myInputCallback = aInputCallback;
}


void WindowsWindow::ProcessSystemEvents()
{
	myShouldResize = false;
	MSG msg = { };
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	myInputHandler.UpdateInput();
}

Vector2i WindowsWindow::GetClientSize() const
{
	if (myClientSize == Vector2i(0, 0))
	{
		return { myDescription.width, myDescription.height };
	}

	return myClientSize;
}

void WindowsWindow::SetInputState(InputState* aState)
{
	myInputHandler.SetInputState(aState);
}

void* WindowsWindow::GetNativeHandle() const
{
	return myWindowHandle;
}

Vector2i WindowsWindow::GetScreenSize() const
{
	int x = GetSystemMetrics(SM_CXSCREEN);
	int y = GetSystemMetrics(SM_CYSCREEN);
	return {x,y};
}


// This function takes in a wParam from the WM_DROPFILES message and 
// prints all the files to a message box.
void WindowsWindow::HandleFiles(WPARAM wParam)
{

	if (!myFileDropCallbackFunc) return;

	// DragQueryFile() takes a LPWSTR for the name so we need a TCHAR string
	TCHAR szName[MAX_PATH];

	// Here we cast the wParam as a HDROP handle to pass into the next functions
	HDROP hDrop = (HDROP)wParam;

	// This functions has a couple functionalities.  If you pass in 0xFFFFFFFF in
	// the second parameter then it returns the count of how many filers were drag
	// and dropped.  Otherwise, the function fills in the szName string array with
	// the current file being queried.
	int count = DragQueryFile(hDrop, 0xFFFFFFFF, szName, MAX_PATH);
	POINT pos{};
	DragQueryPoint(hDrop, &pos);
	std::vector<std::string> files;
	files.reserve(count);
	// Here we go through all the files that were drag and dropped then display them
	for (int i = 0; i < count; i++)
	{
		// Grab the name of the file associated with index "i" in the list of files dropped.
		// Be sure you know that the name is attached to the FULL path of the file.
		DragQueryFile(hDrop, i, szName, MAX_PATH);
#ifdef _UNICODE
		files.emplace_back(str::WideToString(szName));
#else
		files.emplace_back(szName);
#endif

		// Bring up a message box that displays the current file being processed
		//MessageBox(GetForegroundWindow(), szName, L"Current file received", MB_OK);
	}

	// Finally, we destroy the HDROP handle so the extra memory
	// allocated by the application is released.
	DragFinish(hDrop);

	myFileDropCallbackFunc({ pos.x, pos.y }, files);
}


LRESULT WindowsWindow::ProcessMessage(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	hWnd;
	wParam;
	lParam;

	if (myInputCallback && myInputCallback(hWnd, uMsg, wParam, lParam))
	{
		//return DefWindowProc(hWnd, uMsg, wParam, lParam);
		return 0;
	}



	if (myInputHandler.UpdateEvents(hWnd, uMsg, wParam, lParam))
	{
		return 0;
	}

	switch (uMsg)
	{
	case WM_SIZE:
	{

		UINT width = LOWORD(lParam);
		UINT height = HIWORD(lParam);


		if (wParam != SIZE_MINIMIZED)
		{
			myClientSize.x = static_cast<int>(width);
			myClientSize.y = static_cast<int>(height);
			myShouldResize = true;
		}
	}
		return 0;
	case WM_CLOSE:
		myShouldClose = true;
		return 0;
	case WM_DROPFILES:
		HandleFiles(wParam);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		DestroyWindow(myWindowHandle);
		myShouldClose = true;
		return 0;
	case WM_KEYDOWN:
		return 0;
	default:
		return DefWindowProc(hWnd, uMsg, wParam, lParam);
	}
}

LRESULT WindowsWindow::WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	LONG_PTR lpUserData = GetWindowLongPtr(hWnd, GWLP_USERDATA);

	if (lpUserData)
	{
		WindowsWindow* window = (WindowsWindow*)lpUserData;
		return window->ProcessMessage(hWnd, uMsg, wParam, lParam);
	}

	return DefWindowProc(hWnd, uMsg, wParam, lParam);
}

}