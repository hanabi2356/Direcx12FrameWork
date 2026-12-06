#pragma once
#include<vector>
#include<DirectXMath.h>
#include"MeshData.h"

/// <summary>
/// 시작점과 방향으로 정의되는 반직선. direction은 정규화하지 않아도 되며,
/// 교차 결과 t는 "origin + direction * t" 의 매개변수다.
/// </summary>
struct Ray
{
	DirectX::XMFLOAT3 origin = { 0.0f, 0.0f, 0.0f };
	DirectX::XMFLOAT3 direction = { 0.0f, 0.0f, 1.0f };
};

/// <summary>
/// 축 정렬 경계 상자
/// </summary>
struct AABB
{
	DirectX::XMFLOAT3 min = { 0.0f, 0.0f, 0.0f };
	DirectX::XMFLOAT3 max = { 0.0f, 0.0f, 0.0f };
};

/// <summary>
/// 픽킹용 교차 판정 함수 모음. 순수 계산만 하며 그래픽스 API에 의존하지 않는다.
/// </summary>
namespace Geometry
{
	/// <summary>
	/// 정점 위치를 모두 감싸는 AABB를 구한다. 정점이 없으면 원점 크기 0 상자
	/// </summary>
	AABB ComputeBounds(const std::vector<Vertex>& vertices);

	/// <summary>
	/// 반직선과 AABB 교차 (Slab 방식). 시작점이 상자 안이면 t = 0
	/// </summary>
	bool IntersectRayAABB(const Ray& ray, const AABB& box, float& outT);

	/// <summary>
	/// 반직선과 삼각형 교차 (Moller-Trumbore). 앞/뒷면 모두 판정한다.
	/// </summary>
	bool IntersectRayTriangle(const Ray& ray, const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b,
		const DirectX::XMFLOAT3& c, float& outT);

	/// <summary>
	/// 반직선을 행렬로 변환한다. 방향은 정규화하지 않으므로 t 값이 변환 전후로 같은 점을 가리킨다.
	/// </summary>
	Ray TransformRay(const Ray& ray, DirectX::FXMMATRIX matrix);
}
