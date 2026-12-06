#include"Common.h"
#include"Window.h"
#include"TimeManager.h"
#include"InputManager.h"
#include"EngineGraphicsCore.h"
#include"ComponentHeader.h"
#include"Engine.h"
#include"ImGuiLayer.h"
#include"Renderer.h"
#include"Mesh.h"
#include"Primitives.h"
#include"MeshRenderer.h"
#include"EditorCamera.h"
#include"MeshLibrary.h"
#include"EditorLayer.h"
#include"EditorPanels.h"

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
	Renderer renderer;
	ImGuiLayer imguiLayer;
	Engine engine;
	engine.Register(TimeManager::GetInstance());
	engine.Register(EngineGraphicsCore::GetInstance());
	engine.Register(&renderer);                         // 메시를 먼저 그리고
	engine.Register(&imguiLayer);                       // UI를 그 위에 그린다
	engine.Register(InputManager::GetInstance());       // LateUpdate에서 키 상태 갱신

	if (engine.Initialize(context) == false)
	{
		engine.Shutdown();
		return -1;
	}

	Camera camera;
	camera.SetAspectRatio(static_cast<float>(width) / height);

	// 에디터 카메라: 우클릭+WASD 비행, 휠클릭 Pan, Alt+좌클릭 Orbit, 휠 Zoom
	EditorCamera editorCamera(camera);
	editorCamera.LookAt({ 0.0f, 1.0f, -5.0f }, { 0.0f, 0.0f, 0.0f });

	XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
	camera.SetBackgroundColor(color);

	Scene scene("SampleScene");

	// ---- 공유 메시 (기본 도형은 오브젝트끼리 공유) ----
	MeshLibrary meshes;
	if (meshes.Initialize(EngineGraphicsCore::GetInstance()->GetDevice()) == false)
	{
		engine.Shutdown();
		return -1;
	}
	std::shared_ptr<Mesh> cubeMesh = meshes.Get("Cube");
	std::shared_ptr<Mesh> sphereMesh = meshes.Get("Sphere");
	std::shared_ptr<Mesh> planeMesh = meshes.Get("Plane");

	// ---- 샘플 오브젝트 ----

	GameObject* plane = scene.CreateGameObject("Plane");
	plane->GetTransform()->SetLocalPosition({ 0.0f, -0.5f, 0.0f });
	plane->AddComponent<MeshRenderer>(planeMesh, XMFLOAT4(0.6f, 0.6f, 0.6f, 1.0f));

	GameObject* cube = scene.CreateGameObject("Cube");
	cube->GetTransform()->SetLocalPosition({ -1.2f, 0.0f, 0.0f });
	cube->GetTransform()->SetLocalEulerAngles({ 0.0f, 30.0f, 0.0f });
	cube->AddComponent<MeshRenderer>(cubeMesh, XMFLOAT4(0.9f, 0.4f, 0.3f, 1.0f));

	GameObject* sphere = scene.CreateGameObject("Sphere");
	sphere->GetTransform()->SetLocalPosition({ 1.2f, 0.0f, 0.0f });
	sphere->AddComponent<MeshRenderer>(sphereMesh, XMFLOAT4(0.3f, 0.6f, 0.9f, 1.0f));

	// 계층 확인용: 큐브의 자식 (큐브와 함께 회전 / 이동)
	GameObject* child = scene.CreateGameObject("CubeChild", cube);
	child->GetTransform()->SetLocalPosition({ 0.0f, 0.9f, 0.0f });
	child->GetTransform()->SetLocalScale({ 0.4f, 0.4f, 0.4f });
	child->AddComponent<MeshRenderer>(cubeMesh, XMFLOAT4(0.95f, 0.8f, 0.2f, 1.0f));

	// ---- 에디터 UI ----
	EditorLayer editor(scene, meshes, editorCamera);
	editor.AddPanel(std::unique_ptr<IEditorPanel>(new HierarchyPanel()));
	editor.AddPanel(std::unique_ptr<IEditorPanel>(new InspectorPanel()));

	while (window.ProcessMessages())
	{
		engine.Update();

		editor.Draw();            // UI 그리기 + 생성/삭제/부모 변경 적용
		editorCamera.Update(TimeManager::GetInstance()->GetDeltaTime());
		scene.Update();
		camera.Update();

		scene.Render(renderer);   // 그릴 목록만 제출
		editor.SubmitGizmos(renderer); // 선택 표시 (와이어프레임)
		engine.Render(&camera);   // 실제 그리기 (Renderer → ImGui)
		engine.LateUpdate();
	}

	engine.Shutdown();
	EngineGraphicsCore::DestroyManager();
	return 0;
}

