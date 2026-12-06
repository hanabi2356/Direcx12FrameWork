#include "Transform.h"
#include <algorithm>
#include <cmath>

/// <summary>
/// 원점, 회전 없음, 크기 1로 초기화한다.
/// </summary>
Transform::Transform(GameObject* owner)
	:Component(owner)
{
}

/// <summary>
/// 부모 목록에서 자신을 빼고, 자식들의 부모 포인터를 끊는다.
/// 계층 안의 어떤 순서로 파괴되어도 끊어진 포인터가 남지 않는다.
/// </summary>
Transform::~Transform()
{
	if (m_parent)
	{
		auto& siblings = m_parent->m_children;
		siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
	}
	for (Transform* child : m_children)
		child->m_parent = nullptr;
}

/// <summary>
/// 로컬 위치를 바꾸고 자신과 자손의 월드 행렬을 무효화한다.
/// </summary>
void Transform::SetLocalPosition(const XMFLOAT3& position)
{
	m_localPosition = position;
	SetDirty();
}

/// <summary>
/// 로컬 회전(쿼터니언)을 바꾸고 월드 행렬을 무효화한다.
/// </summary>
void Transform::SetLocalRotation(const XMFLOAT4& quaternion)
{
	m_localRotation = quaternion;
	UpdateEulerHint();
	SetDirty();
}

/// <summary>
/// 오일러 각(도 단위, x=Pitch y=Yaw z=Roll)을 쿼터니언으로 바꿔 로컬 회전으로 설정한다.
/// </summary>
void Transform::SetLocalEulerAngles(const XMFLOAT3& degrees)
{
	XMVECTOR q = XMQuaternionRotationRollPitchYaw(
		XMConvertToRadians(degrees.x),
		XMConvertToRadians(degrees.y),
		XMConvertToRadians(degrees.z));
	XMStoreFloat4(&m_localRotation, q);
	m_localEulerHint = degrees;
	SetDirty();
}

/// <summary>
/// 로컬 크기를 바꾸고 월드 행렬을 무효화한다.
/// </summary>
void Transform::SetLocalScale(const XMFLOAT3& scale)
{
	m_localScale = scale;
	SetDirty();
}

/// <summary>
/// 월드 행렬의 이동 성분을 월드 위치로 반환한다.
/// </summary>
XMFLOAT3 Transform::GetPosition() const
{
	XMFLOAT4X4 world;
	XMStoreFloat4x4(&world, GetWorldMatrix());
	return { world._41, world._42, world._43 };
}

/// <summary>
/// 월드 행렬을 분해해 월드 회전(쿼터니언)을 반환한다.
/// </summary>
XMFLOAT4 Transform::GetRotation() const
{
	XMVECTOR scale, rotation, translation;
	XMMatrixDecompose(&scale, &rotation, &translation, GetWorldMatrix());
	XMFLOAT4 result;
	XMStoreFloat4(&result, rotation);
	return result;
}

/// <summary>
/// 월드 위치를 부모 공간으로 변환해 로컬 위치로 설정한다.
/// </summary>
void Transform::SetPosition(const XMFLOAT3& position)
{
	XMVECTOR world = XMLoadFloat3(&position);
	if (m_parent)
	{
		XMMATRIX parentInverse = XMMatrixInverse(nullptr, m_parent->GetWorldMatrix());
		world = XMVector3TransformCoord(world, parentInverse);
	}
	XMStoreFloat3(&m_localPosition, world);
	SetDirty();
}

/// <summary>
/// 월드 회전에 부모 월드 회전의 역을 곱해 로컬 회전으로 설정한다.
/// </summary>
void Transform::SetRotation(const XMFLOAT4& quaternion)
{
	XMVECTOR world = XMLoadFloat4(&quaternion);
	if (m_parent)
	{
		XMFLOAT4 parentRotation = m_parent->GetRotation();
		XMVECTOR parentInverse = XMQuaternionInverse(XMLoadFloat4(&parentRotation));
		world = XMQuaternionMultiply(world, parentInverse);
	}
	XMStoreFloat4(&m_localRotation, XMQuaternionNormalize(world));
	UpdateEulerHint();
	SetDirty();
}

