#pragma once
#include<DirectXMath.h>

class Camera;

/// <summary>
/// Unity Scene View 방식으로 Camera를 조작하는 에디터 전용 컨트롤러
///  - 우클릭 드래그      : 둘러보기,  우클릭 + WASD / QE : 비행 이동 (Shift 가속, 휠로 속도 조절)
///  - 휠 클릭 드래그     : 화면 평행 이동(Pan)
///  - Alt + 좌클릭 드래그: 피벗 기준 공전(Orbit)
///  - 휠                 : 앞뒤 이동(Zoom)
/// 드래그는 UI 위에서 시작하면 무시하고, 씬에서 시작한 드래그는 UI 위로 지나가도 유지한다.
/// </summary>
class EditorCamera
{
public:
	explicit EditorCamera(Camera& camera);

	/// <summary>
	/// position에서 target을 바라보도록 설정한다. target까지의 거리가 공전 / 줌의 피벗 거리가 된다.
	/// </summary>
	void LookAt(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& target);

	/// <summary>
	/// 입력을 읽어 위치 / 방향을 갱신하고 Camera에 반영한다. 매 프레임 Camera::Update 전에 호출한다.
	/// </summary>
	void Update(float deltaTime);

	const DirectX::XMFLOAT3& GetPosition() const { return m_position; }
	Camera& GetCamera() const { return m_camera; }
	DirectX::XMVECTOR GetForward() const;
	DirectX::XMVECTOR GetRight() const;
	DirectX::XMVECTOR GetUp() const;

	/// <summary>
	/// 공전 / 줌 기준점 (카메라 앞 pivotDistance 지점). 새 오브젝트를 놓을 위치로도 쓴다.
	/// </summary>
	DirectX::XMFLOAT3 GetPivot() const;

private:
	enum class DragMode { None, Look, Pan, Orbit };

	void UpdateDragMode();
	void Fly(float deltaTime);
	void Look(float dx, float dy);
	void Pan(float dx, float dy);
	void Orbit(float dx, float dy);
	void Zoom(float notches);
	void ApplyToCamera();

	Camera& m_camera;
	DragMode m_dragMode = DragMode::None;

	DirectX::XMFLOAT3 m_position = { 0.0f, 1.0f, -5.0f };
	float m_yaw = 0.0f;            // 라디안, +는 오른쪽
	float m_pitch = 0.0f;          // 라디안, +는 아래쪽
	float m_pivotDistance = 5.0f;  // 공전 / 줌 기준점까지 거리

	float m_moveSpeed = 5.0f;      // 비행 속도 (단위/초)
	float m_lookSensitivity = 0.0035f; // 라디안/픽셀
};
