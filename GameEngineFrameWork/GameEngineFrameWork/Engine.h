#pragma once
#include<vector>
#include<memory>
#include"ISubsystem.h"
#include "Singleton.h"
#include "Renderer.h"
#include "ImGuiLayer.h"

class Camera;


/// <summary>
/// 등록된 서브시스템의 초기화 / 업데이트 / 렌더 / 종료 순서를 관리한다.
/// 서브시스템의 소유권은 갖지 않는다.
/// </summary>
class Engine : public Singleton<Engine>
{
	friend class Singleton<Engine>;
public:
	
	/// <summary>
	/// 서브시스템을 등록한다. 등록 순서가 곧 초기화·업데이트 순서이다.
	/// </summary>
	void Register(ISubsystem* subsystem);

	/// <summary>
	/// 등록 순서대로 초기화한다. 하나라도 실패하면 false를 반환한다.
	/// </summary>
	bool Initialize(const EngineContext& context);

	/// <summary>
	/// 게임 로직 이전 단계: 모든 서브시스템의 OnUpdate 호출
	/// </summary>
	void Update();

	/// <summary>
	/// 카메라 기준으로 프레임을 그리고, 그 사이에 서브시스템의 OnRender를 호출한다.
	/// </summary>
	void Render(Camera* camera);

	/// <summary>
	/// 목록 순서대로 카메라마다 OnRenderCamera를 호출하고, 마지막에 화면 전체로 OnRender(오버레이)를 호출한다
	/// 같은 타겟에 그리면 뒤에 있는 카메라가 앞 카메라 위에 그려진다
	/// 카메라 수에 고정된 최대치는 없으며, 필요한 상수버퍼 칸은 프레임을 시작할 때 자동으로 늘어난다
	/// </summary>
	/// <param name="cameras">그릴 순서대로 담은 카메라 목록 (nullptr 항목은 건너뛴다)</param>
	void Render(const std::vector<Camera*>& cameras);

	/// <summary>
	/// 렌더링 이후 단계: 모든 서브시스템의 OnLateUpdate 호출
	/// </summary>
	void LateUpdate();

	/// <summary>
	/// GPU 작업 완료를 기다린 뒤, 초기화된 서브시스템을 역순으로 정리한다.
	/// </summary>
	void Shutdown();

	Renderer& GetRenderer() const { return *m_renderer; }
private:
	Engine();
	void ManagerInitialize();
private:
	std::vector<ISubsystem*> m_subsystems;
	size_t m_initializedCount = 0;
	bool m_isInitialized = false;
	EngineContext m_context;
	std::unique_ptr<ImGuiLayer> m_imguiLayer;
	std::unique_ptr<Renderer> m_renderer;
};
