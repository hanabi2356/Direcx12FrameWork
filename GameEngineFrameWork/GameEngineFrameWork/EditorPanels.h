#pragma once
#include"EditorLayer.h"

class GameObject;
class Transform;
class MeshRenderer;

/// <summary>
/// 씬의 오브젝트 계층을 트리로 보여주는 패널 (Unity의 Hierarchy)
///  - 클릭: 선택,  빈 곳 클릭: 선택 해제
///  - 우클릭: 생성(자식으로) / 삭제 메뉴,  빈 곳 우클릭: 루트에 생성
///  - 드래그 앤 드롭: 다른 오브젝트 위에 놓으면 자식으로, 빈 곳에 놓으면 루트로
/// </summary>
class HierarchyPanel : public IEditorPanel
{
public:
	void Draw(EditorContext& context) override;

private:
	void DrawNode(EditorContext& context, GameObject* gameObject);
};

/// <summary>
/// 선택된 오브젝트의 속성을 편집하는 패널 (Unity의 Inspector)
/// 이름 / 활성, Transform(위치, 회전, 크기), MeshRenderer(메시, 색)를 보여준다.
/// </summary>
class InspectorPanel : public IEditorPanel
{
public:
	void Draw(EditorContext& context) override;

private:
	void DrawHeader(GameObject* gameObject);
	void DrawTransform(Transform* transform);
	void DrawMeshRenderer(EditorContext& context, MeshRenderer* meshRenderer);
};
