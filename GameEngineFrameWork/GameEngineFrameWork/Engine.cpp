#include "Engine.h"
#include "EngineGraphicsCore.h"

#include "TimeManager.h"
#include "InputManager.h"

/// <summary>
/// 엔진이 직접 소유하는 서브시스템(ImGuiLayer, Renderer)을 만든다
/// </summary>
Engine::Engine()
{
	m_imguiLayer = std::make_unique<ImGuiLayer>();
	m_renderer = std::make_unique<Renderer>();
}

/// <summary>
/// 서브시스템을 목록 끝에 추가한다. nullptr은 무시한다.
/// </summary>
void Engine::Register(ISubsystem* subsystem)
{
	if (subsystem != nullptr)
		m_subsystems.push_back(subsystem);
}

/// <summary>
/// 컨텍스트를 저장하고 등록 순서대로 OnInitialize를 호출한다.
/// 실패한 시점까지 초기화된 개수를 기록해 Shutdown에서 그만큼만 정리한다.
/// </summary>
bool Engine::Initialize(const EngineContext& context)
{
	m_context = context;
	m_initializedCount = 0;

	//Manager Instance 생성
	ManagerInitialize();

	for (ISubsystem* subsystem : m_subsystems)
	{
		if (subsystem->OnInitialize(m_context) == false)
			return false;
		++m_initializedCount;
	}
	m_isInitialized = true;
	return true;
}

/// <summary>
/// Manager를 순서대로 등록한다
/// </summary>
void Engine::ManagerInitialize()
{

	Register(TimeManager::GetInstance());
	Register(EngineGraphicsCore::GetInstance());
	//Renderer -> ImGui 순으로 등록
	Register(m_renderer.get()); // 메시를 먼저 그리고
	Register(m_imguiLayer.get()); // UI를 그 위에 그린다 
	Register(InputManager::GetInstance()); // LateUpdate에서 키 상태 갱신
}

/// <summary>
/// 등록 순서대로 OnUpdate를 호출한다.
/// </summary>
void Engine::Update()
{
	for (ISubsystem* subsystem : m_subsystems)
		subsystem->OnUpdate();
}

/// <summary>
/// 카메라 하나를 목록으로 감싸 Render(cameras)에 넘긴다. nullptr이면 빈 목록(배경 + UI만)으로 그린다.
/// </summary>
void Engine::Render(Camera* camera)
{
	std::vector<Camera*> cameras;
	if (camera != nullptr)
	{
		cameras.push_back(camera);
	}
	Render(cameras);
}

/// <summary>
/// BeginFrame -> (카메라마다: BeginCamera -> 서브시스템 OnRenderCamera) -> 화면 전체 뷰포트 복구
/// -> 서브시스템 OnRender(오버레이) -> EndFrame 순서로 한 프레임을 그린다
/// 카메라 순번이 곧 프레임 상수버퍼 칸 번호이며, 칸이 모자라면 나머지 카메라는 건너띈다
/// </summary>
void Engine::Render(const std::vector<Camera*>& cameras)
{
	auto* graphics = EngineGraphicsCore::GetInstance();
	ID3D12GraphicsCommandList* cmdList = graphics->GetCommandList();

	graphics->BeginFrame(static_cast<UINT>(cameras.size()));

	UINT cameraIndex = 0;
	for (Camera* camera : cameras)
	{
		if (camera == nullptr) continue;
		if (graphics->BeginCamera(*camera, cameraIndex) == false)break;
		++cameraIndex;

		for (ISubsystem* subsystem : m_subsystems)
		{
			subsystem->OnRenderCamera(cmdList, *camera);
		}
		graphics->EndCamera(*camera);
	}

	graphics->SetViewport(graphics->GetScreenViewport());
	for (ISubsystem* subsystem : m_subsystems)
	{
		subsystem->OnRender(cmdList);
	}
	graphics->EndFrame();
}

/// <summary>
/// 등록 순서대로 OnLateUpdate를 호출한다.
/// </summary>
void Engine::LateUpdate()
{
	for (ISubsystem* subsystem : m_subsystems)
		subsystem->OnLateUpdate();
}

/// <summary>
/// 정상 초기화된 경우 GPU가 리소스를 다 쓸 때까지 기다린 뒤,
/// 초기화에 성공한 서브시스템만 역순으로 OnShutdown 한다. (초기화 도중 실패한 경우에도 안전)
/// </summary>
void Engine::Shutdown()
{
	if (m_isInitialized)
		EngineGraphicsCore::GetInstance()->FlushCommandQueue();

	for (size_t i = m_initializedCount; i > 0; --i)
		m_subsystems[i - 1]->OnShutdown();

	m_initializedCount = 0;
	m_isInitialized = false;
	m_subsystems.clear();
}


