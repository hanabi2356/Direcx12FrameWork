#include "Renderer.h"
#include "EngineGraphicsCore.h"
#include "Camera.h"
#include "Mesh.h"
#include <cstring>

namespace
{
	const size_t InitialCapacity = 256;
}

/// <summary>
/// 일반 그리기 목록에 추가한다. nullptr 메시는 무시한다.
/// </summary>
void Renderer::Submit(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color)
{
	if (mesh == nullptr) return;
	m_drawItems.push_back(MakeItem(mesh, world, color));
}

/// <summary>
/// 와이어프레임 목록에 추가한다. nullptr 메시는 무시한다.
/// </summary>
void Renderer::SubmitWireframe(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color)
{
	if (mesh == nullptr) return;
	m_wireframeItems.push_back(MakeItem(mesh, world, color));
}

/// <summary>
/// 오브젝트 상수버퍼를 InitialCapacity 개 크기로 만든다.
/// </summary>
bool Renderer::OnInitialize(const EngineContext& context)
{
	return EnsureCapacity(InitialCapacity);
}

/// <summary>
/// 일반 목록을 기본 파이프라인으로 먼저 그리고, 와이어프레임 목록을 그 위에 그린다.
/// 두 목록은 상수버퍼 칸을 이어서 쓴다. (일반: 0 ~ n-1, 와이어프레임: n ~)
/// 카메라가 여러 대여도 같은 칸에 같은 값을 다시 쓰므로 충돌하지 않는다.
/// 용량 확장은 첫 카메라에서만 일어나므로(이후 카메라는 개수가 같음) 이미 기록한 명령이 버퍼를 잃지 않는다.
/// BindDefaultPipeline이 현재 카메라의 프레임 상수버퍼를 다시 연결하므로 카메라별 View / Projection이 유지된다.
/// </summary>
void Renderer::OnRenderCamera(ID3D12GraphicsCommandList* cmdList, const Camera& camera)
{
	const size_t total = m_drawItems.size() + m_wireframeItems.size();
	if (total == 0) return;
	if (EnsureCapacity(total) == false) return;
	
	EngineGraphicsCore* graphics = EngineGraphicsCore::GetInstance();
	cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	if (m_drawItems.empty() == false)
	{
		graphics->BindDefaultPipeline();
		DrawItems(cmdList, m_drawItems, 0);
	}
	const bool drawGizmos = (camera.GetCameraType() == Camera::CameraType::SceneView);
	if (drawGizmos && m_wireframeItems.empty() == false)
	{
		graphics->BindWireframePipeline();
		DrawItems(cmdList, m_wireframeItems, m_drawItems.size());
	}
}


/// <summary>
/// 이번 프레임의 두 목록을 비운다
/// </summary>
void Renderer::OnLateUpdate()
{
	m_drawItems.clear();
	m_wireframeItems.clear();
}

/// <summary>
/// 상수버퍼 매핑을 풀고 해제한다.
/// </summary>
void Renderer::OnShutdown()
{
	ReleaseBuffer();
	m_drawItems.clear();
	m_wireframeItems.clear();
}

/// <summary>
/// 항목마다 상수버퍼의 (firstSlot + i)번째 칸(256바이트 정렬)에 값을 쓰고 b1에 연결해 그린다.
/// </summary>
void Renderer::DrawItems(ID3D12GraphicsCommandList* cmdList, const std::vector<DrawItem>& items, size_t firstSlot)
{
	const D3D12_GPU_VIRTUAL_ADDRESS baseAddress = m_objectCB->GetGPUVirtualAddress();
	for (size_t i = 0; i < items.size(); ++i)
	{
		const DrawItem& item = items[i];
		const size_t slot = firstSlot + i;

		ObjectConstant constant;
		constant.world = item.world;
		constant.color = item.color;
		memcpy(m_objectCBMapped + slot * ObjectCBStride, &constant, sizeof(ObjectConstant));

		cmdList->SetGraphicsRootConstantBufferView(EngineGraphicsCore::RootParam_ObjectCB, baseAddress + slot * ObjectCBStride);
		item.mesh->Draw(cmdList);
	}
}

/// <summary>
/// 월드 행렬은 셰이더(열 우선)에 맞게 전치해서 저장한다.
/// </summary>
Renderer::DrawItem Renderer::MakeItem(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color)
{
	DrawItem item;
	item.mesh = mesh;
	XMStoreFloat4x4(&item.world, XMMatrixTranspose(world));
	item.color = color;
	return item;
}

/// <summary>
/// 용량이 부족하면 2배씩 늘려 Upload 힙 상수버퍼를 새로 만들고 계속 매핑해 둔다.
/// 이전 프레임 GPU 작업은 BeginFrame에서 이미 끝났으므로 기존 버퍼를 바로 버려도 된다.
/// </summary>
bool Renderer::EnsureCapacity(size_t count)
{
	if (count <= m_capacity && m_objectCB) return true;

	size_t newCapacity = (m_capacity > 0) ? m_capacity : InitialCapacity;
	while (newCapacity < count) newCapacity *= 2;

	ReleaseBuffer();

	D3D12_HEAP_PROPERTIES heapProps = {};
	heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	desc.Width = static_cast<UINT64>(newCapacity) * ObjectCBStride;
	desc.Height = 1;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.SampleDesc.Count = 1;
	desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	ID3D12Device* device = EngineGraphicsCore::GetInstance()->GetDevice();
	if (device == nullptr) return false;
	if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&m_objectCB))))
		return false;

	D3D12_RANGE readRange = { 0, 0 };
	if (FAILED(m_objectCB->Map(0, &readRange, reinterpret_cast<void**>(&m_objectCBMapped))))
	{
		m_objectCB.Reset();
		return false;
	}

	m_capacity = newCapacity;
	return true;
}

/// <summary>
/// 매핑을 풀고 버퍼를 놓는다.
/// </summary>
void Renderer::ReleaseBuffer()
{
	if (m_objectCB && m_objectCBMapped)
		m_objectCB->Unmap(0, nullptr);
	m_objectCBMapped = nullptr;
	m_objectCB.Reset();
	m_capacity = 0;
}
