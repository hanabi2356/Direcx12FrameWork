#pragma once
#include<cstdint>
#include<vector>
#include<DirectXMath.h>

/// <summary>
/// 정점 하나의 형식. 셰이더 입력 레이아웃(POSITION, NORMAL)과 순서가 같아야 한다.
/// </summary>
struct Vertex
{
	DirectX::XMFLOAT3 position;
	DirectX::XMFLOAT3 normal;
};

/// <summary>
/// 그래픽스 API와 무관한 CPU 측 메시 데이터 (정점 + 인덱스)
/// 삼각형은 바깥에서 봤을 때 시계 방향(CW)이 앞면이다.
/// </summary>
struct MeshData
{
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
};
