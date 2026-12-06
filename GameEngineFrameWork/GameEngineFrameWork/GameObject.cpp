#include "GameObject.h"

namespace
{
	/// <summary>
	/// 프로그램 실행 동안 겹치지 않는 GameObject id를 발급한다. (0은 "없음"으로 남겨둔다)
	/// </summary>
	uint64_t GenerateObjectId()
	{
		static uint64_t nextId = 1;
		return nextId++;
	}
}

/// <summary>
/// id를 발급하고 Transform을 자동으로 만든다.
/// </summary>
GameObject::GameObject(Scene* scene, const std::string& name)
	:m_id(GenerateObjectId()), m_name(name), m_scene(scene)
{
	m_transform = std::make_unique<Transform>(this);
}

/// <summary>
/// 컴포넌트를 먼저 정리한 뒤 Transform을 정리한다. (컴포넌트가 소멸 중 Transform에 접근할 수 있도록)
/// </summary>
GameObject::~GameObject()
{
	m_pendingComponents.clear();
	m_components.clear();
	m_transform.reset();
}

/// <summary>
/// 자신과 모든 조상이 활성 상태인지 확인한다.
/// </summary>
bool GameObject::IsActiveInHierarchy() const
{
	if (m_isActive == false) return false;
	for (Transform* t = m_transform->GetParent(); t != nullptr; t = t->GetParent())
	{
		if (t->GetOwner()->IsActiveSelf() == false) return false;
	}
	return true;
}

/// <summary>
/// 대기 컴포넌트를 반영한 뒤 모든 컴포넌트를 Update 한다.
/// 계층상 비활성이거나 파괴 예정이면 아무것도 하지 않는다.
/// </summary>
void GameObject::Update()
{
	if (m_isDestroyed || IsActiveInHierarchy() == false) return;

	FlushPendingComponents();

	for (auto& pair : m_components)
	{
		for (auto& comp : pair.second)
			comp->Update();
	}
}

/// <summary>
/// 모든 컴포넌트의 Render를 호출한다. 계층상 비활성이거나 파괴 예정이면 건너뛴다.
/// </summary>
void GameObject::Render(Camera* camera)
{
	if (m_isDestroyed || IsActiveInHierarchy() == false) return;

	for (auto& pair : m_components)
	{
		for (auto& comp : pair.second)
			comp->Render(camera);
	}
}

/// <summary>
/// 대기 중인 컴포넌트를 포함해 모든 컴포넌트와 Transform의 OnDestroy를 호출한다.
/// </summary>
void GameObject::NotifyDestroy()
{
	for (auto& pair : m_components)
	{
		for (auto& comp : pair.second)
			comp->OnDestroy();
	}
	for (auto& comp : m_pendingComponents)
		comp->OnDestroy();
	m_transform->OnDestroy();
}

/// <summary>
/// 대기 목록을 비우면서 각 컴포넌트를 타입별 목록으로 옮기고 Start를 호출한다.
/// Start 안에서 다시 AddComponent 해도 안전하도록 목록을 먼저 꺼내서 처리한다.
/// </summary>
void GameObject::FlushPendingComponents()
{
	while (m_pendingComponents.empty() == false)
	{
		ComponentList added;
		added.swap(m_pendingComponents);

		for (auto& comp : added)
		{
			Component* raw = comp.get();
			m_components[typeid(*raw)].push_back(std::move(comp));
			raw->Start();
		}
	}
}
