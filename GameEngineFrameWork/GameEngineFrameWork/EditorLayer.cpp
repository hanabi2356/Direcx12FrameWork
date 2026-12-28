#include "EditorLayer.h"
#include "EditorCamera.h"
#include "MeshLibrary.h"
#include "MeshRenderer.h"
#include "Scene.h"
#include "Camera.h"
#include "Mesh.h"
#include "Renderer.h"
#include "InputManager.h"
#include "imgui.h"
#include "imgui_internal.h"

// ===================== EditorContext =====================

/// <summary>
/// 패널들이 함께 쓸 씬 / 메시 목록 / 카메라를 연결한다.
/// </summary>
/// <param name="scene">편집할 씬</param>
/// <param name="meshes">공유 메시 목록</param>
/// <param name="camera">Scene 창의 에디터 카메라</param>
EditorContext::EditorContext(Scene& scene, MeshLibrary& meshes, EditorCamera& camera)
	:m_scene(scene), m_meshes(meshes), m_camera(camera)
{
}

/// <summary>
/// 저장된 id로 씬에서 오브젝트를 찾는다. 파괴 예약된 오브젝트는 찾지 않는다.
/// </summary>
GameObject* EditorContext::GetSelected() const
{
	if (m_selectedId == 0) return nullptr;
	return m_scene.FindById(m_selectedId);
}

/// <summary>
/// 오브젝트를 선택한다. nullptr이면 선택 해제
/// </summary>
/// <param name="gameObject">선택할 오브젝트</param>
void EditorContext::Select(GameObject* gameObject)
{
	m_selectedId = gameObject ? gameObject->GetId() : 0;
}

/// <summary>
/// 생성 요청을 쌓는다. meshName이 비어 있으면 빈 오브젝트를 만든다.
/// </summary>
/// <param name="meshName">붙일 메시 이름</param>
/// <param name="parentId">부모 오브젝트 id (0이면 루트)</param>
void EditorContext::RequestCreate(const std::string& meshName, uint64_t parentId)
{
	EditorCommand command;
	command.type = EditorCommand::Type::Create;
	command.parentId = parentId;
	command.meshName = meshName;
	m_commands.push_back(command);
}

/// <summary>
/// 파괴 요청을 쌓는다.
/// </summary>
/// <param name="targetId">삭제할 오브젝트 id</param>
void EditorContext::RequestDestroy(uint64_t targetId)
{
	EditorCommand command;
	command.type = EditorCommand::Type::Destroy;
	command.targetId = targetId;
	m_commands.push_back(command);
}

/// <summary>
/// 부모 변경 요청을 쌓는다. newParentId가 0이면 루트로 옮긴다.
/// </summary>
/// <param name="targetId">옮길 오브젝트 id</param>
/// <param name="newParentId">새 부모 id</param>
void EditorContext::RequestReparent(uint64_t targetId, uint64_t newParentId)
{
	EditorCommand command;
	command.type = EditorCommand::Type::Reparent;
	command.targetId = targetId;
	command.parentId = newParentId;
	m_commands.push_back(command);
}

/// <summary>
/// 쌓인 요청을 순서대로 처리한다. 대상이 이미 사라졌으면 그 요청은 건너뛴다.
/// 부모 변경은 월드 위치를 유지하며, 자기 자손 아래로 옮기는 요청은 Transform이 거부한다.
/// </summary>
void EditorContext::ExecuteCommands()
{
	for (const EditorCommand& command : m_commands)
	{
		switch (command.type)
		{
		case EditorCommand::Type::Create:
			ExecuteCreate(command);
			break;

		case EditorCommand::Type::Destroy:
			if (GameObject* target = m_scene.FindById(command.targetId))
			{
				m_scene.Destroy(target);
				if (GetSelected() == nullptr) m_selectedId = 0; // 선택 대상(또는 그 조상)이 파괴됨
			}
			break;

		case EditorCommand::Type::Reparent:
			if (GameObject* target = m_scene.FindById(command.targetId))
			{
				GameObject* parent = (command.parentId != 0) ? m_scene.FindById(command.parentId) : nullptr;
				if (command.parentId == 0 || parent != nullptr)
					target->GetTransform()->SetParent(parent ? parent->GetTransform() : nullptr, true);
			}
			break;
		}
	}
	m_commands.clear();
}

/// <summary>
/// 오브젝트를 만들고 선택한다. 부모가 없으면 에디터 카메라의 피벗(화면 중앙 앞)에 놓고,
/// 메시 이름이 있으면 MeshLibrary의 공유 메시로 MeshRenderer를 붙인다.
/// </summary>
/// <param name="command">Create 타입 요청</param>
void EditorContext::ExecuteCreate(const EditorCommand& command)
{
	GameObject* parent = (command.parentId != 0) ? m_scene.FindById(command.parentId) : nullptr;
	const std::string name = command.meshName.empty() ? "GameObject" : command.meshName;

	GameObject* created = m_scene.CreateGameObject(name, parent);
	if (parent == nullptr)
		created->GetTransform()->SetLocalPosition(m_camera.GetPivot());

	if (command.meshName.empty() == false)
	{
		created->AddComponent<MeshRenderer>(m_meshes.Get(command.meshName),
			DirectX::XMFLOAT4(0.8f, 0.8f, 0.8f, 1.0f));
	}
	Select(created);
}

