#include"Common.h"
#include"Window.h"
#include"TimeManager.h"
#include"InputManager.h"
#include"EngineGraphicsCore.h"
#include"ComponentHeader.h"
#include"Engine.h"
#include"ImGuiLayer.h"

/// <summary>
/// 프로그램 진입점
/// 윈도우를 만들고 서브시스템을 Engine에 등록한 뒤 메인 루프를 돌린다.
/// 새 시스템은 Register 한 줄만 추가하면 초기화 / 업데이트 / 종료에 자동으로 포함된다.
/// </summary>
int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR lpCmdLine,
	_In_ int nCmdShow)
	
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);
	UNREFERENCED_PARAMETER(nCmdShow);

	const int width = 1280;
	const int height = 720;

	Window window(hInstance, width, height);
	if (window.Create() == false) return -1;

	EngineContext context;
	context.hWnd = window.GetHWND();
	context.width = width;
	context.height = height;

	// 등록 순서 = 초기화 / 업데이트 순서, 종료는 역순
	ImGuiLayer imguiLayer;
	Engine engine;
	engine.Register(TimeManager::GetInstance());
	engine.Register(EngineGraphicsCore::GetInstance());
	engine.Register(&imguiLayer);                       // Graphics 이후에 등록
	engine.Register(InputManager::GetInstance());       // LateUpdate에서 키 상태 갱신

	if (engine.Initialize(context) == false)
	{
		engine.Shutdown();
		return -1;
	}

	Camera camera;
	camera.SetAspectRatio(static_cast<float>(width) / height);
	camera.SetPosition(XMVectorSet(0.0f, 1.0f, -5.0f, 1.0f));
	camera.SetLookAt(XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f));

	XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
	camera.SetBackgroundColor(color);

	Scene scene("SampleScene");

	while (window.ProcessMessages())
	{
		engine.Update();

		scene.Update();
		camera.Update();

		engine.Render(&camera);
		engine.LateUpdate();
	}

	engine.Shutdown();
	EngineGraphicsCore::DestroyManager();
	return 0;
}

