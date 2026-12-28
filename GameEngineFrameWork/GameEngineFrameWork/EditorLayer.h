#pragma once
#include<cstdint>
#include<memory>
#include<string>
#include<vector>
#include "TransformGizmo.h"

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

	/// <summary>
	/// 패널들이 함께 쓸 대상을 연결한다
	/// </summary>
	/// <param name="scene">편집할 씬</param>
	/// <param name="meshes">공유 메시 목록</param>
	/// <param name="camera">Scene 창의 에디터 카메라</param>
	EditorContext(Scene& scene, MeshLibrary& meshes, EditorCamera& camera);

	/// <summary>
	/// 편집 중인 씬을 반환
	/// </summary>
	Scene& GetScene() const { return m_scene; }

	/// <summary>
	/// 공유 메시 목록을 반환
	/// </summary>
	MeshLibrary& GetMeshes() const { return m_meshes; }

	/// <summary>
	/// 에디터 카메라를 반환
	/// </summary>
	EditorCamera& GetCamera() const { return m_camera; }

	/// <summary>
	/// 선택된 오브젝트를 반환한다. 없거나 파괴됐으면 nullptr
	/// </summary>
	GameObject* GetSelected() const;

	/// <summary>
	/// 선택된 오브젝트의 id를 반환한다
	/// </summary>
	uint64_t GetSelectedId() const { return m_selectedId; }

	/// <summary>
	/// 오브젝트를 선택한다
	/// </summary>
	/// <param name="gameObject">선택할 오브젝트 (nullptr이면 선택 해제)</param>
	void Select(GameObject* gameObject);

	/// <summary>
	/// 오브젝트 생성을 요청한다
	/// </summary>
	/// <param name="meshName">붙일 메시 이름 (비어 있으면 빈 오브젝트)</param>
	/// <param name="parentId">부모 오브젝트 id (0이면 루트)</param>
	void RequestCreate(const std::string& meshName, uint64_t parentId = 0);

	/// <summary>
	/// 오브젝트 삭제를 요청한다
	/// </summary>
	/// <param name="targetId">삭제할 오브젝트 id</param>
	void RequestDestroy(uint64_t targetId);

	/// <summary>
	/// 부모 변경을 요청한다
	/// </summary>
	/// <param name="targetId">옮길 오브젝트 id</param>
	/// <param name="newParentId">새 부모 id (0이면 루트)</param>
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

	/// <summary>
	/// 생성 요청 하나를 씬에 적용한다
	/// </summary>
	/// <param name="command">Create 타입 요청</param>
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
	/// <summary>
	/// 파생 패널이 올바르게 정리되도록 하는 가상 소멸자
	/// </summary>
	virtual ~IEditorPanel() = default;

	/// <summary>
	/// 패널 창을 그린다
	/// </summary>
	/// <param name="context">패널들이 공유하는 에디터 상태</param>
	virtual void Draw(EditorContext& context) = 0;
};

/// <summary>
/// "Create Empty / Cube / Sphere / Plane" 메뉴 항목을 그린다. 메인 메뉴와 Hierarchy 우클릭 메뉴가 같이 쓴다.
/// </summary>
/// <param name="context">생성 요청을 받을 에디터 상태</param>
/// <param name="parentId">생성할 오브젝트의 부모 id (0이면 루트)</param>
void DrawCreateMenuItems(EditorContext& context, uint64_t parentId);

/// <summary>
/// 에디터 UI 전체: 메인 메뉴 + 등록된 패널 + 단축키, 그리고 프레임 끝의 명령 적용
/// ImGui 새 프레임이 시작된 뒤(engine.Update 이후), 렌더링 전에 Draw를 호출한다.
/// </summary>
class EditorLayer
{
public:
	/// <summary>
	/// 패널들이 공유할 컨텍스트를 만든다
	/// </summary>
	/// <param name="scene">편집할 씬</param>
	/// <param name="meshes">공유 메시 목록</param>
	/// <param name="camera">Scene 창의 에디터 카메라</param>
	EditorLayer(Scene& scene, MeshLibrary& meshes, EditorCamera& camera);

	/// <summary>
	/// 패널을 추가한다. 추가 순서대로 그린다.
	/// </summary>
	/// <param name="panel">추가할 패널 (소유권을 넘겨받는다)</param>
	void AddPanel(std::unique_ptr<IEditorPanel> panel);

	/// <summary>
	/// 메뉴, 도킹 영역, 패널을 그리고, 단축키를 처리한 뒤, 쌓인 명령을 씬에 적용한다.
	/// </summary>
	void Draw();

	/// <summary>
	/// 에디터 전용 표시(선택 오브젝트 와이어프레임)를 Renderer에 제출한다. scene.Render 다음에 호출한다.
	/// </summary>
	/// <param name="renderer">와이어프레임을 제출할 렌더러</param>
	void SubmitGizmos(Renderer& renderer);

	/// <summary>
	/// 패널들이 공유하는 에디터 상태를 반환한다
	/// </summary>
	EditorContext& GetContext() { return m_context; }

private:
	/// <summary>
	/// 화면 맨 위 메인 메뉴를 그린다
	/// </summary>
	void DrawMainMenu();

	/// <summary>
	/// 메뉴바 아래 전체를 도킹 영역으로 만든다. 저장된 배치가 없으면 기본 배치를 먼저 만든다
	/// </summary>
	void DrawDockSpace();

	/// <summary>
	/// 왼쪽 Hierarchy / 오른쪽 Inspector / 가운데 위 Scene, 아래 Game으로 기본 배치를 만든다
	/// </summary>
	/// <param name="dockSpaceId">배치를 만들 도킹 영역의 ImGui id (ImGuiID와 같은 타입)</param>
	void BuildDefaultLayout(unsigned int dockSpaceId);

	/// <summary>
	/// Scene 창 위에서만 씬 조작 입력을 허용한다
	/// </summary>
	void UpdateSceneInputCapture();

	/// <summary>
	/// 에디터 단축키를 처리한다 (Delete: 삭제, W / E / R: 이동 / 회전 / 크기 기즈모)
	/// </summary>
	void HandleShortcuts();

	/// <summary>
	/// Scene 창 클릭으로 오브젝트를 선택한다
	/// </summary>
	void HandleScenePicking();

	EditorContext m_context;
	TransformGizmo m_gizmo;
	std::vector<std::unique_ptr<IEditorPanel>> m_panels;
};
