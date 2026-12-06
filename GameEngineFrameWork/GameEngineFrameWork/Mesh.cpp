#include "Mesh.h"
#include <cstring>

namespace
{
	/// <summary>
	/// Upload 힙에 버퍼를 만들고 data를 복사한다.
	/// 기본 도형처럼 작은 정적 메시용으로, 복사 명령 없이 바로 사용할 수 있다.
	/// </summary>
	bool CreateUploadBuffer(ID3D12Device* device, const void* data, UINT64 size, ComPtr<ID3D12Resource>& outBuffer)
	{
		D3D12_HEAP_PROPERTIES heapProps = {};
		heapProps.Type = D3D12_HEAP_TYPE_UPLOAD;

		D3D12_RESOURCE_DESC desc = {};
		desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.Width = size;
		desc.Height = 1;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.SampleDesc.Count = 1;
		desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&outBuffer))))
			return false;

		void* mapped = nullptr;
		D3D12_RANGE readRange = { 0, 0 };
		if (FAILED(outBuffer->Map(0, &readRange, &mapped))) return false;
		memcpy(mapped, data, static_cast<size_t>(size));
		outBuffer->Unmap(0, nullptr);
		return true;
	}
}

/// <summary>
/// 정점/인덱스 버퍼를 만들고 각 버퍼 뷰를 채운다. 비어 있는 데이터는 거부한다.
/// </summary>
std::shared_ptr<Mesh> Mesh::Create(ID3D12Device* device, const MeshData& data)
{
	if (device == nullptr || data.vertices.empty() || data.indices.empty()) return nullptr;

	std::shared_ptr<Mesh> mesh(new Mesh());

	const UINT vbSize = static_cast<UINT>(data.vertices.size() * sizeof(Vertex));
	const UINT ibSize = static_cast<UINT>(data.indices.size() * sizeof(uint32_t));

	if (CreateUploadBuffer(device, data.vertices.data(), vbSize, mesh->m_vertexBuffer) == false) return nullptr;
	if (CreateUploadBuffer(device, data.indices.data(), ibSize, mesh->m_indexBuffer) == false) return nullptr;

	mesh->m_vbView.BufferLocation = mesh->m_vertexBuffer->GetGPUVirtualAddress();
	mesh->m_vbView.SizeInBytes = vbSize;
	mesh->m_vbView.StrideInBytes = sizeof(Vertex);

	mesh->m_ibView.BufferLocation = mesh->m_indexBuffer->GetGPUVirtualAddress();
	mesh->m_ibView.SizeInBytes = ibSize;
	mesh->m_ibView.Format = DXGI_FORMAT_R32_UINT;

	mesh->m_indexCount = static_cast<UINT>(data.indices.size());
	mesh->m_data = data;
	mesh->m_bounds = Geometry::ComputeBounds(data.vertices);
	return mesh;
}

/// <summary>
/// 버퍼를 Input Assembler에 바인딩하고 인덱스 전체를 그린다.
/// </summary>
void Mesh::Draw(ID3D12GraphicsCommandList* cmdList) const
{
	cmdList->IASetVertexBuffers(0, 1, &m_vbView);
	cmdList->IASetIndexBuffer(&m_ibView);
	cmdList->DrawIndexedInstanced(m_indexCount, 1, 0, 0, 0);
}
