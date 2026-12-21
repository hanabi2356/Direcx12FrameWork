#include "Window.h"
#include"InputManager.h"
#include<windowsx.h>
#include "imgui.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);



LRESULT CALLBACK Window::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_NCCREATE)
	{
		const CREATESTRUCT* create = reinterpret_cast<const CREATESTRUCT*>(lParam);
		SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
		return DefWindowProc(hWnd, message, wParam, lParam);
	}

	if (ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam)) return true;


	InputManager* input = InputManager::GetInstance();

	switch (message)
	{
	case WM_SIZE:
	{
		Window* window = reinterpret_cast<Window*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
		if (window != nullptr)
		{
			window->OnSize(LOWORD(lParam), HIWORD(lParam));
			break;
		}
	}
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		if (wParam < 256) input->OnKeyDown(wParam);
		break;
	case WM_KEYUP:
	case WM_SYSKEYUP:
		if (wParam < 256) input->OnKeyUp(wParam);
		break;
	case WM_MOUSEMOVE:
		input->OnMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_LBUTTONDOWN:
		input->OnMouseDown(VK_LBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_LBUTTONUP:
		input->OnMouseUp(VK_LBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_RBUTTONDOWN:
		input->OnMouseDown(VK_RBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_RBUTTONUP:
		input->OnMouseUp(VK_RBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_MBUTTONDOWN:
		input->OnMouseDown(VK_MBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_MBUTTONUP:
		input->OnMouseUp(VK_MBUTTON, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
		break;
	case WM_MOUSEWHEEL:
		input->OnMouseWheel(wParam);
		break;
	case WM_KILLFOCUS:
		input->OnFocusLost();
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

/// <summary>
/// 최소화(크기 0)와 같은 크기는 무시하고, 새 크기를 저장한 뒤 변경 표시를 남긴다
/// 최소화 후 원래 크기로 복원하면 저장된 크기와 같으므로 버퍼를 다시 만들지 않는다
/// </summary>
/// <param name="width">새 클라이언트 너비(픽셀)</param>
/// <param name="height">새 클라이언트 높이(픽셀)</param>
void Window::OnSize(int width, int height)
{
	if (width <= 0 || height <= 0) return;
	if (width == m_width && height == m_height) return;

	m_width = width;
	m_height = height;
	m_isResize = true;

}

Window::Window(HINSTANCE hInstance, int width, int height)
	:m_hInstance(hInstance), m_hWnd(nullptr), m_width(width), m_height(height)
{

}

Window::~Window()
{
	if (m_hWnd) DestroyWindow(m_hWnd);
}

/// <summary>
/// 창 클래스를 등록하고, 클라이언트 영역이 지정한 크기가 되도록 창을 만들어 표시한다
/// CreateWindowExW의 마지막 인자로 this를 넘겨 WndProc이 이 객체를 찾을 수 있게 한다
/// </summary>
bool Window::Create()
{
	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = Window::WndProc;
	wc.hInstance = m_hInstance;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = L"GameEngineFrameWork";

	if (!RegisterClassExW(&wc)) return false;
	RECT wr = { 0, 0, m_width, m_height };

	AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

	m_hWnd = CreateWindowExW(
		0, L"GameEngineFrameWork", L"DX12 Game Framework",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		wr.right - wr.left, wr.bottom - wr.top,
		nullptr, nullptr, m_hInstance, this);

	if (!m_hWnd) return false;
	ShowWindow(m_hWnd, SW_SHOW);
	UpdateWindow(m_hWnd);
	
	return true;

}

bool Window::ProcessMessages()
{
	MSG msg = {};
	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT) return false;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
	return true;
}

/// <summary>
/// 크기 변동 표시가 있으면 지우고 마지막 크기를 넘긴다
/// </summary>
/// <param name="outWidth">새 클랑이언트 너비를 받을 변수 (true일 때만 기록)</param>
/// <param name="outHeight">새 클라이언트 높이를 받을 변수 (true일 때만 기록)</param>
/// <returns></returns>
bool Window::ConsumeResize(int& outWidth, int& outHeight)
{
	if (m_isResize == false) return false;

	m_isResize = false;
	outWidth = m_width;
	outHeight = m_height;

	return true;
}
