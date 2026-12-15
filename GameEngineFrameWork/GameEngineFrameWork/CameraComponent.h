#pragma once
#include "Component.h"
#include "Camera.h"

/// <summary>
/// GameObject를 카메라로 만드는 컴포넌트 (Unity의 Camera 컴포넌트)
/// 투영 / 뷰 계산과 렌더 설정은 내부의 Camera가 맡고, 이 컴포넌트는 매 프레임 소유 GameObject의 Transform(위치, 바라보는 방향)을 Camera에 옮겨 주기만 한다
/// 렌더 경로(Engine / EngineGraphicsCore / Renderer)는 GetCamera()로 얻은 Camera만 안다
/// </summary>
class CameraComponent : public Component
{
public:
	/// <summary>
	/// explicit: 컴파일러가 암시적 형변환이나 복사 초기화를 하지 못하도록 막는 지정자
	/// 게임용(Game 타입) 카메라로 초기화한다
	/// </summary>
	explicit CameraComponent(GameObject* owner);

	/// <summary>
	/// Transform을 Camera에 반영하고, 타겟 텍스처 비율로 aspect를 맞춘 뒤 행렬을 갱신한다.
	/// </summary>
	void Update()override;

	/// <summary>
	/// 렌더링 / 설정용 내부 카메라
	/// </summary>
	Camera& GetCamera() { return m_camera; }

	/// <summary>
	/// 렌더링 / 설정용 내부 카메라 (Readonly)
	/// </summary>
	const Camera& GetCamera() const { return m_camera; }

private:
	/// <summary>
	/// 월드 행렬에서 위치 / 전방(Z+) / 위(Y+)를 꺼내 Camera의 위치 / 주시점 / Up으로 설정한다
	/// </summary>
	void SyncTransform();

	/// <summary>
	/// 타겟 텍스처가 있으면 그 가로 / 세로 비율로 aspect를 맞춘다 (값이 변경된 경우에만)
	/// </summary>
	void SyncAspectToTarget();

	Camera m_camera;

};

