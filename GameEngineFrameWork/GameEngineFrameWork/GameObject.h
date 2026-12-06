#pragma once
#include<cstdint>
#include<memory>
#include<string>
#include<type_traits>
#include<typeindex>
#include<unordered_map>
#include<vector>
#include"Component.h"
#include"Transform.h"

class Camera;
class Scene;

/// <summary>
/// 컴포넌트를 담는 컨테이너 (Unity의 GameObject)
/// Transform은 생성 시 자동으로 만들어지며 별도 멤버로 보관한다.
/// 생성과 파괴는 Scene을 통해서만 한다.
/// </summary>
class GameObject
{
public:
	GameObject(Scene* scene, const std::string& name);
	~GameObject();

	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	void Update();
	void Render(Camera* camera);

	/// <summary>
	/// 모든 컴포넌트(대기 중 포함)의 OnDestroy를 호출한다. Scene이 실제 삭제 직전에 부른다.
	/// </summary>
	void NotifyDestroy();

	uint64_t GetId() const { return m_id; }
	const std::string& GetName() const { return m_name; }
	void SetName(const std::string& name) { m_name = name; }
	Scene* GetScene() const { return m_scene; }
	Transform* GetTransform() const { return m_transform.get(); }

	bool IsActiveSelf() const { return m_isActive; }
	bool IsActiveInHierarchy() const;
	void SetActive(bool active) { m_isActive = active; }

	bool IsDestroyed() const { return m_isDestroyed; }

	template<typename T, typename ...Args>
	T* AddComponent(Args&&... args);

	template<typename T>
	T* GetComponent() const;

private:
	friend class Scene;

	/// <summary>
	/// GetComponent의 실제 탐색. 일반 타입은 컴포넌트 목록에서 찾는다.
	/// </summary>
	template<typename T>
	T* FindComponent(T*) const;

	/// <summary>
	/// GetComponent<Transform>() 전용 오버로드: 별도 멤버를 바로 반환한다.
	/// </summary>
	Transform* FindComponent(Transform*) const { return m_transform.get(); }

	void MarkDestroyed() { m_isDestroyed = true; }
	void FlushPendingComponents();

	using ComponentList = std::vector<std::unique_ptr<Component>>;

	uint64_t m_id;
	std::string m_name;
	Scene* m_scene;
	bool m_isActive = true;
	bool m_isDestroyed = false;

	std::unique_ptr<Transform> m_transform;
	std::unordered_map<std::type_index, ComponentList> m_components;
	ComponentList m_pendingComponents; // 다음 Update 직전에 Start 후 m_components로 이동
};

/// <summary>
/// 컴포넌트를 만들어 대기 목록에 넣는다. 순회 중 추가해도 안전하며, 다음 Update 직전에 Start가 호출된다.
/// Transform은 이미 존재하므로 추가할 수 없다.
/// </summary>
template<typename T, typename ...Args>
T* GameObject::AddComponent(Args&&... args)
{
	static_assert(std::is_base_of<Component, T>::value, "T must derive from Component");
	static_assert(!std::is_same<T, Transform>::value, "Transform is created automatically");

	auto comp = std::make_unique<T>(this, std::forward<Args>(args)...);
	T* raw = comp.get();
	m_pendingComponents.push_back(std::move(comp));
	return raw;
}

/// <summary>
/// T 타입(또는 T를 상속한 타입)의 첫 컴포넌트를 반환한다. 대기 중인 컴포넌트도 찾는다.
/// T가 Transform이면 바로 반환한다.
/// </summary>
template<typename T>
T* GameObject::GetComponent() const
{
	return FindComponent(static_cast<T*>(nullptr));
}

/// <summary>
/// 정확한 타입 키로 먼저 찾고, 없으면 상속 관계(dynamic_cast)로 본 목록과 대기 목록을 찾는다.
/// </summary>
template<typename T>
T* GameObject::FindComponent(T*) const
{
	auto it = m_components.find(typeid(T));
	if (it != m_components.end() && !it->second.empty())
		return static_cast<T*>(it->second.front().get());

	for (const auto& pair : m_components)
	{
		for (const auto& comp : pair.second)
		{
			if (T* casted = dynamic_cast<T*>(comp.get())) return casted;
		}
	}
	for (const auto& comp : m_pendingComponents)
	{
		if (T* casted = dynamic_cast<T*>(comp.get())) return casted;
	}
	return nullptr;
}