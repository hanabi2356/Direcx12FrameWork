#include "Engine.h"
#include "EngineGraphicsCore.h"

#include "TimeManager.h"
#include "InputManager.h"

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
/// BeginFrame → 카메라 뷰포트 설정 → Clear → 서브시스템 OnRender → EndFrame 순서로 한 프레임을 그린다.
/// </summary>
void Engine::Render(Camera* camera)
{
	auto* graphics = EngineGraphicsCore::GetInstance();

	graphics->BeginFrame(camera);

	const auto& rect = camera->GetViewportRect();
	D3D12_VIEWPORT vp = {};
	vp.TopLeftX = rect.x * m_context.width;
	vp.TopLeftY = rect.y * m_context.height;
	vp.Width = rect.z * m_context.width;
	vp.Height = rect.w * m_context.height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	graphics->SetViewport(vp);

	graphics->Clear(camera->GetClearFlags(), camera->GetBackgroundColor());

	for (ISubsystem* subsystem : m_subsystems)
		subsystem->OnRender(graphics->GetCommandList());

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


