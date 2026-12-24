#pragma once
#include <cstdint>
#include<DirectXMath.h>

using namespace DirectX;

class EditorContext;
class Transform;

/// <summary>
/// 선택된 오브젝트의 이동 / 회전 / 크기 핸들 (Unity의 W / E / R 도구)
/// 핸들은 오브젝트의 로컬 축 방향을 따르며, 거리에 상관없이 화면에서 같은 크기로 보인다
/// Scene 창 위에 ImGui로 겹쳐 그리므로 메시에 가려지지 않고, 렌더러 / PSO에 의존하지 않는다
/// </summary>
class TransformGizmo
{
public:
	/// <summary>
	/// 핸들 종류 (Move: W, Rotate: E, Scale: R)
	/// </summary>
	enum class Mode {Move, Rotate, Scale};

	void SetMode(Mode mode) { if (m_isDragging == false) m_mode = mode; }

	/// <summary>
	/// 마우스 입력으로 핸들 오버 / 드래그를 처리하고 Transform에 반영한다
	/// 기즈모가 마우스를 쓰는 중이면 true (이때 호출한 쪽은 오브젝트 픽킹을 건너뛰어야 한다)
	/// </summary>
	/// <param name="context">선택 오브젝트, 에디터 카메라, Scene창 상태를 가진 에디터 상태</param>
	/// <returns></returns>
	bool Update(EditorContext& context);

	/// <summary>
	/// Scene 창 위에 핸들을 그린다. 카메라 갱신 뒤, ImGui 렌더링 전에 호출한다
	/// </summary>
	/// <param name="context">선택 오브젝트, 에디터 카메라, Scene창 상태를 가진 에디터 상태</param>
	void Draw(EditorContext& context);


private:

	/// <summary>
	/// 드래그 시작 시점의 값과 현재 마우스 위치로 Transform을 다시 계산하다
	/// </summary>
	/// <param name="context">선택 오브젝트, 에디터 카메라, Scene창 상태를 가진 에디터 상태</param>
	/// <param name="transform">드래그 중인 오브젝트의 Transform</param>
	/// <param name="mouse">현재 마우스 위치 (클라이언트 픽셀 좌표)</param>
	void ApplyDrag(EditorContext& context, Transform& transform, const XMFLOAT2& mouse) const;

	Mode m_mode = Mode::Move;
	int m_activeHandle = -1; //마우스가 올라갔거나 잡고 있는 핸들 (-1: 없음, 0~2ㅣ X/Y/Z, 3: 균등 크기)
	bool m_isDragging = false;

	//드래그 시작 지점의 값
	uint64_t m_targetId = 0; //드래그 중인 오브젝트 id
	XMFLOAT2 m_startMouse = { 0.0f, 0.0f }; //마우스 위치(픽셀)
	XMFLOAT2 m_dragDirection = { 0.0f, 0.0f }; //값이 커지는 화면 방향(단위 벡터)
	XMFLOAT3 m_dragAxis = { 0.0f, 0.0f, 0.0f }; //이동 축(월드, 단위 벡터)
	float m_startAxisDistance = 0.0f; //잡은 지점의 축 위 거리
	XMFLOAT3 m_startPosition = { 0.0f, 0.0f, 0.0f }; //월드 위치
	XMFLOAT4 m_startRotation = { 0.0f, 0.0f, 0.0f, 1.0f }; //로컬 회전
	XMFLOAT3 m_startScale = { 1.0f, 1.0f, 1.0f }; //로컬 크기

};

