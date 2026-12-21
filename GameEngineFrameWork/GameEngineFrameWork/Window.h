#pragma once
#include<Windows.h>
#include<string>
using namespace std;
class Window
{
public:
	/// <summary>
	/// 창 생성에 필요한 값을 저장한다 (실제 창은 Create에서 만든다)
	/// </summary>
	/// <param name="hInstance">프로그램 인스턴스 핸들</param>
	/// <param name="width">클라이언트 영역 너비(픽셀)</param>
	/// <param name="height">클라이언트 영역 높이(픽셀)</param>
	Window(HINSTANCE hInstance, int width, int height);

	/// <summary>
	/// 남아 있는 창을 파괴한다
	/// </summary>
	~Window();

	/// <summary>
	/// 창 클래스를 등록하고 창을 만들어 화면에 표시한다. 실패하면 false반환
	/// </summary>
	bool Create();

	/// <summary>
	/// 쌓인 메시지를 모두 처리한다. WM_QUIT을 받으면 false
	/// </summary>
	/// <returns></returns>
	bool ProcessMessages();

	/// <summary>
	/// 마지막 호출 이후 창 크기가 바뀌었으면 새 크기를 넘기고 true를 반환한다
	/// 한 번 꺼내면 표시가 지워지므로, 여러 번 바뀌어도 마지막 크기로 한 번만 처리된다
	/// </summary>
	/// <param name="outWidth">새 클라이언트 너비를 받을 변수 (true일 때만 기록)</param>
	/// <param name="outHight">새 클라이언트 높이를 받을 변수 (true일 때만 기록)</param>
	/// <returns></returns>
	bool ConsumeResize(int& outWidth, int& outHeight);

	/// <summary>
	/// 창 핸들을 반환한다
	/// </summary>
	HWND GetHWND() const { return m_hWnd; }
private:

	/// <summary>
	/// 창 메시지를 ImGui와 InputManager에 전달하고, 크기 변경은 Window 객체에 기록한다
	/// </summary>
	/// <param name="hWnd">메시지를 받은 창 핸들</param>
	/// <param name="message">메시지 정류 (WM_...)</param>
	/// <param name="wParam">메시지별 추가 정보 (키 코드, 크기 변경 종류 등)</param>
	/// <param name="lParam">메시지별 추가 정보 (마우스 좌표, 새 크기 등)</param>
	/// <returns></returns>
	static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

	/// <summary>
	/// WM_SIZE를 받아 새 크기를 기록한다. 최소화(크기 0)나 같은 크기면 무시한다
	/// </summary>
	/// <param name="width"></param>
	/// <param name="height"></param>
	void OnSize(int width, int height);

	HINSTANCE m_hInstance;
	HWND m_hWnd;
	int m_width;
	int m_height;
	
	bool m_isResize = false;
};

