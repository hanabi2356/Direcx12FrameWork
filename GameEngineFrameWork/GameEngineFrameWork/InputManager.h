#pragma once
#include<Windows.h>
#include"Singleton.h"
#include"ISubsystem.h"
#include<unordered_map>
enum class KeyState
{
	None,
	Down,
	Pressed,
	Up
};

class InputManager : public Singleton<InputManager>, public ISubsystem
{
	friend class Singleton<InputManager>;

public:
    void Initialize(int screenWidth, int screenHeight);
	void Update();

    /// <summary>
    /// ISubsystem: 화면 크기로 입력 초기화
    /// </summary>
    bool OnInitialize(const EngineContext& context) override { Initialize(context.width, context.height); return true; }

    /// <summary>
    /// ISubsystem: 렌더링 이후 키 상태 전이 (게임 로직이 이번 프레임 입력을 본 뒤에 갱신)
    /// </summary>
    void OnLateUpdate() override { Update(); }

    // Window::WndProc에서 호출
    void OnKeyDown(WPARAM wParam);
    void OnKeyUp(WPARAM wParam);
    void OnMouseMove(int x, int y);
    void OnMouseDown(WPARAM wParam, int x, int y);
    void OnMouseUp(WPARAM wParam, int x, int y);
    void OnMouseWheel(WPARAM wParam);

    /// <summary>
    /// 창이 포커스를 잃었을 때 호출: 눌려 있던 키를 모두 Up으로 바꿔 키가 눌린 채로 남지 않게 한다.
    /// </summary>
    void OnFocusLost();

    /// <summary>
    /// UI(ImGui)가 이번 프레임 마우스 / 키보드 입력을 가져가는지 기록한다. UI 레이어가 매 프레임 호출한다.
    /// </summary>
    void SetUICapture(bool mouse, bool keyboard) { m_isMouseOverUI = mouse; m_isKeyboardCapturedByUI = keyboard; }

    // 조회
    bool IsKeyDown(int key);     // 이번 프레임에 막 누름
    bool IsKeyUp(int key);       // 이번 프레임에 막 뗌
    bool IsKeyPressed(int key);  // 누르고 있음 (Down | Pressed)

    int GetMouseX() const { return m_mouseX; }
    int GetMouseY() const { return m_mouseY; }
    int GetMouseWheelDelta() const { return m_mouseWheelDelta; }
    int GetMouseDeltaX() const { return m_mouseDeltaX; }   // 이번 프레임 마우스 이동량 (픽셀)
    int GetMouseDeltaY() const { return m_mouseDeltaY; }

    // 씬 조작 코드는 이 값이 true면 입력을 무시해야 한다.
    bool IsMouseOverUI() const { return m_isMouseOverUI; }
    bool IsKeyboardCapturedByUI() const { return m_isKeyboardCapturedByUI; }
    int GetScreenWidth() const { return m_screenWidth; }
    int GetScreenHeight() const { return m_screenHeight; }

private:
    InputManager();
    ~InputManager() override;
    std::unordered_map<int, KeyState> m_keyStates;
    int m_mouseX;
    int m_mouseY;
    int m_mouseWheelDelta;
    int m_mouseDeltaX = 0;
    int m_mouseDeltaY = 0;
    bool m_isMouseOverUI = false;
    bool m_isKeyboardCapturedByUI = false;
    int m_screenWidth;
    int m_screenHeight;
};