// ===================== 공용 메뉴 =====================

/// <summary>
/// 빈 오브젝트와 MeshLibrary에 등록된 모든 메시를 생성 메뉴로 보여준다.
/// </summary>
/// <param name="context">생성 요청을 받을 에디터 상태</param>
/// <param name="parentId">생성할 오브젝트의 부모 id (0이면 루트)</param>
void DrawCreateMenuItems(EditorContext& context, uint64_t parentId)
{
	if (ImGui::MenuItem("Create Empty"))
		context.RequestCreate("", parentId);

	if (ImGui::BeginMenu("3D Object"))
	{
		for (const std::string& meshName : context.GetMeshes().GetNames())
		{
			if (ImGui::MenuItem(meshName.c_str()))
				context.RequestCreate(meshName, parentId);
		}
		ImGui::EndMenu();
	}
}

// ===================== EditorLayer =====================

/// <summary>
/// 공유 컨텍스트를 만든다. 패널은 AddPanel로 따로 추가한다.
/// </summary>
/// <param name="scene">편집할 씬</param>
/// <param name="meshes">공유 메시 목록</param>
/// <param name="camera">Scene 창의 에디터 카메라</param>
EditorLayer::EditorLayer(Scene& scene, MeshLibrary& meshes, EditorCamera& camera)
	:m_context(scene, meshes, camera)
{
}

/// <summary>
/// 패널을 목록 끝에 추가한다.
/// </summary>
/// <param name="panel">추가할 패널 (소유권을 넘겨받는다)</param>
void EditorLayer::AddPanel(std::unique_ptr<IEditorPanel> panel)
{
	if (panel) m_panels.push_back(std::move(panel));
}

/// <summary>
/// 메인 메뉴 → 패널(Scene 창이 이번 프레임 상태를 기록) → 씬 입력 차단 갱신 -> 단축키 -> 픽킹 순으로 처리하고, 마지막에 요청된 명령을 씬에 적용한다. 입력 차단과 픽킹은 Scene 창 상태가 기록된 뒤여야 하므로 패널 다음에 둔다
/// </summary>
void EditorLayer::Draw()
{
	DrawMainMenu();
	DrawDockSpace();
	for (auto& panel : m_panels)
		panel->Draw(m_context);
	UpdateSceneInputCapture();
	HandleShortcuts();
	if (m_gizmo.Update(m_context) == false)
	{
		HandleScenePicking();
	}

	m_context.ExecuteCommands();
}

/// <summary>
/// 화면 맨 위 메뉴: GameObject 생성 / 삭제
/// </summary>
void EditorLayer::DrawMainMenu()
{
	if (ImGui::BeginMainMenuBar() == false) return;

	if (ImGui::BeginMenu("GameObject"))
	{
		DrawCreateMenuItems(m_context, 0);
		ImGui::Separator();
		if (ImGui::MenuItem("Delete", "Del", false, m_context.GetSelected() != nullptr))
			m_context.RequestDestroy(m_context.GetSelectedId());
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();
}

/// <summary>
/// 메뉴바를 뺀 화면 전체를 도킹 영역으로 만든다. 창 크기가 바뀌면 영역과 그 안의 패널이 함께 맞춰진다
/// imgui.ini에 저장된 배치가 있으면 노드가 이미 있으므로, 없을 때만 기본 배치를 만든다
/// </summary>
void EditorLayer::DrawDockSpace()
{
	const ImGuiID dockSpaceId = ImGui::GetID("EditorDockSpace");
	if (ImGui::DockBuilderGetNode(dockSpaceId) == nullptr)
	{
		BuildDefaultLayout(dockSpaceId);
	}

	ImGui::DockSpaceOverViewport(dockSpaceId, ImGui::GetMainViewport());
}

/// <summary>
/// 전체 영역에서 왼쪽 20%(Hierarchy), 오른쪽 20%(Inspector)를 떼어 내고, 남은 가운데를 위 (Scene) / 아래(Game)로 나눈다
/// 비율은 "남은 영역" 기준이므로 오른쪽은 남은 80%의 25%로 지정한다
/// 창 이름은 각 패널이 ImGui::Begin에 쓰는 이름과 같아야 한다
/// </summary>
/// <param name="dockSpaceId">배치를 만들 도킹 영역의 ImGui id</param>
void EditorLayer::BuildDefaultLayout(unsigned int dockSpaceId)
{
	ImGui::DockBuilderAddNode(dockSpaceId, ImGuiDockNodeFlags_DockSpace);
	ImGui::DockBuilderSetNodeSize(dockSpaceId, ImGui::GetMainViewport()->WorkSize);

	ImGuiID centerId = dockSpaceId;
	const ImGuiID leftId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Left, 0.2f, nullptr, &centerId);
	const ImGuiID rightId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Right, 0.25f, nullptr, &centerId);
	const ImGuiID bottomId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Down, 0.5f, nullptr, &centerId);

	ImGui::DockBuilderDockWindow("Hierarchy", leftId);
	ImGui::DockBuilderDockWindow("Inspector", rightId);
	ImGui::DockBuilderDockWindow("Scene", centerId);
	ImGui::DockBuilderDockWindow("Game", bottomId);
	ImGui::DockBuilderFinish(dockSpaceId);
}

