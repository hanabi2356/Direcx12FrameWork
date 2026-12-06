#pragma once
#include"Common.h"
#include"Geometry.h"
using namespace DirectX;
class Camera
{
public:
	enum class ProjectionType {Perspective, Orthographics};
	enum class ClearFlags {SolidColor, DepthOnly, DontColor};

	Camera() = default;
	~Camera() = default;

	void Update();

	/// <summary>
	/// 화면 좌표(픽셀)를 지나는 월드 공간 반직선을 만든다. 시작점은 근평면, 방향은 정규화된 값이다.
	/// screenWidth / screenHeight는 렌더 타겟 전체 크기이며, 카메라 뷰포트 영역(viewportRect)을 반영한다.
	/// </summary>
	Ray ScreenPointToRay(float screenX, float screenY, float screenWidth, float screenHeight) const;

	const XMMATRIX& GetViewMatrix() const { return m_viewMatrix; }
	const XMMATRIX& GetProjectionMatrix() const { return m_projectionMatrix; }
	ClearFlags GetClearFlags() const { return m_clearFlags; }
	XMFLOAT4 GetBackgroundColor() const { return m_backgroundColor; }
	XMFLOAT4 GetViewportRect() const { return m_viewportRect; }

	void SetPosition(XMVECTOR pos) { m_position = pos; }
	void SetLookAt(XMVECTOR target) { m_lookAt = target; }
	void SetUp(XMVECTOR up) { m_up = up; }

	void SetAspectRatio(float aspect);
	void SetFOV(float fov);
	void SetNearFar(float nearZ, float farZ);
	void SetClearFlags(ClearFlags clearFlags) { m_clearFlags = clearFlags; }
	void SetBackgroundColor(const XMFLOAT4& color) { m_backgroundColor = color; }
	void SetViewRect(XMFLOAT4& rect) { m_viewportRect = rect; }


private:
	void RecalculateProjection();

	XMMATRIX m_viewMatrix = XMMatrixIdentity();
	XMMATRIX m_projectionMatrix = XMMatrixIdentity();
	bool m_projDirty = true;

	XMVECTOR m_position = XMVectorSet(0.0f, 0.0f, -5.0f, 1.0f);
	XMVECTOR m_lookAt = XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);
	XMVECTOR m_up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

	ProjectionType m_projectionType = ProjectionType::Perspective;
	float m_fovY = 60.0f;
	float m_aspect = 16.0f / 9.0f;
	float m_nearZ = 0.1f;
	float m_farZ = 1000.0f;

	ClearFlags m_clearFlags = ClearFlags::SolidColor;
	XMFLOAT4 m_backgroundColor = { 0.0f, 0.2f, 0.4f, 1.0f };
	XMFLOAT4 m_viewportRect = { 0.0f, 0.0f, 1.0f, 1.0f };

};

