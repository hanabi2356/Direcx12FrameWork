#include "EditorPanels.h"
#include "Mesh.h"
#include "MeshLibrary.h"
#include "MeshRenderer.h"
#include "CameraComponent.h"
#include "Scene.h"
#include "imgui.h"
#include <algorithm>
#include <cstdio>
#include <vector>

namespace
{
	const char* DragDropPayload = "GAMEOBJECT_ID";
	const float PanelWidth = 260.0f;

	/// <summary>
	/// 패널 처음 위치를 메뉴바 아래 왼쪽 / 오른쪽 끝에 잡는다. 이후에는 사용자가 옮긴 위치를 유지한다.
	/// </summary>
	void PlaceSidePanel(bool rightSide)
	{
		const ImGuiViewport* viewport = ImGui::GetMainViewport();
		// 첫 프레임에는 WorkPos에 메뉴바 높이가 아직 반영되지 않으므로 직접 더한다.
		const float top = viewport->Pos.y + ImGui::GetFrameHeight();
		const float x = rightSide ? viewport->WorkPos.x + viewport->WorkSize.x - PanelWidth : viewport->WorkPos.x;
		ImGui::SetNextWindowPos(ImVec2(x, top), ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize(ImVec2(PanelWidth, viewport->Size.y - (top - viewport->Pos.y)), ImGuiCond_FirstUseEver);
	}

	/// <summary>
	/// 마지막 아이템을 드롭 대상으로 만들고, GameObject가 놓이면 그 id를 반환한다. 아니면 0
	/// </summary>
	uint64_t AcceptGameObjectDrop()
	{
		uint64_t droppedId = 0;
		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(DragDropPayload))
				droppedId = *static_cast<const uint64_t*>(payload->Data);
			ImGui::EndDragDropTarget();
		}
		return droppedId;
	}
}

// ===================== HierarchyPanel =====================

/// <summary>
/// 루트 오브젝트부터 트리를 그린다. 남은 빈 영역은 루트로 옮기는 드롭 대상 겸 선택 해제 / 생성 메뉴 영역이다.
/// </summary>
void HierarchyPanel::Draw(EditorContext& context)
{
	PlaceSidePanel(false);
	if (ImGui::Begin("Hierarchy") == false)
	{
		ImGui::End();
		return;
	}

	ImGui::TextDisabled("%s", context.GetScene().GetName().c_str());
	ImGui::Separator();

	for (GameObject* root : context.GetScene().GetRootGameObjects())
		DrawNode(context, root);

	// 남은 공간: 루트로 드롭 / 클릭 시 선택 해제
	ImVec2 avail = ImGui::GetContentRegionAvail();
	ImGui::InvisibleButton("##HierarchyEmpty", ImVec2((std::max)(avail.x, 1.0f), (std::max)(avail.y, 20.0f)));
	if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
		context.Select(nullptr);
	if (uint64_t droppedId = AcceptGameObjectDrop())
		context.RequestReparent(droppedId, 0);

	if (ImGui::BeginPopupContextItem("HierarchyContext"))
	{
		DrawCreateMenuItems(context, 0);
		ImGui::EndPopup();
	}

	ImGui::End();
}

/// <summary>
/// 오브젝트 하나를 트리 노드로 그리고 자식을 재귀로 그린다.
/// 계층상 비활성이면 흐리게 표시한다. 씬 변경은 모두 EditorContext 요청으로 미룬다.
/// </summary>
void HierarchyPanel::DrawNode(EditorContext& context, GameObject* gameObject)
{
	Transform* transform = gameObject->GetTransform();
	const uint64_t id = gameObject->GetId();

	// 파괴 예약된 자식은 목록에서 바로 숨긴다.
	std::vector<GameObject*> children;
	for (Transform* child : transform->GetChildren())
	{
		if (child->GetOwner()->IsDestroyed() == false)
			children.push_back(child->GetOwner());
	}

	ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick
		| ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
	if (children.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
	if (context.GetSelectedId() == id) flags |= ImGuiTreeNodeFlags_Selected;

	const bool inactive = gameObject->IsActiveInHierarchy() == false;
	if (inactive) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

	ImGui::PushID(static_cast<int>(id));
	const bool open = ImGui::TreeNodeEx("##node", flags, "%s", gameObject->GetName().c_str());

	if (inactive) ImGui::PopStyleColor();

	if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && ImGui::IsItemToggledOpen() == false)
		context.Select(gameObject);

	// 드래그 시작: 이 오브젝트 id를 실어 보낸다.
	if (ImGui::BeginDragDropSource())
	{
		ImGui::SetDragDropPayload(DragDropPayload, &id, sizeof(id));
		ImGui::Text("%s", gameObject->GetName().c_str());
		ImGui::EndDragDropSource();
	}
	// 드롭: 놓인 오브젝트를 이 오브젝트의 자식으로
	if (uint64_t droppedId = AcceptGameObjectDrop())
	{
		if (droppedId != id) context.RequestReparent(droppedId, id);
	}

	if (ImGui::BeginPopupContextItem())
	{
		context.Select(gameObject);
		DrawCreateMenuItems(context, id);
		ImGui::Separator();
		if (ImGui::MenuItem("Delete"))
			context.RequestDestroy(id);
		ImGui::EndPopup();
	}

	if (open)
	{
		for (GameObject* child : children)
			DrawNode(context, child);
		ImGui::TreePop();
	}
	ImGui::PopID();
}

