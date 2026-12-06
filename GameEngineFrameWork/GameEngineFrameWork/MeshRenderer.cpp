#include "MeshRenderer.h"
#include "GameObject.h"
#include "Renderer.h"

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
