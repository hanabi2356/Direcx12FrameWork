#pragma once
#include <string>
#include "EditorLayer.h"

class Camera;
class RenderTexture;

/// <summary>
/// 카메라가 RenderTexture에 그린 결과를 ImGui 창에 보여주는 패널(Unity의 Scene / Game 창)
/// 창 내용 영역 크기가 바뀌면 RenderTexture 크기와 카메라 aspect를 함께 맞춘다
/// isSceneView면 이미지 위치 / 크기 / 마우스 오버 여부를 EditorContext에 알려 픽킹과 에디터 카메라 입력에 쓰게 한다
/// </summary>
class ViewportPanel : public IEditorPanel
{
public:
	/// <summary>
	/// 처음 실행 시 창 위치 / 크기 (이후에는 imgui.ini에 저장된 값을 사용)
	/// </summary>
	struct Layout
	{
		float x;
		float y;
		float width;
		float height;
	};

	/// <summary>
	/// 보여줄 텍스처와 크기 변경 시 aspect를 맞출 카메라(없으면 nullptr)를 연결한다
	/// 텍스처와 카메라는 패널보다 오래 살아 있어야 한다
	/// </summary>
	ViewportPanel(const std::string& title, Camera* camera, RenderTexture& texture, bool isSceneView, const Layout& defaultLayout);

	/// <summary>
	/// 창을 그리고, Scene 창이면 이번 프레임의 창 상태를 EditorContext에 기록한다(창이 안 보이면 hovered = false)
	/// </summary>
	void Draw(EditorContext& context)override;

private:
	/// <summary>
	/// 창 안을 텍스처 이미지로 채우고, 같은 자리에 투명 버튼을 겹쳐 클리깅 창 이동으로 새지 않게 한다
	/// </summary>
	EditorContext::ViewportState DrawImage();

	/// <summary>
	/// 크기가 바뀐 경우에만 텍스처를 다시 만들고, 카메라가 있으면 aspect를 맞춘다
	/// </summary>
	void ResizeTarget(unsigned int width, unsigned int height);
	
private:
	std::string m_title;
	Camera* m_camera;
	RenderTexture& m_texture;
	bool m_isSceneView;
	Layout m_defaultLayout;
};

