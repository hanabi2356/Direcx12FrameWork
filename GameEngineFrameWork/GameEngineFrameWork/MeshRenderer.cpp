#include "MeshRenderer.h"
#include <cfloat>
#include <cmath>
#include "GameObject.h"
#include "Renderer.h"
#include "Mesh.h"
#include "Geometry.h"

/// <summary>
/// 메시와 색을 저장한다. 메시는 나중에 SetMesh로 지정해도 된다.
/// </summary>
MeshRenderer::MeshRenderer(GameObject* owner, std::shared_ptr<Mesh> mesh, const DirectX::XMFLOAT4& color)
	:Component(owner), m_mesh(std::move(mesh)), m_color(color)
{
}

/// <summary>
/// Transform의 월드 행렬과 함께 그리기 목록에 추가한다.
/// </summary>
void MeshRenderer::Submit(Renderer& renderer) const
{
	if (m_mesh == nullptr) return;
	renderer.Submit(m_mesh.get(), GetOwner()->GetTransform()->GetWorldMatrix(), m_color);
}

/// <summary>
/// 반직선을 월드 역행렬로 로컬 공간에 옮긴 뒤 AABB로 먼저 거르고, 통과하면 삼각형을 모두 검사한다.
/// 로컬 변환 시 방향을 정규화하지 않으므로 로컬에서 구한 t가 월드 반직선의 t와 같다. (비균등 스케일도 정확)
/// 크기가 0이라 역행렬이 없으면 맞지 않은 것으로 본다.
/// </summary>
bool MeshRenderer::Raycast(const Ray& worldRay, float& outT) const
{
	if (m_mesh == nullptr) return false;

	XMMATRIX world = GetOwner()->GetTransform()->GetWorldMatrix();
	XMVECTOR det;
	XMMATRIX invWorld = XMMatrixInverse(&det, world);
	if (fabsf(XMVectorGetX(det)) < 1e-12f) return false;

	const Ray localRay = Geometry::TransformRay(worldRay, invWorld);

	float boxT = 0.0f;
	if (Geometry::IntersectRayAABB(localRay, m_mesh->GetBounds(), boxT) == false) return false;

	const MeshData& data = m_mesh->GetData();
	bool hit = false;
	float closest = FLT_MAX;
	for (size_t i = 0; i + 2 < data.indices.size(); i += 3)
	{
		float t = 0.0f;
		if (Geometry::IntersectRayTriangle(localRay,
			data.vertices[data.indices[i]].position,
			data.vertices[data.indices[i + 1]].position,
			data.vertices[data.indices[i + 2]].position, t) && t < closest)
		{
			closest = t;
			hit = true;
		}
	}
	if (hit) outT = closest;
	return hit;
}
