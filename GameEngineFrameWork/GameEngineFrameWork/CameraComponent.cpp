#include "CameraComponent.h"
#include "GameObject.h"
#include "Transform.h"
#include "RenderTexture.h"

/// <summary>
/// 게임용(Game 타입) 카메라로 초기화한다. 기즈모(와이어프레임)는 그리지 않는다
/// </summary>
/// <param name="owner"></param>
CameraComponent::CameraComponent(GameObject* owner)
	:Component(owner)
{
	m_camera.SetCameraType(Camera::CameraType::Game);
}

/// <summary>
/// Transform -> Camera 위치 / 방향, 타겟 텍스처 -> aspect 순으로 맞춘 뒤 view / projection을 갱신
/// GameObject가 계층상 활성화 일 때만 호출되므로, 비활성화 카메라는 마지막 상태로 멈춘다
/// </summary>
void CameraComponent::Update()
{
	SyncTransform();
	SyncAspectToTarget();
	m_camera.Update();
}

/// <summary>
/// 월드 행렬의 3행(이동)을 위치로, 2행(+Z)을 전방으로, 1행(+Y)을 Up으로 사용
/// 스케일이 섞여 있을 수 있으므로 방향은 정규화한다. 주시점 = 위치 + 전방
/// </summary>
void CameraComponent::SyncTransform()
{
	const XMMATRIX world = GetOwner()->GetTransform()->GetWorldMatrix();
	const XMVECTOR position = world.r[3];
	const XMVECTOR forward = XMVector3Normalize(world.r[2]);
	const XMVECTOR up = XMVector3Normalize(world.r[1]);

	m_camera.SetPosition(position);
	m_camera.SetLookAt(XMVectorAdd(position, forward));
	m_camera.SetUp(up);
}

/// <summary>
/// Game 창 크기가 바뀌면 ViewportPanel이 텍스처 크기를 바꾸므로, 여기서 그 비율을 따라간다
/// 같은 값이면 SetAspectRatio를 부리지 않아 Projection을 매 프레임 다시 계산하지 않는다
/// </summary>
void CameraComponent::SyncAspectToTarget()
{
	RenderTexture* target = m_camera.GetTargetTexture();
	if (target == nullptr || target->IsValid() == false)return;

	const float aspect = static_cast<float>(target->GetWidth()) / static_cast<float>(target->GetHeight());
	if (aspect != m_camera.GetAspectRatio())
	{
		m_camera.SetAspectRatio(aspect);
	}
}
