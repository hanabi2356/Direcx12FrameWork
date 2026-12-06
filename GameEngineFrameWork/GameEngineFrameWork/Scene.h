#pragma once
#include<cstdint>
#include<memory>
#include<string>
#include<vector>
#include"GameObject.h"

class Renderer;
struct Ray;

/// <summary>
/// Scene::Raycast 결과
/// </summary>
struct RaycastHit
{
	GameObject* gameObject = nullptr;
	float distance = 0.0f;              // 반직선 시작점부터 거리 (방향이 정규화된 경우)
	DirectX::XMFLOAT3 point = { 0.0f, 0.0f, 0.0f };
};

/// <summary>
/// GameObject의 생성 / 소유 / 파괴를 담당한다. (Unity의 Scene)
/// 생성과 파괴는 모두 지연 처리되므로 Update 도중에 호출해도 안전하다.
///  - 생성: 다음 Update 시작 시 목록에 합류
///  - 파괴: 이번 Update가 끝난 뒤 실제로 삭제
/// </summary>
class Scene
{
public:
	explicit Scene(const std::string& name = "Scene");
	~Scene();

	Scene(const Scene&) = delete;
	Scene& operator=(const Scene&) = delete;

	/// <summary>
	/// GameObject를 만들어 반환한다. parent를 주면 그 아래 자식으로 붙인다.
	/// </summary>
	GameObject* CreateGameObject(const std::string& name = "GameObject", GameObject* parent = nullptr);

	/// <summary>
	/// GameObject와 모든 자손을 파괴 예약한다. 실제 삭제는 Update 끝에서 일어난다.
	/// </summary>
	void Destroy(GameObject* gameObject);

	/// <summary>
	/// 생성 대기 반영 → 모든 오브젝트 Update → 파괴 예약 처리 순서로 한 프레임을 진행한다.
	/// </summary>
	void Update();

	/// <summary>
	/// 계층상 활성인 오브젝트의 MeshRenderer를 Renderer에 제출한다. (실제 그리기는 Engine::Render 시점)
	/// </summary>
	void Render(Renderer& renderer);

	/// <summary>
	/// 반직선과 가장 가까이 만나는 오브젝트를 찾는다. 계층상 활성이고 MeshRenderer가 있는 오브젝트만 대상이다.
	/// </summary>
	bool Raycast(const Ray& ray, RaycastHit& outHit) const;

	/// <summary>
	/// 부모가 없는 오브젝트 목록 (Hierarchy 패널의 최상위 항목)
	/// </summary>
	std::vector<GameObject*> GetRootGameObjects() const;

	/// <summary>
	/// 파괴 예정이 아닌 모든 오브젝트 목록 (생성 대기 포함)
	/// </summary>
	std::vector<GameObject*> GetGameObjects() const;

	/// <summary>
	/// 이름이 같은 첫 오브젝트를 찾는다. 없으면 nullptr
	/// </summary>
	GameObject* Find(const std::string& name) const;

	/// <summary>
	/// id로 오브젝트를 찾는다. 없으면 nullptr
	/// </summary>
	GameObject* FindById(uint64_t id) const;

	const std::string& GetName() const { return m_name; }

private:
	void FlushCreated();
	void FlushDestroyed();
	void MarkDestroyedRecursive(GameObject* gameObject);

	template<typename Func>
	void ForEachAlive(Func&& func) const;

	using ObjectList = std::vector<std::unique_ptr<GameObject>>;

	std::string m_name;
	ObjectList m_objects;
	ObjectList m_createdObjects;
	bool m_hasDestroyed = false;
};
