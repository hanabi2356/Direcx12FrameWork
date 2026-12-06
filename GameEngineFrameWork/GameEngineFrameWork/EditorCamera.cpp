#include "EditorCamera.h"
#include "Camera.h"
#include "InputManager.h"
#include <algorithm>
#include <cmath>

namespace
{
	const float MaxPitch = XMConvertToRadians(89.0f);
	const float MinPivotDistance = 0.5f;
	const float MinMoveSpeed = 0.5f;
	const float MaxMoveSpeed = 100.0f;
	const float WheelNotch = 120.0f;
}

/// <summary>
/// 조작할 Camera를 연결하고 현재 기본값을 Camera에 반영한다.
/// </summary>
EditorCamera::EditorCamera(Camera& camera)
	:m_camera(camera)
{
	ApplyToCamera();
}

/// <summary>
/// 바라볼 방향에서 yaw / pitch를 역산하고, target까지 거리를 피벗 거리로 저장한다.
/// </summary>
void EditorCamera::LookAt(const XMFLOAT3& position, const XMFLOAT3& target)
{
	m_position = position;

	XMVECTOR toTarget = XMVectorSubtract(XMLoadFloat3(&target), XMLoadFloat3(&position));
	float distance = XMVectorGetX(XMVector3Length(toTarget));
	if (distance > 1e-4f)
	{
		XMFLOAT3 dir;
		XMStoreFloat3(&dir, XMVectorScale(toTarget, 1.0f / distance));
		m_yaw = atan2f(dir.x, dir.z);
		m_pitch = (std::max)(-MaxPitch, (std::min)(MaxPitch, -asinf(dir.y)));
		m_pivotDistance = (std::max)(distance, MinPivotDistance);
	}
	ApplyToCamera();
}

/// <summary>
/// 드래그 모드를 정하고, 모드에 맞는 조작을 적용한 뒤 Camera에 반영한다.
/// 휠은 둘러보기 중이면 비행 속도 조절, 아니면 줌으로 쓴다. (UI 위에서는 무시)
/// </summary>
void EditorCamera::Update(float deltaTime)
{
	InputManager* input = InputManager::GetInstance();
	UpdateDragMode();

	const float dx = static_cast<float>(input->GetMouseDeltaX());
	const float dy = static_cast<float>(input->GetMouseDeltaY());
	const float notches = input->GetMouseWheelDelta() / WheelNotch;

	switch (m_dragMode)
	{
	case DragMode::Look:
		Look(dx, dy);
		Fly(deltaTime);
		if (notches != 0.0f)
			m_moveSpeed = (std::max)(MinMoveSpeed, (std::min)(MaxMoveSpeed, m_moveSpeed * powf(1.2f, notches)));
		break;
	case DragMode::Pan:
		Pan(dx, dy);
		break;
	case DragMode::Orbit:
		Orbit(dx, dy);
		break;
	default:
		if (notches != 0.0f && input->IsMouseOverUI() == false)
			Zoom(notches);
		break;
	}

	ApplyToCamera();
}

/// <summary>
/// 카메라가 바라보는 방향 (yaw / pitch로 계산, LH 좌표계)
/// </summary>
XMVECTOR EditorCamera::GetForward() const
{
	const float cp = cosf(m_pitch);
	return XMVectorSet(cp * sinf(m_yaw), -sinf(m_pitch), cp * cosf(m_yaw), 0.0f);
}

/// <summary>
/// 수평 오른쪽 방향 (기울지 않는다)
/// </summary>
XMVECTOR EditorCamera::GetRight() const
{
	return XMVectorSet(cosf(m_yaw), 0.0f, -sinf(m_yaw), 0.0f);
}

/// <summary>
/// 카메라 기준 위쪽 방향 = forward x right
/// </summary>
XMVECTOR EditorCamera::GetUp() const
{
	return XMVector3Cross(GetForward(), GetRight());
}

/// <summary>
/// 위치 + 전방 * 피벗 거리
/// </summary>
XMFLOAT3 EditorCamera::GetPivot() const
{
	XMFLOAT3 pivot;
	XMStoreFloat3(&pivot, XMVectorAdd(XMLoadFloat3(&m_position), XMVectorScale(GetForward(), m_pivotDistance)));
	return pivot;
}

