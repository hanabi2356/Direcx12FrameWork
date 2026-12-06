#pragma once
#include<memory>
#include"Common.h"
#include"MeshData.h"

/// <summary>
/// GPU에 올라간 메시 (정점 버퍼 + 인덱스 버퍼)
/// 여러 MeshRenderer가 shared_ptr로 같은 Mesh를 공유한다.
/// </summary>
class Mesh
{
public:
	/// <summary>
	/// MeshData를 GPU 버퍼로 만든다. 실패하면 nullptr을 반환한다.
	/// </summary>
	static std::shared_ptr<Mesh> Create(ID3D12Device* device, const MeshData& data);

	/// <summary>
	/// 정점/인덱스 버퍼를 바인딩하고 DrawIndexed를 기록한다.
	/// </summary>
	void Draw(ID3D12GraphicsCommandList* cmdList) const;

	UINT GetIndexCount() const { return m_indexCount; }

private:
	Mesh() = default;

	ComPtr<ID3D12Resource> m_vertexBuffer;
	ComPtr<ID3D12Resource> m_indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW m_vbView = {};
	D3D12_INDEX_BUFFER_VIEW m_ibView = {};
	UINT m_indexCount = 0;
};