/// <summary>
/// Scene 창도 ImGui 창이라 그 위에서는 ImGui가 마우스를 가져간 것으로 보고된다.
/// 그래서 "Scene 창 이미지 위에 있을 때만 씬 조작 허용, 그 밖(다른 패널, Game 창, 빈 배경)은 모두 차단"으로 덮어쓴다.
/// Scene에서 시작한 드래그는 EditorCamera가 시작 시점에만 검사하므로 창 밖으로 나가도 유지된다.
/// </summary>
void EditorLayer::UpdateSceneInputCapture()
{
	const bool sceneHovered = m_context.GetSceneView().hovered;
	InputManager::GetInstance()->SetUICapture(sceneHovered == false, ImGui::GetIO().WantCaptureKeyboard);
}

/// <summary>
/// Delete 키로 선택 오브젝트를 삭제하고, W / E / R로 이동 / 회전 / 크기 기즈모를 고른다. 텍스트 입력 중에는 무시한다.
/// 우클릭 중의 W / E는 카메라 비행 이동이고 Ctrl 조합은 다른 단축키이므로, 그때는 기즈모를 바꾸지 않는다
/// </summary>
void EditorLayer::HandleShortcuts()
{
	if (ImGui::GetIO().WantTextInput) return;

	if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && m_context.GetSelected() != nullptr)
	{
		m_context.RequestDestroy(m_context.GetSelectedId());
	}

	if (InputManager::GetInstance()->IsKeyPressed(VK_RBUTTON) || ImGui::GetIO().KeyCtrl) return;

	//ImGui::IsKeyPressed(입력을 받을 키, 키를 꾹 눌렀을 때 반복 입력을 허용할지에 대한 bool 값)
	if (ImGui::IsKeyPressed(ImGuiKey_W, false))
	{
		m_gizmo.SetMode(TransformGizmo::Mode::Move);
	}
	if (ImGui::IsKeyPressed(ImGuiKey_E, false))
	{
		m_gizmo.SetMode(TransformGizmo::Mode::Rotate);
	}
	if (ImGui::IsKeyPressed(ImGuiKey_R, false))
	{
		m_gizmo.SetMode(TransformGizmo::Mode::Scale);
	}
}

/// <summary>
/// Scene 창 이미지 위에서 좌클릭하면(Alt 없이) 반직선을 쏴 가장 가까운 오브젝트를 선택한다
/// 마우스 좌표를 이미지 왼쪽 위 기준 로컬 좌표로 바꾸고, 이미지 크기를 화면 크기로 써서 Ray를 만든다
/// 아무것도 맞지 않으면 선택을 해제한다. Alt + 좌클릭은 카메라 공전이므로 제외한다.
/// </summary>
void EditorLayer::HandleScenePicking()
{
	const EditorContext::ViewportState& view = m_context.GetSceneView();
	if (view.hovered == false || view.width < 1.0f || view.height < 1.0f) return;

	InputManager* input = InputManager::GetInstance();
	if (input->IsKeyDown(VK_LBUTTON) == false || input->IsKeyPressed(VK_MENU)) return;

	const float localX = static_cast<float>(input->GetMouseX()) - view.x;
	const float localY = static_cast<float>(input->GetMouseY()) - view.y;

	const Ray ray = m_context.GetCamera().GetCamera().ScreenPointToRay( localX, localY, 
		view.width, view.height);

	RaycastHit hit;
	if (m_context.GetScene().Raycast(ray, hit))
		m_context.Select(hit.gameObject);
	else
		m_context.Select(nullptr);
}

/// <summary>
/// Transform 기즈모를 Scene 창 위에 그리고, 선택된 오브젝트가 계층상 활성이고 메시가 있으면 주황색 와이어프레임으로 겹쳐 그리게 한다.
/// 기즈모는 메시가 없는 오브젝트 (카메라, 빈 오브젝트)에도 필요하므로 메시 검사보다 먼저 그린다
/// </summary>
void EditorLayer::SubmitGizmos(Renderer& renderer)
{
	m_gizmo.Draw(m_context);

	GameObject* selected = m_context.GetSelected();
	if (selected == nullptr || selected->IsActiveInHierarchy() == false) return;

	const MeshRenderer* meshRenderer = selected->GetComponent<MeshRenderer>();
	if (meshRenderer == nullptr || meshRenderer->GetMesh() == nullptr) return;

	renderer.SubmitWireframe(meshRenderer->GetMesh().get(), selected->GetTransform()->GetWorldMatrix(),DirectX::XMFLOAT4(1.0f, 0.55f, 0.1f, 1.0f));
}