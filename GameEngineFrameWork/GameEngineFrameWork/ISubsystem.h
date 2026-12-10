#pragma once
#include<Windows.h>

struct ID3D12GraphicsCommandList;
class Camera;

/// <summary>
/// 서브시스템 초기화에 필요한 공통 정보
/// </summary>
struct EngineContext
{
	HWND hWnd = nullptr;
	int width = 0;
	int height = 0;
};

/// <summary>
/// Engine에 등록되는 모든 시스템의 공통 인터페이스
/// 필요한 단계만 override 하면 된다.
/// </summary>
class ISubsystem
{
public:
	virtual ~ISubsystem() = default;

	/// <summary>
	/// 시스템 초기화. false를 반환하면 Engine 초기화가 중단된다.
	/// </summary>
	virtual bool OnInitialize(const EngineContext& context) { return true; }

	/// <summary>
	/// 게임 로직 이전에 매 프레임 호출 (등록 순서)
	/// </summary>
	virtual void OnUpdate() {}

	/// <summary>
	/// 렌더링 이후 매 프레임 호출 (등록 순서)
	/// </summary>
	virtual void OnLateUpdate() {}

	/// <summary>
	/// 카메라마다 한 번씩 호출
	/// 뷰포트와 프레임 상수버퍼(b0)가 이 카메라 기준으로 설정되고 화면 Clear까지 끝난 상태
	/// 씬 메시처럼 카메라마다 다시 그려야 하는 것을 여기서 그린다
	/// </summary>
	virtual void OnRenderCamera(ID3D12GraphicsCommandList* cmdList, const Camera& camera) {}

	/// <summary>
	/// 화면 Clear 이후, EndFrame 이전에 호출 (등록 순서)
	/// </summary>
	virtual void OnRender(ID3D12GraphicsCommandList* cmdList) {}

	/// <summary>
	/// 시스템 정리 (등록 역순)
	/// </summary>
	virtual void OnShutdown() {}
};
