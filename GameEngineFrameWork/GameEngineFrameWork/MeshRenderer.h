#pragma once
#include<memory>
#include<DirectXMath.h>
#include"Component.h"

class Mesh;
class Renderer;
struct Ray;

/// <summary>
/// GameObject를 메시로 그리게 하는 컴포넌트 (Unity의 MeshFilter + MeshRenderer)
/// 그리기 자체는 하지 않고, 매 프레임 Renderer에 그릴 내용을 제출만 한다.
/// </summary>
class MeshRenderer : public Component
{
public:
	MeshRenderer(GameObject* owner, std::shared_ptr<Mesh> mesh = nullptr,
		const DirectX::XMFLOAT4& color = { 1.0f, 1.0f, 1.0f, 1.0f });

	const std::shared_ptr<Mesh>& GetMesh() const { return m_mesh; }
	void SetMesh(std::shared_ptr<Mesh> mesh) { m_mesh = std::move(mesh); }

	const DirectX::XMFLOAT4& GetColor() const { return m_color; }
	void SetColor(const DirectX::XMFLOAT4& color) { m_color = color; }

	/// <summary>
	/// 메시가 있으면 소유 GameObject의 월드 행렬과 색으로 Renderer에 제출한다.
	/// </summary>
	void Submit(Renderer& renderer) const;

	/// <summary>
	/// 월드 공간 반직선이 메시와 만나는지 검사한다. 만나면 가장 가까운 교차점의 t를 outT에 넣는다.
	/// (ray.direction이 정규화돼 있으면 t는 월드 거리)
	/// </summary>
	bool Raycast(const Ray& worldRay, float& outT) const;

private:
	std::shared_ptr<Mesh> m_mesh;
	DirectX::XMFLOAT4 m_color;
};
