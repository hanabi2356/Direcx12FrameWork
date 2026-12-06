#include "Renderer.h"
#include "EngineGraphicsCore.h"
#include "Mesh.h"
#include <cstring>

namespace
{
	const size_t InitialCapacity = 256;
}

/// <summary>
/// 월드 행렬은 셰이더(열 우선)에 맞게 전치해서 저장해 둔다. nullptr 메시는 무시한다.
/// </summary>
void Renderer::Submit(const Mesh* mesh, FXMMATRIX world, const XMFLOAT4& color)
{
	if (mesh == nullptr) return;

	DrawItem item;
	item.mesh = mesh;
	XMStoreFloat4x4(&item.world, XMMatrixTranspose(world));
	item.color = color;
	m_drawItems.push_back(item);
}

/// <summary>
/// 오브젝트 상수버퍼를 InitialCapacity 개 크기로 만든다.
/// </summary>
bool Renderer::OnInitialize(const EngineContext& context)
{
	return EnsureCapacity(InitialCapacity);
}

/// <summary>
/// 기본 파이프라인을 바인딩하고, 항목마다 상수버퍼 칸(256바이트 정렬)에 값을 쓴 뒤 b1에 연결해 그린다.
/// BeginFrame에서 이전 프레임 GPU 작업이 끝날 때까지 기다리므로 상수버퍼 하나를 매 프레임 덮어써도 안전하다.
/// </summary>
void Renderer::OnRender(ID3D12GraphicsCommandList* cmdList)
{
	if (m_drawItems.empty()) return;
	if (EnsureCapacity(m_drawItems.size()) == false)
	{
		m_drawItems.clear();
		return;
	}

	EngineGraphicsCore::GetInstance()->BindDefaultPipeline();
	cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	const D3D12_GPU_VIRTUAL_ADDRESS baseAddress = m_objectCB->GetGPUVirtualAddress();
	for (size_t i = 0; i < m_drawItems.size(); ++i)
	{
		const DrawItem& item = m_drawItems[i];

		ObjectConstant constant;
		constant.world = item.world;
		constant.color = item.color;
		memcpy(m_objectCBMapped + i * ObjectCBStride, &constant, sizeof(ObjectConstant));

		cmdList->SetGraphicsRootConstantBufferView(EngineGraphicsCore::RootParam_ObjectCB, baseAddress + i * ObjectCBStride);
		item.mesh->Draw(cmdList);
	}

	m_drawItems.clear();
}

/// <summary>
/// 상수버퍼 매핑을 풀고 해제한다.
/// </summary>
void Renderer::OnShutdown()
{
	ReleaseBuffer();
	m_drawItems.clear();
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
