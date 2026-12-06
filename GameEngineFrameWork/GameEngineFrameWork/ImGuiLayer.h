#pragma once
#include"ISubsystem.h"

/// <summary>
/// ImGui 초기화 / 프레임 시작 / 그리기 / 종료를 담당하는 서브시스템
/// 반드시 EngineGraphicsCore 다음에 등록해야 한다.
/// </summary>
class ImGuiLayer : public ISubsystem
{
public:
	/// <summary>
	/// ImGui 컨텍스트와 Win32 / DX12 백엔드를 초기화한다.
	/// </summary>
	bool OnInitialize(const EngineContext& context) override;

	/// <summary>
	/// ImGui 새 프레임을 시작한다. 이후 게임 코드에서 ImGui 위젯을 호출할 수 있다.
	/// </summary>
	void OnUpdate() override;

	/// <summary>
	/// 이번 프레임의 ImGui 드로우 데이터를 만들어 커맨드 리스트에 기록한다.
	/// </summary>
	void OnRender(ID3D12GraphicsCommandList* cmdList) override;

	/// <summary>
	/// ImGui 백엔드와 컨텍스트를 정리한다.
	/// </summary>
	void OnShutdown() override;
};
