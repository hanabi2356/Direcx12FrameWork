#include "ViewportPanel.h"
#include "Camera.h"
#include "RenderTexture.h"
#include "imgui.h"

/// <summary>
/// 패널 이름, 카메라(nullptr 가능), 텍스처, Scene 창 여부, 기본 배치를 저장
/// </summary>
ViewportPanel::ViewportPanel(const std::string& title, Camera* camera, RenderTexture& texture, bool isSceneView, const Layout& defaultLayout)
    :m_title(title), m_camera(camera), m_texture(texture), m_isSceneView(isSceneView), m_defaultLayout(defaultLayout)
{
}

/// <summary>
/// 여백 없는 창을 열어 이미지를 그린다. 마우스 휠이 창 스크롤로 먹히지 않도록 스크롤을 끈다
/// Scene 창이면 창이 접혀 있어도 기본 상태(hovered = false)를 기록해, 지난 프레임 값이 남지 않게 한다
/// </summary>
void ViewportPanel::Draw(EditorContext& context)
{
	ImGui::SetNextWindowPos(ImVec2(m_defaultLayout.x, m_defaultLayout.y), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(m_defaultLayout.width, m_defaultLayout.height), ImGuiCond_FirstUseEver);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	const bool visible = ImGui::Begin(m_title.c_str(), nullptr,
		ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	ImGui::PopStyleVar();

	EditorContext::ViewportState state;
	if (visible)
		state = DrawImage();
	ImGui::End();

	if (m_isSceneView)
		context.SetSceneView(state);
}

/// <summary>
/// 남은 내용 영역 크기로 텍스처를 맞춘 뒤 그 영역에 이미지를 그린다.
/// 이미지 위에 좌 / 우 / 휠 버튼을 모두 받는 투명 버튼을 놓아 창이 끌려가지 않게 하고, 그 버튼의 오버 여부를 기록한다.
/// 텍스처는 이번 프레임 Engine::Render에서 ImGui보다 먼저 그려지므로 항상 최신 화면이 보인다.
/// </summary>
EditorContext::ViewportState ViewportPanel::DrawImage()
{
	EditorContext::ViewportState state;

	const ImVec2 size = ImGui::GetContentRegionAvail();
	if (size.x < 1.0f || size.y < 1.0f) return state;

	ResizeTarget(static_cast<unsigned int>(size.x), static_cast<unsigned int>(size.y));
	if (m_texture.IsValid() == false) return state;

	const ImVec2 pos = ImGui::GetCursorScreenPos();
	ImGui::GetWindowDrawList()->AddImage(ImTextureRef(m_texture.GetImGuiTextureId()),
		pos, ImVec2(pos.x + size.x, pos.y + size.y));

	ImGui::InvisibleButton("##viewport", size,
		ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);

	state.hovered = ImGui::IsItemHovered();
	state.x = pos.x;
	state.y = pos.y;
	state.width = size.x;
	state.height = size.y;
	return state;
}

/// <summary>
/// 텍스처 크기가 이미 같으면 그대로 두고, 다르면 다시 만든 뒤 카메라 aspect를 새 크기로 맞춘다.
/// </summary>
void ViewportPanel::ResizeTarget(unsigned int width, unsigned int height)
{
	if (m_texture.IsValid() && m_texture.GetWidth() == width && m_texture.GetHeight() == height) return;

	if (m_texture.Resize(width, height) && m_camera != nullptr)
	{
		m_camera->SetAspectRatio(static_cast<float>(width) / static_cast<float>(height));
	}
}
