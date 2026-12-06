#include "Primitives.h"
#include <algorithm>

using namespace DirectX;

namespace
{
	/// <summary>
	/// normal 방향을 향하는 사각형 하나를 추가한다.
	/// up은 면을 바깥에서 볼 때의 위쪽이며, 오른쪽은 cross(up, -normal)로 구한다(LH 좌표계).
	/// 바깥에서 볼 때 시계 방향(CW)이 되도록 인덱스를 넣는다.
	/// </summary>
	void AddQuad(MeshData& mesh, FXMVECTOR center, FXMVECTOR normal, FXMVECTOR up, float halfWidth, float halfHeight)
	{
		XMVECTOR right = XMVector3Normalize(XMVector3Cross(up, XMVectorNegate(normal)));
		XMVECTOR r = XMVectorScale(right, halfWidth);
		XMVECTOR u = XMVectorScale(up, halfHeight);

		const XMVECTOR corners[4] =
		{
			XMVectorSubtract(XMVectorSubtract(center, r), u), // 왼쪽 아래
			XMVectorAdd(XMVectorSubtract(center, r), u),      // 왼쪽 위
			XMVectorAdd(XMVectorAdd(center, r), u),           // 오른쪽 위
			XMVectorSubtract(XMVectorAdd(center, r), u),      // 오른쪽 아래
		};

		const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
		for (const XMVECTOR& corner : corners)
		{
			Vertex v;
			XMStoreFloat3(&v.position, corner);
			XMStoreFloat3(&v.normal, normal);
			mesh.vertices.push_back(v);
		}

		const uint32_t quad[6] = { 0, 1, 2, 0, 2, 3 };
		for (uint32_t i : quad)
			mesh.indices.push_back(base + i);
	}
}

/// <summary>
/// 6개 면을 각각 AddQuad로 만든다. 위/아래 면은 위쪽 기준을 Z축으로 잡는다.
/// </summary>
MeshData Primitives::CreateCube(float size)
{
	const float h = size * 0.5f;
	struct Face { XMFLOAT3 normal; XMFLOAT3 up; };
	const Face faces[6] =
	{
		{ { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } },
		{ { 0.0f, 0.0f,  1.0f }, { 0.0f, 1.0f, 0.0f } },
		{ {-1.0f, 0.0f,  0.0f }, { 0.0f, 1.0f, 0.0f } },
		{ { 1.0f, 0.0f,  0.0f }, { 0.0f, 1.0f, 0.0f } },
		{ { 0.0f, 1.0f,  0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ { 0.0f,-1.0f,  0.0f }, { 0.0f, 0.0f,-1.0f } },
	};

	MeshData mesh;
	mesh.vertices.reserve(24);
	mesh.indices.reserve(36);
	for (const Face& face : faces)
	{
		XMVECTOR n = XMLoadFloat3(&face.normal);
		AddQuad(mesh, XMVectorScale(n, h), n, XMLoadFloat3(&face.up), h, h);
	}
	return mesh;
}

/// <summary>
/// 위(+Y)에서 아래로 stacks개 고리, 고리마다 slices+1개 정점(이음새 중복)을 만든다.
/// 위도 phi, 경도 theta로 위치를 구하고 법선은 중심에서 정점 방향이다.
/// </summary>
MeshData Primitives::CreateSphere(float radius, uint32_t slices, uint32_t stacks)
{
	slices = (std::max)(slices, 3u);
	stacks = (std::max)(stacks, 2u);

	MeshData mesh;
	mesh.vertices.reserve((stacks + 1) * (slices + 1));
	mesh.indices.reserve(stacks * slices * 6);

	for (uint32_t i = 0; i <= stacks; ++i)
	{
		const float phi = XM_PI * static_cast<float>(i) / stacks;
		for (uint32_t j = 0; j <= slices; ++j)
		{
			const float theta = XM_2PI * static_cast<float>(j) / slices;
			XMFLOAT3 n(sinf(phi) * cosf(theta), cosf(phi), sinf(phi) * sinf(theta));

			Vertex v;
			v.normal = n;
			v.position = XMFLOAT3(n.x * radius, n.y * radius, n.z * radius);
			mesh.vertices.push_back(v);
		}
	}

	const uint32_t ring = slices + 1;
	for (uint32_t i = 0; i < stacks; ++i)
	{
		for (uint32_t j = 0; j < slices; ++j)
		{
			const uint32_t a = i * ring + j;   // 위 고리
			const uint32_t b = a + ring;       // 아래 고리
			mesh.indices.insert(mesh.indices.end(), { a, a + 1, b + 1, a, b + 1, b });
		}
	}
	return mesh;
}

/// <summary>
/// 원점에 놓인 +Y 방향 사각형 하나를 만든다.
/// </summary>
MeshData Primitives::CreatePlane(float width, float depth)
{
	MeshData mesh;
	AddQuad(mesh, XMVectorZero(), XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f),
		width * 0.5f, depth * 0.5f);
	return mesh;
}