/// <summary>
/// 로컬 S * R * T 행렬을 만든다.
/// </summary>
XMMATRIX Transform::GetLocalMatrix() const
{
	return XMMatrixScaling(m_localScale.x, m_localScale.y, m_localScale.z)
		* XMMatrixRotationQuaternion(XMLoadFloat4(&m_localRotation))
		* XMMatrixTranslation(m_localPosition.x, m_localPosition.y, m_localPosition.z);
}

/// <summary>
/// Dirty일 때만 로컬 행렬 * 부모 월드 행렬로 다시 계산하고, 캐시를 반환한다.
/// </summary>
XMMATRIX Transform::GetWorldMatrix() const
{
	if (m_isDirty)
	{
		XMMATRIX world = GetLocalMatrix();
		if (m_parent)
			world = world * m_parent->GetWorldMatrix();
		XMStoreFloat4x4(&m_worldMatrix, world);
		m_isDirty = false;
	}
	return XMLoadFloat4x4(&m_worldMatrix);
}

/// <summary>
/// 부모 사슬을 거슬러 올라가며 parent가 조상인지 확인한다.
/// </summary>
bool Transform::IsChildOf(const Transform* parent) const
{
	for (const Transform* t = m_parent; t != nullptr; t = t->m_parent)
	{
		if (t == parent) return true;
	}
	return false;
}

/// <summary>
/// 부모를 바꾼다. nullptr이면 루트가 된다.
/// 자기 자신이나 자손을 부모로 지정하면 순환이 생기므로 거부하고 false를 반환한다.
/// worldPositionStays가 true면 월드 변환을 유지하도록 로컬 값을 다시 계산한다.
/// </summary>
bool Transform::SetParent(Transform* parent, bool worldPositionStays)
{
	if (parent == m_parent) return true;
	if (parent == this || (parent && parent->IsChildOf(this))) return false;

	XMMATRIX world = GetWorldMatrix();

	if (m_parent)
	{
		auto& siblings = m_parent->m_children;
		siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
	}
	m_parent = parent;
	if (m_parent)
		m_parent->m_children.push_back(this);

	if (worldPositionStays)
	{
		XMMATRIX local = world;
		if (m_parent)
			local = world * XMMatrixInverse(nullptr, m_parent->GetWorldMatrix());
		SetLocalFromMatrix(local);
	}
	SetDirty();
	return true;
}

/// <summary>
/// 자신과 모든 자손의 월드 행렬 캐시를 무효화한다. 이미 Dirty인 가지는 건너뛴다.
/// </summary>
void Transform::SetDirty()
{
	if (m_isDirty) return;
	m_isDirty = true;
	for (Transform* child : m_children)
		child->SetDirty();
}

/// <summary>
/// 행렬을 위치 / 회전 / 크기로 분해해 로컬 값에 저장한다.
/// </summary>
void Transform::SetLocalFromMatrix(FXMMATRIX localMatrix)
{
	XMVECTOR scale, rotation, translation;
	XMMatrixDecompose(&scale, &rotation, &translation, localMatrix);
	XMStoreFloat3(&m_localScale, scale);
	XMStoreFloat4(&m_localRotation, rotation);
	XMStoreFloat3(&m_localPosition, translation);
	UpdateEulerHint();
}

/// <summary>
/// 현재 로컬 쿼터니언을 오일러 각(도)으로 바꿔 표시용 값에 저장한다.
/// XMQuaternionRotationRollPitchYaw(Roll → Pitch → Yaw 순서)의 역변환이다.
/// Pitch가 ±90도(짐벌락)이면 Roll을 0으로 두고 Yaw에 몰아준다.
/// </summary>
void Transform::UpdateEulerHint()
{
	XMFLOAT4X4 m;
	XMStoreFloat4x4(&m, XMMatrixRotationQuaternion(XMLoadFloat4(&m_localRotation)));

	const float sinPitch = (std::max)(-1.0f, (std::min)(1.0f, -m._32));
	const float pitch = asinf(sinPitch);
	float yaw, roll;
	if (fabsf(sinPitch) < 0.9999f)
	{
		yaw = atan2f(m._31, m._33);
		roll = atan2f(m._12, m._22);
	}
	else
	{
		yaw = atan2f(-m._13, m._11);
		roll = 0.0f;
	}
	m_localEulerHint = XMFLOAT3(XMConvertToDegrees(pitch), XMConvertToDegrees(yaw), XMConvertToDegrees(roll));
}
