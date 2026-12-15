#pragma once
#include"Common.h"
#include"Geometry.h"
using namespace DirectX;
class RenderTexture;

class Camera
{
public:
	enum class ProjectionType {Perspective, Orthographics};
	enum class ClearFlags {SolidColor, DepthOnly, DontColor};

	/// <summary>
	/// Game: 게임 화면용 카메라, SceneView: 에디터 Scene 창용 카메라(기즈모는 SceneView에만 그린다)
	/// </summary>
	enum class CameraType {Game, SceneView};
	/// <summary>
	/// 기본값(원점을 바라보는 원근 카메라, 화면 전체 뷰포트)으로 생성한다
	/// </summary>
	Camera() = default;

	/// <summary>
	/// 소유한 리소스가 없으므로 기본 소멸자 사용
	/// </summary>
	~Camera() = default;

	/// <summary>
	/// 위치 / 주시점 / up으로 view 행렬을 매 프레임 갱신하고, 투영 설정이 바뀐 경우에만 Projection을 다시 계산
	/// </summary>
	void Update();

	/// <summary>
	/// 화면 좌표(픽셀)를 지나는 월드 공간 반직선을 만든다. 시작점은 근평면, 방향은 정규화된 값이다.
	/// screenWidth / screenHeight는 렌더 타겟 전체 크기이며, 카메라 뷰포트 영역(viewportRect)을 반영한다.
	/// </summary>
	Ray ScreenPointToRay(float screenX, float screenY, float screenWidth, float screenHeight) const;

	/// <summary>
	/// view 행렬 반환
	/// </summary>
	const XMMATRIX& GetViewMatrix() const { return m_viewMatrix; }

	/// <summary>
	/// projection 행렬 반환
	/// </summary>
	const XMMATRIX& GetProjectionMatrix() const { return m_projectionMatrix; }

	/// <summary>
	/// 세로 시야각(도) 반환 
	/// </summary>
	float GetFOV() const { return m_fovY; }

	/// <summary>
	/// 가로 / 세로 비율 반환. CameraComponent가 타겟 텍스처 비율과 비교할 때 사용
	/// </summary>
	float GetAspectRatio() const { return m_aspect; }

	/// <summary>
	/// 근평면 거리 반환 
	/// </summary>
	float GetNearZ() const { return m_nearZ; }

	/// <summary>
	/// 원평면 거리 반환
	/// </summary>
	float GetFarZ() const { return m_farZ; }

	/// <summary>
	/// 이 카메라 영역을 그리기 전에 무엇을 지울지(색 + 깊이 / 깊이만 / 안 지움)을 반환
	/// </summary>
	ClearFlags GetClearFlags() const { return m_clearFlags; }

	/// <summary>
	/// SolidColor일 때 영역을 채울 배경색을 반환
	/// </summary>
	XMFLOAT4 GetBackgroundColor() const { return m_backgroundColor; }

	/// <summary>
	/// 렌더 타겟 대비 뷰포트 영역(x, y, width, height, 0~1 비율)을 반환
	/// </summary>
	XMFLOAT4 GetViewportRect() const { return m_viewportRect; }

	/// <summary>
	/// 그릴 대상 텍스처. nullptr이면 백버퍼에 그린다. (Unity의 Camera.targetTexture)
	/// </summary>
	RenderTexture* GetTargetTexture()const { return m_targetTexture; }

	/// <summary>
	/// 이 카메라가 게임용인지 에디터 Scene 창용인지 반환
	/// </summary>
	CameraType GetCameraType() const { return m_cameraType; }

	/// <summary>
	/// 카메라의 위치 설정(view 행렬에 반영)
	/// </summary>
	void SetPosition(XMVECTOR pos) { m_position = pos; }

	/// <summary>
	/// 바라볼 월드 지점을 설정(view 행렬에 반영)
	/// </summary>
	void SetLookAt(XMVECTOR target) { m_lookAt = target; }

	/// <summary>
	/// 카메라의 Up 방향을 설정(view 행렬에 반영)
	/// </summary> 
	void SetUp(XMVECTOR up) { m_up = up; }

	void SetAspectRatio(float aspect);
	void SetFOV(float fov);
	void SetNearFar(float nearZ, float farZ);

	/// <summary>
	/// 영역을 그리기 전 Clear 방식을 결정
	/// </summary>
	void SetClearFlags(ClearFlags clearFlags) { m_clearFlags = clearFlags; }

	/// <summary>
	/// SolidColor일 때 사용할 배경색을 설정
	/// </summary>
	void SetBackgroundColor(const XMFLOAT4& color) { m_backgroundColor = color; }

	/// <summary>
	/// 뷰포트 영역(x, y, width, height, 0~1 비율)을 설정한다. 임시값도 넘길 수 있도록 const 참조를 받는다
	/// 영역 비율이 바뀌면 SetAspectRatio도 함께 맞춰야 화면이 찌그러지지 않는다
	/// </summary>
	void SetViewRect(const XMFLOAT4& rect) { m_viewportRect = rect; }

	/// <summary>
	/// 그릴 대상 텍스처를 설정한다. 텍스처는 카메라보다 오래 살아 있어야 한다
	/// </summary>
	void SetTargetTexture(RenderTexture* texture) { m_targetTexture = texture; }

	/// <summary>
	/// 카메라 용도(Game / SceneView)를 설정한다
	/// </summary>
	void SetCameraType(CameraType type) { m_cameraType = type; }



private:
	/// <summary>
	/// 투영 방식(원근 / 직교)에 따라 현재 FOV, 비율, 근 / 원평면으로 Projection 행렬을 만든다
	/// </summary>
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

	RenderTexture* m_targetTexture = nullptr;
	CameraType m_cameraType = CameraType::Game;
};

