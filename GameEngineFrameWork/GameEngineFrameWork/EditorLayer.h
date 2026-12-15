#pragma once
#include<cstdint>
#include<memory>
#include<string>
#include<vector>

class Scene;
class GameObject;
class MeshLibrary;
class EditorCamera;
class Renderer;

/// <summary>
/// 패널이 씬을 바꾸고 싶을 때 남기는 요청
/// 패널은 그리는 도중(계층 순회 중)에 씬을 직접 바꾸지 않고, 그리기가 끝난 뒤 한꺼번에 적용한다.
/// </summary>
struct EditorCommand
{
	enum class Type { Create, Destroy, Reparent };

	Type type;
	uint64_t targetId = 0;    // Destroy / Reparent 대상
	uint64_t parentId = 0;    // Create / Reparent의 새 부모 (0이면 루트)
	std::string meshName;     // Create: 비어 있으면 빈 오브젝트
};

/// <summary>
/// 모든 에디터 패널이 공유하는 상태와 기능 (씬, 메시 목록, 카메라, 선택, 명령 큐)
/// 선택은 id로 저장하므로 오브젝트가 파괴되어도 끊어진 포인터가 남지 않는다.
/// </summary>
class EditorContext
{
public:

	struct ViewportState
	{
		bool hovered = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
	};

	EditorContext(Scene& scene, MeshLibrary& meshes, EditorCamera& camera);

	Scene& GetScene() const { return m_scene; }
	MeshLibrary& GetMeshes() const { return m_meshes; }
	EditorCamera& GetCamera() const { return m_camera; }

	/// <summary>
	/// 선택된 오브젝트를 반환한다. 없거나 파괴됐으면 nullptr
	/// </summary>
	GameObject* GetSelected() const;
	uint64_t GetSelectedId() const { return m_selectedId; }
	void Select(GameObject* gameObject);

	void RequestCreate(const std::string& meshName, uint64_t parentId = 0);
	void RequestDestroy(uint64_t targetId);
	void RequestReparent(uint64_t targetId, uint64_t newParentId);

	/// <summary>
	/// 쌓인 요청을 순서대로 씬에 적용하고 비운다.
	/// </summary>
	void ExecuteCommands();

	/// <summary>
	/// Scene 창의 이번 프레임 상태. 픽킹과 에디터 카메라 입력 허용 여부에 쓴다.
	/// </summary>
	const ViewportState& GetSceneView() const { return m_sceneView; }

	/// <summary>
	/// Scene 창 패널이 매 프레임 자기 상태를 기록한다.
	/// </summary>
	void SetSceneView(const ViewportState& state) { m_sceneView = state; }


private:
	void ExecuteCreate(const EditorCommand& command);

	Scene& m_scene;
	MeshLibrary& m_meshes;
	EditorCamera& m_camera;
	uint64_t m_selectedId = 0;
	std::vector<EditorCommand> m_commands;
	ViewportState m_sceneView;
};

/// <summary>
/// 에디터 창 하나 (Hierarchy, Inspector ...). 새 패널은 이 인터페이스를 구현해 EditorLayer에 추가한다.
/// </summary>
class IEditorPanel
{
public:
	virtual ~IEditorPanel() = default;
	virtual void Draw(EditorContext& context) = 0;
};

/// <summary>
/// "Create Empty / Cube / Sphere / Plane" 메뉴 항목을 그린다. 메인 메뉴와 Hierarchy 우클릭 메뉴가 같이 쓴다.
/// </summary>
void DrawCreateMenuItems(EditorContext& context, uint64_t parentId);

/// <summary>
/// 에디터 UI 전체: 메인 메뉴 + 등록된 패널 + 단축키, 그리고 프레임 끝의 명령 적용
/// ImGui 새 프레임이 시작된 뒤(engine.Update 이후), 렌더링 전에 Draw를 호출한다.
/// </summary>
class EditorLayer
{
public:
	EditorLayer(Scene& scene, MeshLibrary& meshes, EditorCamera& camera);

	/// <summary>
	/// 패널을 추가한다. 추가 순서대로 그린다.
	/// </summary>
	void AddPanel(std::unique_ptr<IEditorPanel> panel);

	/// <summary>
	/// 메뉴와 패널을 그리고, 단축키를 처리한 뒤, 쌓인 명령을 씬에 적용한다.
	/// </summary>
	void Draw();

	/// <summary>
	/// 에디터 전용 표시(선택 오브젝트 와이어프레임)를 Renderer에 제출한다. scene.Render 다음에 호출한다.
	/// </summary>
	void SubmitGizmos(Renderer& renderer);

	EditorContext& GetContext() { return m_context; }

private:
	void DrawMainMenu();
	void UpdateSceneInputCapture();
	void HandleShortcuts();
	void HandleScenePicking();

	EditorContext m_context;
	std::vector<std::unique_ptr<IEditorPanel>> m_panels;
};
