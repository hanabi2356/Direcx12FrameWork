#include "Geometry.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

using namespace DirectX;

/// <summary>
/// 모든 정점 위치의 축별 최소 / 최대를 구한다.
/// </summary>
AABB Geometry::ComputeBounds(const std::vector<Vertex>& vertices)
{
	AABB box;
	if (vertices.empty()) return box;

	XMVECTOR mn = XMLoadFloat3(&vertices[0].position);
	XMVECTOR mx = mn;
	for (const Vertex& v : vertices)
	{
		XMVECTOR p = XMLoadFloat3(&v.position);
		mn = XMVectorMin(mn, p);
		mx = XMVectorMax(mx, p);
	}
	XMStoreFloat3(&box.min, mn);
	XMStoreFloat3(&box.max, mx);
	return box;
}

/// <summary>
/// 축마다 상자의 두 면과 만나는 구간 [t1, t2]를 구해 겹치는 구간을 좁혀 간다.
/// 방향 성분이 0인 축은 시작점이 그 축 범위 안에 있어야 한다. 두께 0인 상자(평면)도 처리된다.
/// </summary>
bool Geometry::IntersectRayAABB(const Ray& ray, const AABB& box, float& outT)
{
	const float origin[3] = { ray.origin.x, ray.origin.y, ray.origin.z };
	const float dir[3] = { ray.direction.x, ray.direction.y, ray.direction.z };
	const float mn[3] = { box.min.x, box.min.y, box.min.z };
	const float mx[3] = { box.max.x, box.max.y, box.max.z };

	float tMin = 0.0f;
	float tMax = FLT_MAX;
	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(dir[axis]) < 1e-12f)
		{
			if (origin[axis] < mn[axis] || origin[axis] > mx[axis]) return false;
			continue;
		}

		const float inv = 1.0f / dir[axis];
		float t1 = (mn[axis] - origin[axis]) * inv;
		float t2 = (mx[axis] - origin[axis]) * inv;
		if (t1 > t2) std::swap(t1, t2);

		tMin = (std::max)(tMin, t1);
		tMax = (std::min)(tMax, t2);
		if (tMin > tMax) return false;
	}
	outT = tMin;
	return true;
}

/// <summary>
/// 무게중심 좌표 (u, v)가 삼각형 안이고 t >= 0 이면 교차로 본다.
/// </summary>
bool Geometry::IntersectRayTriangle(const Ray& ray, const XMFLOAT3& a, const XMFLOAT3& b, const XMFLOAT3& c, float& outT)
{
	XMVECTOR o = XMLoadFloat3(&ray.origin);
	XMVECTOR d = XMLoadFloat3(&ray.direction);
	XMVECTOR v0 = XMLoadFloat3(&a);
	XMVECTOR e1 = XMVectorSubtract(XMLoadFloat3(&b), v0);
	XMVECTOR e2 = XMVectorSubtract(XMLoadFloat3(&c), v0);

	XMVECTOR p = XMVector3Cross(d, e2);
	const float det = XMVectorGetX(XMVector3Dot(e1, p));
	if (fabsf(det) < 1e-12f) return false; // 평행

	const float invDet = 1.0f / det;
	XMVECTOR s = XMVectorSubtract(o, v0);
	const float u = XMVectorGetX(XMVector3Dot(s, p)) * invDet;
	if (u < 0.0f || u > 1.0f) return false;

	XMVECTOR q = XMVector3Cross(s, e1);
	const float v = XMVectorGetX(XMVector3Dot(d, q)) * invDet;
	if (v < 0.0f || u + v > 1.0f) return false;

	const float t = XMVectorGetX(XMVector3Dot(e2, q)) * invDet;
	if (t < 0.0f) return false;

	outT = t;
	return true;
}

/// <summary>
/// 시작점은 위치로(이동 포함), 방향은 벡터로(이동 제외) 변환한다.
/// </summary>
Ray Geometry::TransformRay(const Ray& ray, FXMMATRIX matrix)
{
	Ray result;
	XMStoreFloat3(&result.origin, XMVector3TransformCoord(XMLoadFloat3(&ray.origin), matrix));
	XMStoreFloat3(&result.direction, XMVector3TransformNormal(XMLoadFloat3(&ray.direction), matrix));
	return result;
}
