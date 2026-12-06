#include "Scene.h"
#include "MeshRenderer.h"
#include "Geometry.h"
#include <algorithm>

/// <summary>
/// 이름만 설정한다.
/// </summary>
Scene::Scene(const std::string& name)
	:m_name(name)
{
}

/// <summary>
/// 남아 있는 모든 오브젝트에 OnDestroy를 알린 뒤 정리한다.
/// </summary>
Scene::~Scene()
{
	FlushCreated();
	for (auto& obj : m_objects)
	{
		if (obj->IsDestroyed() == false)
			obj->NotifyDestroy();
	}
	m_objects.clear();
}

/// <summary>
/// 새 GameObject를 생성 대기 목록에 넣고, parent가 있으면 바로 자식으로 붙인다.
/// 파괴 예정인 parent에는 붙이지 않는다.
/// </summary>
GameObject* Scene::CreateGameObject(const std::string& name, GameObject* parent)
{
	auto obj = std::make_unique<GameObject>(this, name);
	GameObject* raw = obj.get();

	if (parent && parent->GetScene() == this && parent->IsDestroyed() == false)
		raw->GetTransform()->SetParent(parent->GetTransform(), false);

	m_createdObjects.push_back(std::move(obj));
	return raw;
}

/// <summary>
/// 이 씬의 오브젝트이고 아직 파괴 예정이 아니면, 자신과 자손을 모두 파괴 예약한다.
/// </summary>
void Scene::Destroy(GameObject* gameObject)
{
	if (gameObject == nullptr || gameObject->GetScene() != this || gameObject->IsDestroyed())
		return;

	MarkDestroyedRecursive(gameObject);
	m_hasDestroyed = true;
}

/// <summary>
/// 생성 대기 반영 → Update → 파괴 처리 순서로 진행한다.
/// Update 중에 만든 오브젝트는 다음 프레임부터 Update 된다.
/// </summary>
void Scene::Update()
{
	FlushCreated();

	// Update 중 생성은 m_createdObjects로만 들어가므로 m_objects 순회는 안전하다.
	for (auto& obj : m_objects)
		obj->Update();

	FlushDestroyed();
}

/// <summary>
/// 파괴 예정이 아니고 계층상 활성인 오브젝트 중 MeshRenderer가 있는 것만 Renderer에 제출한다.
/// </summary>
void Scene::Render(Renderer& renderer)
{
	for (auto& obj : m_objects)
	{
		if (obj->IsDestroyed() || obj->IsActiveInHierarchy() == false) continue;

		if (MeshRenderer* meshRenderer = obj->GetComponent<MeshRenderer>())
			meshRenderer->Submit(renderer);
	}
}

/// <summary>
/// 오브젝트마다 MeshRenderer::Raycast로 검사해 t가 가장 작은 것을 고르고, 교차 지점을 계산한다.
/// 생성 대기 중인 오브젝트는 아직 그려지지 않았으므로 제외한다.
/// </summary>
bool Scene::Raycast(const Ray& ray, RaycastHit& outHit) const
{
	GameObject* closestObject = nullptr;
	float closestT = 0.0f;

	for (const auto& obj : m_objects)
	{
		if (obj->IsDestroyed() || obj->IsActiveInHierarchy() == false) continue;

		const MeshRenderer* meshRenderer = obj->GetComponent<MeshRenderer>();
		float t = 0.0f;
		if (meshRenderer && meshRenderer->Raycast(ray, t) && (closestObject == nullptr || t < closestT))
		{
			closestObject = obj.get();
			closestT = t;
		}
	}

	if (closestObject == nullptr) return false;

	outHit.gameObject = closestObject;
	outHit.distance = closestT;
	XMStoreFloat3(&outHit.point, XMVectorAdd(XMLoadFloat3(&ray.origin), XMVectorScale(XMLoadFloat3(&ray.direction), closestT)));
	return true;
}

/// <summary>
/// 부모가 없고 파괴 예정이 아닌 오브젝트만 모은다.
/// </summary>
std::vector<GameObject*> Scene::GetRootGameObjects() const
{
	std::vector<GameObject*> roots;
	ForEachAlive([&](GameObject* obj)
		{
			if (obj->GetTransform()->GetParent() == nullptr)
				roots.push_back(obj);
		});
	return roots;
}

/// <summary>
/// 파괴 예정이 아닌 모든 오브젝트를 모은다.
/// </summary>
std::vector<GameObject*> Scene::GetGameObjects() const
{
	std::vector<GameObject*> result;
	ForEachAlive([&](GameObject* obj) { result.push_back(obj); });
	return result;
}

/// <summary>
/// 이름이 일치하는 첫 오브젝트를 반환한다.
/// </summary>
GameObject* Scene::Find(const std::string& name) const
{
	GameObject* found = nullptr;
	ForEachAlive([&](GameObject* obj)
		{
			if (found == nullptr && obj->GetName() == name)
				found = obj;
		});
	return found;
}

/// <summary>
/// id가 일치하는 오브젝트를 반환한다.
/// </summary>
GameObject* Scene::FindById(uint64_t id) const
{
	GameObject* found = nullptr;
	ForEachAlive([&](GameObject* obj)
		{
			if (found == nullptr && obj->GetId() == id)
				found = obj;
		});
	return found;
}

/// <summary>
/// 생성 대기 오브젝트를 본 목록 끝으로 옮긴다.
/// </summary>
void Scene::FlushCreated()
{
	for (auto& obj : m_createdObjects)
		m_objects.push_back(std::move(obj));
	m_createdObjects.clear();
}

/// <summary>
/// 파괴 예약된 오브젝트에 OnDestroy를 알린 뒤 목록에서 제거한다.
/// 생성 직후 같은 프레임에 파괴된 오브젝트도 함께 처리하기 위해 대기 목록을 먼저 합친다.
/// Transform 소멸자가 부모/자식 연결을 끊으므로 삭제 순서는 상관없다.
/// </summary>
void Scene::FlushDestroyed()
{
	if (m_hasDestroyed == false) return;
	m_hasDestroyed = false;

	FlushCreated();

	for (auto& obj : m_objects)
	{
		if (obj->IsDestroyed())
			obj->NotifyDestroy();
	}

	m_objects.erase(
		std::remove_if(m_objects.begin(), m_objects.end(),
			[](const std::unique_ptr<GameObject>& obj) { return obj->IsDestroyed(); }),
		m_objects.end());
}

/// <summary>
/// 자신과 모든 자손에 파괴 표시를 한다.
/// </summary>
void Scene::MarkDestroyedRecursive(GameObject* gameObject)
{
	gameObject->MarkDestroyed();
	for (Transform* child : gameObject->GetTransform()->GetChildren())
		MarkDestroyedRecursive(child->GetOwner());
}

/// <summary>
/// 본 목록과 생성 대기 목록에서 파괴 예정이 아닌 오브젝트마다 func를 호출한다.
/// </summary>
template<typename Func>
void Scene::ForEachAlive(Func&& func) const
{
	for (const auto& obj : m_objects)
	{
		if (obj->IsDestroyed() == false) func(obj.get());
	}
	for (const auto& obj : m_createdObjects)
	{
		if (obj->IsDestroyed() == false) func(obj.get());
	}
}