// ===================== InspectorPanel =====================

/// <summary>
/// 선택된 오브젝트가 있으면 헤더 / Transform / MeshRenderer 순으로 그린다.
/// MeshRenderer가 없으면 추가 버튼을 보여준다.
/// </summary>
void InspectorPanel::Draw(EditorContext& context)
{
	PlaceSidePanel(true);
	if (ImGui::Begin("Inspector") == false)
	{
		ImGui::End();
		return;
	}

	GameObject* selected = context.GetSelected();
	if (selected == nullptr)
	{
		ImGui::TextDisabled("No object selected");
		ImGui::End();
		return;
	}

	ImGui::PushID(static_cast<int>(selected->GetId()));
	DrawHeader(selected);
	ImGui::Separator();
	DrawTransform(selected->GetTransform());

	CameraComponent* cameraComponent = selected->GetComponent<CameraComponent>();

	if (cameraComponent == nullptr) return;

	DrawCamera(cameraComponent);

	if (MeshRenderer* meshRenderer = selected->GetComponent<MeshRenderer>())
	{
		DrawMeshRenderer(context, meshRenderer);
	}
	else
	{
		ImGui::Spacing();
		if (ImGui::Button("Add MeshRenderer", ImVec2(-1.0f, 0.0f)))
		{
			selected->AddComponent<MeshRenderer>(context.GetMeshes().Get("Cube"), DirectX::XMFLOAT4(0.8f, 0.8f, 0.8f, 1.0f));
		}
	}
	ImGui::PopID();

	ImGui::End();
}

/// <summary>
/// 활성 체크박스와 이름 입력란
/// </summary>
void InspectorPanel::DrawHeader(GameObject* gameObject)
{
	bool active = gameObject->IsActiveSelf();
	if (ImGui::Checkbox("##Active", &active))
		gameObject->SetActive(active);

	ImGui::SameLine();
	char name[128];
	snprintf(name, sizeof(name), "%s", gameObject->GetName().c_str());
	ImGui::SetNextItemWidth(-1.0f);
	if (ImGui::InputText("##Name", name, sizeof(name)))
		gameObject->SetName(name);
}

/// <summary>
/// 로컬 위치 / 회전(오일러 각, 도) / 크기를 드래그로 편집한다.
/// </summary>
void InspectorPanel::DrawTransform(Transform* transform)
{
	if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) == false) return;

	XMFLOAT3 position = transform->GetLocalPosition();
	if (ImGui::DragFloat3("Position", &position.x, 0.05f))
		transform->SetLocalPosition(position);

	XMFLOAT3 rotation = transform->GetLocalEulerAngles();
	if (ImGui::DragFloat3("Rotation", &rotation.x, 0.5f))
		transform->SetLocalEulerAngles(rotation);

	XMFLOAT3 scale = transform->GetLocalScale();
	if (ImGui::DragFloat3("Scale", &scale.x, 0.02f))
		transform->SetLocalScale(scale);
}

/// <summary>
/// 시야각(1~179도), 근 / 원평면, 배경색을 편집한다
/// 근평면은 원평면보다 작게, 원평면은 근평면보다 크게 범위를 묶어 뒤집히지 않게 한다
/// 위치 / 방향은 Transform이 결정하므로 여기서는 다루지 않는다
/// </summary>
void InspectorPanel::DrawCamera(CameraComponent* cameraComponent)
{
	if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen) == false) return;

	Camera& camera = cameraComponent->GetCamera();

	float fov = camera.GetFOV();
	if (ImGui::DragFloat("Field of View", &fov, 0.2f, 1.0f, 179.0f))
	{
		camera.SetFOV(fov);
	}

	float nearZ = camera.GetNearZ();
	float farZ = camera.GetFarZ();
	const bool nearChanged = ImGui::DragFloat("Near", &nearZ, 0.01f, 0.01f, farZ - 0.01f);
	const bool farChanged = ImGui::DragFloat("Far", &farZ, 1.0f, nearZ + 0.01f, 100000.0f);
	if (nearChanged || farChanged)
	{
		camera.SetNearFar(nearZ, farZ);
	}
	
	XMFLOAT4 background = camera.GetBackgroundColor();
	if (ImGui::ColorEdit4("Background", &background.x))
	{
		camera.SetBackgroundColor(background);
	}
}

/// <summary>
/// MeshLibrary 목록에서 메시를 고르고 색을 편집한다.
/// </summary>
void InspectorPanel::DrawMeshRenderer(EditorContext& context, MeshRenderer* meshRenderer)
{
	if (ImGui::CollapsingHeader("Mesh Renderer", ImGuiTreeNodeFlags_DefaultOpen) == false) return;

	MeshLibrary& meshes = context.GetMeshes();
	const std::string current = meshes.FindName(meshRenderer->GetMesh().get());
	if (ImGui::BeginCombo("Mesh", current.empty() ? "(None)" : current.c_str()))
	{
		for (const std::string& name : meshes.GetNames())
		{
			if (ImGui::Selectable(name.c_str(), name == current))
				meshRenderer->SetMesh(meshes.Get(name));
		}
		ImGui::EndCombo();
	}

	XMFLOAT4 color = meshRenderer->GetColor();
	if (ImGui::ColorEdit4("Color", &color.x))
		meshRenderer->SetColor(color);
}
