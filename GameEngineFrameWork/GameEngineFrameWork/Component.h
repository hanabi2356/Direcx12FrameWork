#pragma once

class GameObject;
class Camera;

/// <summary>
/// GameObject에 붙는 모든 기능의 베이스 클래스 (Unity의 Component)
/// 필요한 생명주기 함수만 override 한다.
/// </summary>
class Component
{
public:
	explicit Component(GameObject* owner) : m_owner(owner){}
	virtual ~Component() = default;

	/// <summary>
	/// 컴포넌트가 추가된 뒤 첫 Update 직전에 한 번 호출된다.
	/// </summary>
	virtual void Start() {}

	/// <summary>
	/// 매 프레임 호출된다. (GameObject가 계층상 활성일 때만)
	/// </summary>
	virtual void Update() {}

	virtual void Render(Camera* camera){}

	/// <summary>
	/// GameObject가 실제로 파괴되기 직전에 한 번 호출된다.
	/// </summary>
	virtual void OnDestroy() {}

	GameObject* GetOwner()const { return m_owner; }

protected:
	GameObject* m_owner = nullptr;
};
