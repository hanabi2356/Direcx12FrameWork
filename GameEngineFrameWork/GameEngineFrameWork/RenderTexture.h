#pragma once
#include "Common.h"

/// <summary>
/// 카메라가 백버퍼 대신 그릴 수 있는 오프스크린 렌더 타겟 (Unity의 RenderTexture)
/// 색 텍스처(RTV + ImGui에서 읽을 SRV)와 깊이 텍스처(DSV)를 한 쌍으로 가진다.
/// 평소에는 PIXEL_SHADER_RESOURCE 상태로 두고, 카메라가 그리는 동안만 RENDER_TARGET으로 바꾼다.
/// </summary>
class RenderTexture
{
public:
	/// <summary>
	/// 빈 상태로 만들고 실제 리소스는 Create에서 만든다
	/// </summary>
	RenderTexture() = default;

	/// <summary>
	/// 남아 있는 리소스를 해제(GPU가 다 쓴 뒤에 소멸되어야 한다)
	/// </summary>
	~RenderTexture();

	RenderTexture(const RenderTexture&) = delete;
	RenderTexture& operator=(const RenderTexture&) = delete;


	/// <summary>
	/// 처음 한 번: RTV / DSV 힙과 ImGui SRV 칸을 확보하고, width * height 크기로 색 / 깊이 텍스처를 만든다
	/// </summary>
	bool Create(UINT width, UINT height);

	/// <summary>
	/// 크기가 바뀐 경우에만 GPU 작업을 기다린 뒤 색 / 깊이 텍스처를 새 크기로 다시 만든다
	/// 아직 Create 전이면 Create를 대신 호출
	/// </summary>
	bool Resize(UINT width, UINT height);

	/// <summary>
	/// 텍스처와 서술자 힙을 해제한다. 호출 전에 GPU 작업이 끝나 있어야 한다.
	/// </summary>
	void Release();

	/// <summary>
	/// 그리기 시작: PIXEL_SHADER_RESOURCE -> RENDER_TARGET 상태로 변경
	/// </summary>
	void BeginRender(ID3D12GraphicsCommandList* cmdList);

	/// <summary>
	/// 그리기 끝: RENDER_TARGET -> PIXEL_SHADER_RESOURCE 상태로 되돌려 ImGui가 읽을 수 있게 한다
	/// </summary>
	void EndRender(ID3D12GraphicsCommandList* cmdList);

	/// <summary>
	/// 색 텍스처의 RTV 핸들
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE GetRtv() const { return m_rtvHeap->GetCPUDescriptorHandleForHeapStart(); }

	/// <summary>
	/// 깊이 텍스처의 DSV 핸들
	/// </summary>
	D3D12_CPU_DESCRIPTOR_HANDLE GetDsv() const { return m_dsvHeap->GetCPUDescriptorHandleForHeapStart(); }

	/// <summary>
	/// ImGui::Image에 넘길 텍스처 id (ImGui SRV 힙 안의 GPU 핸들 값)
	/// </summary>
	/// <returns></returns>
	UINT64 GetImGuiTextureId() const { return m_srvGpu.ptr; }

	/// <summary>
	/// 현재 텍스처 가로 크기(픽셀) 반환
	/// </summary>
	UINT GetWidth() const { return m_width; }

	/// <summary>
	/// 현재 텍스처 세로 크기(픽셀) 반환
	/// </summary>
	UINT GetHeight() const { return m_height; }

	/// <summary>
	/// 색 / 깊이 텍스처가 만들어쟈 있어 그릴 수 있는 상태인지 확인
	/// </summary>
	bool IsValid() const { return m_color != nullptr && m_depth != nullptr; }

private:
	bool CreateResources();
	void ReleaseResources();
	void Transition(ID3D12GraphicsCommandList* cmdList, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after);
private:
	ComPtr<ID3D12Resource> m_color;
	ComPtr<ID3D12Resource> m_depth;
	ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
	ComPtr<ID3D12DescriptorHeap> m_dsvHeap;

	D3D12_CPU_DESCRIPTOR_HANDLE m_srvCpu = {};
	D3D12_GPU_DESCRIPTOR_HANDLE m_srvGpu = {};

	UINT m_width = 0;
	UINT m_height = 0;
};

