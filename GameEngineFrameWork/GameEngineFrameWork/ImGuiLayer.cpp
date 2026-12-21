#include "ImGuiLayer.h"
#include "EngineGraphicsCore.h"
#include "InputManager.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx12.h"

/// <summary>
/// ImGui 컨텍스트를 만들고, 그래픽스 코어의 디바이스 / 큐 / 전용 SRV 힙으로 DX12 백엔드를 초기화한다.
/// </summary>
/// <param name="context">창 핸들과 초기 화면 크기</param>
bool ImGuiLayer::OnInitialize(const EngineContext& context)
{
	auto* graphics = EngineGraphicsCore::GetInstance();

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	ImGui::StyleColorsDark();
	if (ImGui_ImplWin32_Init(context.hWnd) == false)
		return false;

	ID3D12DescriptorHeap* srvHeap = graphics->GetImGuiSrvHeap();

	ImGui_ImplDX12_InitInfo initInfo = {};
	initInfo.Device = graphics->GetDevice();
	initInfo.CommandQueue = graphics->GetCommandQueue();
	initInfo.NumFramesInFlight = 2;
	initInfo.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	initInfo.SrvDescriptorHeap = srvHeap;
	initInfo.LegacySingleSrvCpuDescriptor = srvHeap->GetCPUDescriptorHandleForHeapStart();
	initInfo.LegacySingleSrvGpuDescriptor = srvHeap->GetGPUDescriptorHandleForHeapStart();
	return ImGui_ImplDX12_Init(&initInfo);
}

/// <summary>
/// DX12 / Win32 백엔드 순서로 새 프레임을 시작하고,
/// UI가 마우스 / 키보드를 가져가는지 InputManager에 알려 씬 조작과 겹치지 않게 한다.
/// </summary>
void ImGuiLayer::OnUpdate()
{
	ImGui_ImplDX12_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	const ImGuiIO& io = ImGui::GetIO();
	InputManager::GetInstance()->SetUICapture(io.WantCaptureMouse, io.WantCaptureKeyboard);
}

/// <summary>
/// ImGui::Render로 드로우 데이터를 확정하고, ImGui SRV 힙을 바인딩한 뒤 그린다.
/// </summary>
void ImGuiLayer::OnRender(ID3D12GraphicsCommandList* cmdList)
{
	ImGui::Render();

	ID3D12DescriptorHeap* heaps[] = { EngineGraphicsCore::GetInstance()->GetImGuiSrvHeap() };
	cmdList->SetDescriptorHeaps(1, heaps);
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), cmdList);
}

/// <summary>
/// 초기화의 역순으로 DX12 / Win32 백엔드와 컨텍스트를 정리한다.
/// </summary>
void ImGuiLayer::OnShutdown()
{
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
}
