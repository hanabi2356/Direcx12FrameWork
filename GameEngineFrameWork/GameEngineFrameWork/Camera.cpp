#include "Camera.h"



void Camera::Update()
{
	m_viewMatrix = XMMatrixLookAtLH(m_position, m_lookAt, m_up);

	if (m_projDirty) //Dirty Flag 적용
	{
		RecalculateProjection();
		m_projDirty = false;
	}
}

/// <summary>
/// 픽셀 → NDC로 바꾼 뒤 (View * Projection)의 역행렬로 근평면(z=0) / 원평면(z=1) 점을 월드로 되돌린다.
/// 두 점을 잇는 방향이 반직선 방향이다. (마지막 Update 시점의 행렬 기준)
/// </summary>
Ray Camera::ScreenPointToRay(float screenX, float screenY, float screenWidth, float screenHeight) const
{
	const float vx = m_viewportRect.x * screenWidth;
	const float vy = m_viewportRect.y * screenHeight;
	const float vw = m_viewportRect.z * screenWidth;
	const float vh = m_viewportRect.w * screenHeight;

	const float ndcX = 2.0f * (screenX - vx) / vw - 1.0f;
	const float ndcY = 1.0f - 2.0f * (screenY - vy) / vh;

	XMMATRIX invViewProj = XMMatrixInverse(nullptr, XMMatrixMultiply(m_viewMatrix, m_projectionMatrix));
	XMVECTOR nearPoint = XMVector3TransformCoord(XMVectorSet(ndcX, ndcY, 0.0f, 1.0f), invViewProj);
	XMVECTOR farPoint = XMVector3TransformCoord(XMVectorSet(ndcX, ndcY, 1.0f, 1.0f), invViewProj);

	Ray ray;
	XMStoreFloat3(&ray.origin, nearPoint);
	XMStoreFloat3(&ray.direction, XMVector3Normalize(XMVectorSubtract(farPoint, nearPoint)));
	return ray;
}

void Camera::SetAspectRatio(float aspect)
{
	m_aspect = aspect;
	m_projDirty = true;
}

void Camera::SetFOV(float fov)
{
	m_fovY = fov;
	m_projDirty = true;
}

void Camera::SetNearFar(float nearZ, float farZ)
{
	m_nearZ = nearZ;
	m_farZ = farZ;
	m_projDirty = true;
}

void Camera::RecalculateProjection()
{
	if (m_projectionType == ProjectionType::Perspective)
	{
		float fov = m_fovY * (XM_PI / 180.0f);
		m_projectionMatrix = XMMatrixPerspectiveFovLH(fov, m_aspect, m_nearZ, m_farZ);
	}
	else
	{
		float h = 5.0f;
		float w = h * m_aspect;
		m_projectionMatrix = XMMatrixOrthographicLH(w, h, m_nearZ, m_farZ);
	}
}