/// <summary>
/// 드래그가 없을 때 버튼이 새로 눌리면(UI 밖에서만) 모드를 시작하고, 해당 버튼을 떼면 끝낸다.
/// </summary>
void EditorCamera::UpdateDragMode()
{
	InputManager* input = InputManager::GetInstance();

	switch (m_dragMode)
	{
	case DragMode::Look:
		if (input->IsKeyPressed(VK_RBUTTON) == false) m_dragMode = DragMode::None;
		break;
	case DragMode::Pan:
		if (input->IsKeyPressed(VK_MBUTTON) == false) m_dragMode = DragMode::None;
		break;
	case DragMode::Orbit:
		if (input->IsKeyPressed(VK_LBUTTON) == false || input->IsKeyPressed(VK_MENU) == false)
			m_dragMode = DragMode::None;
		break;
	default:
		break;
	}

	if (m_dragMode != DragMode::None || input->IsMouseOverUI()) return;

	if (input->IsKeyDown(VK_RBUTTON))
		m_dragMode = DragMode::Look;
	else if (input->IsKeyDown(VK_MBUTTON))
		m_dragMode = DragMode::Pan;
	else if (input->IsKeyDown(VK_LBUTTON) && input->IsKeyPressed(VK_MENU))
		m_dragMode = DragMode::Orbit;
}

/// <summary>
/// WASD(전후좌우), E/Q(월드 위/아래)로 이동한다. Shift를 누르면 3배 빠르다.
/// </summary>
void EditorCamera::Fly(float deltaTime)
{
	InputManager* input = InputManager::GetInstance();

	XMVECTOR move = XMVectorZero();
	if (input->IsKeyPressed('W')) move = XMVectorAdd(move, GetForward());
	if (input->IsKeyPressed('S')) move = XMVectorSubtract(move, GetForward());
	if (input->IsKeyPressed('D')) move = XMVectorAdd(move, GetRight());
	if (input->IsKeyPressed('A')) move = XMVectorSubtract(move, GetRight());
	if (input->IsKeyPressed('E')) move = XMVectorAdd(move, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
	if (input->IsKeyPressed('Q')) move = XMVectorSubtract(move, XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));

	if (XMVector3Equal(move, XMVectorZero())) return;

	float speed = m_moveSpeed * (input->IsKeyPressed(VK_SHIFT) ? 3.0f : 1.0f);
	move = XMVectorScale(XMVector3Normalize(move), speed * deltaTime);
	XMStoreFloat3(&m_position, XMVectorAdd(XMLoadFloat3(&m_position), move));
}

/// <summary>
/// 제자리에서 방향만 돌린다. 마우스 오른쪽 → 오른쪽으로, 아래 → 아래로
/// </summary>
void EditorCamera::Look(float dx, float dy)
{
	m_yaw += dx * m_lookSensitivity;
	m_pitch = (std::max)(-MaxPitch, (std::min)(MaxPitch, m_pitch + dy * m_lookSensitivity));
}

/// <summary>
/// 화면 평면을 따라 마우스와 같은 방향으로 장면이 움직이도록 카메라를 반대로 옮긴다.
/// 피벗이 멀수록 크게 움직여 체감 속도를 일정하게 맞춘다.
/// </summary>
void EditorCamera::Pan(float dx, float dy)
{
	const float scale = m_pivotDistance * 0.0015f;
	XMVECTOR offset = XMVectorAdd(XMVectorScale(GetRight(), -dx * scale), XMVectorScale(GetUp(), dy * scale));
	XMStoreFloat3(&m_position, XMVectorAdd(XMLoadFloat3(&m_position), offset));
}

/// <summary>
/// 현재 피벗(앞쪽 pivotDistance 지점)을 중심으로 회전한 뒤, 같은 피벗을 바라보도록 위치를 다시 잡는다.
/// </summary>
void EditorCamera::Orbit(float dx, float dy)
{
	XMVECTOR pivot = XMVectorAdd(XMLoadFloat3(&m_position), XMVectorScale(GetForward(), m_pivotDistance));
	Look(dx, dy);
	XMStoreFloat3(&m_position, XMVectorSubtract(pivot, XMVectorScale(GetForward(), m_pivotDistance)));
}

/// <summary>
/// 바라보는 방향으로 이동한다. 피벗에 가까울수록 조금씩 움직이고, 피벗을 지나치지 않게 거리를 줄인다.
/// </summary>
void EditorCamera::Zoom(float notches)
{
	float step = (std::max)(m_pivotDistance * 0.15f, 0.1f) * notches;
	XMStoreFloat3(&m_position, XMVectorAdd(XMLoadFloat3(&m_position), XMVectorScale(GetForward(), step)));
	m_pivotDistance = (std::max)(m_pivotDistance - step, MinPivotDistance);
}

/// <summary>
/// 위치와 (위치 + 전방)을 Camera의 Position / LookAt으로 넘긴다.
/// </summary>
void EditorCamera::ApplyToCamera()
{
	XMVECTOR position = XMLoadFloat3(&m_position);
	m_camera.SetPosition(XMVectorSetW(position, 1.0f));
	m_camera.SetLookAt(XMVectorSetW(XMVectorAdd(position, GetForward()), 1.0f));
}
