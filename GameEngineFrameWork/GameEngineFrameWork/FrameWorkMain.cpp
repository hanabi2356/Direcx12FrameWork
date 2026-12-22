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
#include"RenderTexture.h"
#include"ViewportPanel.h"

/// <summary>
/// 프로그램 진입점
/// 윈도우를 만들고 서브시스템을 Engine에 등록한 뒤 메인 루프를 돌린다.
/// 창 크기가 바뀌면 프레임을 시작하기 전에 백버퍼 크기를 맞춘다
/// 화면을 좌우로 나눠 왼쪽은 에디터(Scene) 카메라, 오른쪽은 고정된 Game 카메라로 같은 씬을 그린다
/// 각 카메라의 aspect는 자기 뷰포트 크기(전체 크기 * 영역 비율) 기준으로 계산한다
/// 새 시스템은 Register 한 줄만 추가하면 초기화 / 업데이트 / 종료에 자동으로 포함된다
/// </summary>
/// <param name="hInstance">프로그램 인스턴스 핸들</param>
/// <param name="hPrevInstance">사용하지 않음 (항상 nullptr)</param>
/// <param name="lpCmdLine">명령줄 인자 (사용하지 않음)</param>
/// <param name="nCmdShow">창 표시 방식 (사용하지 않음)</param>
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

	Engine* engine = Engine::GetInstance();

	if (engine->Initialize(context) == false)
	{
		engine->Shutdown();
		return -1;
	}

	// ---- 카메라가 그릴 오프스크린 타겟 (실제 크기는 첫 프레임에 창 크기로 맞춰진다) ----
	RenderTexture sceneTexture;
	RenderTexture gameTexture;
	if (sceneTexture.Create(width, height) == false || gameTexture.Create(width, height) == false)
	{
		engine->Shutdown();
		return -1;
	}


	// ---- Scene 카메라 (에디터 전용, 기즈모 표시) ----
	Camera camera;
	camera.SetCameraType(Camera::CameraType::SceneView);
	camera.SetTargetTexture(&sceneTexture);
	camera.SetAspectRatio(static_cast<float>(width) / height);

	// 에디터 카메라: 우클릭+WASD 비행, 휠클릭 Pan, Alt+좌클릭 Orbit, 휠 Zoom (Scene 창 위에서만)
	EditorCamera editorCamera(camera);
	editorCamera.LookAt({ 0.0f, 1.0f, -5.0f }, { 0.0f, 0.0f, 0.0f });

	XMFLOAT4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
	camera.SetBackgroundColor(color);

	Scene scene("SampleScene");

	// ---- 공유 메시 (기본 도형은 오브젝트끼리 공유) ----
	MeshLibrary meshes;
	if (meshes.Initialize(EngineGraphicsCore::GetInstance()->GetDevice()) == false)
	{
		engine->Shutdown();
		return -1;
	}
	std::shared_ptr<Mesh> cubeMesh = meshes.Get("Cube");
	std::shared_ptr<Mesh> sphereMesh = meshes.Get("Sphere");
	std::shared_ptr<Mesh> planeMesh = meshes.Get("Plane");

	// ---- Main Camera (Game 창에 그리는 씬 카메라) ----

	//(0, 3, -6)에서 아래로 atan(3/6) ≈ 26.57도 숙여 원점을 바라보는 카메라 오브젝트 (Hierarchy에 표시됨)
	GameObject* mainCameraObject = scene.CreateGameObject("Main Camera");
	mainCameraObject->GetTransform()->SetLocalPosition({ 0.0f, 3.0f, -6.0f });
	mainCameraObject->GetTransform()->SetLocalEulerAngles({ 26.57f, 0.0f, 0.0f });

	//Game 텍스처에 그리는 카메라 컴포넌트 (위치 / 방향은 위 Transform을 따라감)
	CameraComponent* mainCamera = mainCameraObject->AddComponent<CameraComponent>();
	mainCamera->GetCamera().SetTargetTexture(&gameTexture);
	mainCamera->GetCamera().SetBackgroundColor({ 0.15f, 0.15f, 0.2f, 1.0f });

	//삭제되어도 끊어진 포인터가 남지 않도록 포인터 대신 id로 기억한다
	const uint64_t mainCameraId = mainCameraObject->GetId();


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

	// Hierarchy(왼쪽)와 Inspector(오른쪽) 사이를 위(Scene) / 아래(Game)로 나눈 첫 실행 배치
	editor.AddPanel(std::unique_ptr<IEditorPanel>(new ViewportPanel("Scene", &camera, sceneTexture, true, { 260.0f, 19.0f, 757.0f, 350.0f })));
	editor.AddPanel(std::unique_ptr<IEditorPanel>(new ViewportPanel("Game", nullptr, gameTexture, false, { 260.0f, 369.0f, 757.0f, 351.0f })));

	while (window.ProcessMessages())
	{
		int resizeWidth = 0;
		int resizeHeight = 0;
		if (window.ConsumeResize(resizeWidth, resizeHeight))
		{
			EngineGraphicsCore::GetInstance()->Resize(resizeWidth, resizeHeight);
		}

		engine->Update();

		editor.Draw();            // UI 그리기 + 생성/삭제/부모 변경 적용
		editorCamera.Update(TimeManager::GetInstance()->GetDeltaTime());
		scene.Update();
		camera.Update();

		//그리는 순서 = 목록 순서. Main Camera는 삭제 / 비활성일 수 있으므로 매 프레임 찾아서 넣는다
		std::vector<Camera*>cameras = { &camera };
		if (GameObject* found = scene.FindById(mainCameraId))
		{
			CameraComponent* cameraComponent = found->GetComponent<CameraComponent>();
			if (cameraComponent != nullptr && found->IsActiveInHierarchy())
			{
				cameras.push_back(&cameraComponent->GetCamera());
			}
		}
		scene.Render(Engine::GetInstance()->GetRenderer());   // 그릴 목록만 제출
		editor.SubmitGizmos(Engine::GetInstance()->GetRenderer()); // 선택 표시 (와이어프레임)
		engine->Render(cameras);   // 카메라마다 Renderer -> 마지막에 ImGui
		engine->LateUpdate();
	}
	// GPU가 텍스처를 다 쓴 뒤, 디바이스가 정리되기 전에 텍스처를 먼저 놓는다.
	EngineGraphicsCore::GetInstance()->FlushCommandQueue();
	sceneTexture.Release();
	gameTexture.Release();

	engine->Shutdown();
	EngineGraphicsCore::DestroyManager();
	return 0;
}

