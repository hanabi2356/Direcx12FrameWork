#pragma once
#include<vector>
#include "Component.h"
#include "Common.h"
using namespace DirectX;

/// <summary>
/// 위치 / 회전 / 크기와 부모-자식 계층을 관리하는 컴포넌트 (Unity의 Transform)
/// 모든 GameObject가 정확히 하나를 가지며 제거할 수 없다.
/// 로컬 값만 저장하고, 월드 행렬은 필요할 때 계산해 캐싱한다(Dirty Flag).
/// </summary>
class Transform : public Component
{
public:
	explicit Transform(GameObject* owner);
	~Transform() override;

	// ---- 로컬 (부모 기준) ----
	XMFLOAT3 GetLocalPosition() const { return m_localPosition; }
	XMFLOAT4 GetLocalRotation() const { return m_localRotation; }
	XMFLOAT3 GetLocalScale() const { return m_localScale; }

	/// <summary>
	/// 로컬 회전을 오일러 각(도)으로 반환한다. Inspector 표시용으로,
	/// SetLocalEulerAngles로 넣은 값은 그대로 돌려주어 편집 중 값이 튀지 않는다.
	/// </summary>
	XMFLOAT3 GetLocalEulerAngles() const { return m_localEulerHint; }

	void SetLocalPosition(const XMFLOAT3& position);
	void SetLocalRotation(const XMFLOAT4& quaternion);
	void SetLocalEulerAngles(const XMFLOAT3& degrees);
	void SetLocalScale(const XMFLOAT3& scale);

	// ---- 월드 ----
	XMFLOAT3 GetPosition() const;
	XMFLOAT4 GetRotation() const;
	void SetPosition(const XMFLOAT3& position);
	void SetRotation(const XMFLOAT4& quaternion);

	XMMATRIX GetLocalMatrix() const;
	XMMATRIX GetWorldMatrix() const;

	// ---- 계층 ----
	Transform* GetParent() const { return m_parent; }
	const std::vector<Transform*>& GetChildren() const { return m_children; }
	size_t GetChildCount() const { return m_children.size(); }
	Transform* GetChild(size_t index) const { return m_children[index]; }
	bool IsChildOf(const Transform* parent) const;
	bool SetParent(Transform* parent, bool worldPositionStays = true);

private:
	void SetDirty();
	void SetLocalFromMatrix(FXMMATRIX localMatrix);
	void UpdateEulerHint();

	XMFLOAT3 m_localPosition = { 0.0f, 0.0f, 0.0f };
	XMFLOAT4 m_localRotation = { 0.0f, 0.0f, 0.0f, 1.0f };
	XMFLOAT3 m_localScale = { 1.0f, 1.0f, 1.0f };
	XMFLOAT3 m_localEulerHint = { 0.0f, 0.0f, 0.0f }; // 도 단위 (x=Pitch, y=Yaw, z=Roll)

	Transform* m_parent = nullptr;
	std::vector<Transform*> m_children;

	mutable XMFLOAT4X4 m_worldMatrix = {};
	mutable bool m_isDirty = true;
};
