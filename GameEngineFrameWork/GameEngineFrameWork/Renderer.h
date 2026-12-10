#pragma once
#include<vector>
#include"Common.h"
#include"ISubsystem.h"
using namespace DirectX;

class Mesh;

/// <summary>
/// 한 프레임 동안 그릴 메시를 모았다가(Submit) 한꺼번에 그리는 서브시스템
/// Scene / 컴포넌트는 무엇을 그릴지만 알려주고, 어떻게 그리는지는 여기서만 안다.
/// EngineGraphicsCore 다음, ImGuiLayer 이전에 등록해야 UI가 메시 위에 그려진다.
/// </summary>
class Renderer : public ISubsystem
{
public:
	/// <summary>
	/// 이번 프레임 그리기 목록에 메시를 추가한다. mesh는 프레임이 끝날 때까지 살아 있어야 한다.
	/// </summary>
	void Submit(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color);

	/// <summary>
	/// 이번 프레임 와이어프레임 목록에 추가한다. 일반 메시를 모두 그린 뒤 그 위에 겹쳐 그린다. (선택 표시 등)
	/// </summary>
	void SubmitWireframe(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color);

	/// <summary>
	/// 오브젝트 상수버퍼를 초기 용량으로 만든다.
	/// </summary>
	bool OnInitialize(const EngineContext& context) override;

	/// <summary>
	/// 모아둔 목록을 상수버퍼에 올리고 하나씩 그린 뒤 목록을 비운다.
	/// </summary>
	void OnRenderCamera(ID3D12GraphicsCommandList* cmdList, const Camera& camera) override;

	/// <summary>
	/// 모든 카메라를 그린 뒤 이번 프레임 목록을 비운다
	/// </summary>
	void OnLateUpdate() override;
	
	/// <summary>
	/// 상수버퍼를 해제한다.
	/// </summary>
	void OnShutdown() override;

private:
	/// <summary>
	/// HLSL ObjectConstant(b1)와 같은 배치
	/// </summary>
	struct ObjectConstant
	{
		XMFLOAT4X4 world;
		XMFLOAT4 color;
	};

	struct DrawItem
	{
		const Mesh* mesh;
		XMFLOAT4X4 world;
		XMFLOAT4 color;
	};

	static const UINT ObjectCBStride = (sizeof(ObjectConstant) + 255) & ~255;

	bool EnsureCapacity(size_t count);
	void DrawItems(ID3D12GraphicsCommandList* cmdList, const std::vector<DrawItem>& items, size_t firstSlot);
	static DrawItem MakeItem(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color);
	void ReleaseBuffer();

	std::vector<DrawItem> m_drawItems;
	std::vector<DrawItem> m_wireframeItems;
	ComPtr<ID3D12Resource> m_objectCB;
	BYTE* m_objectCBMapped = nullptr;
	size_t m_capacity = 0;
};
