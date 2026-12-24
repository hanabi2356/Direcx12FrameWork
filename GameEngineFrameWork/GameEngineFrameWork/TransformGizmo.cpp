#include "TransformGizmo.h"
#include "EditorLayer.h"
#include "EditorCamera.h"
#include "Camera.h"
#include "InputManager.h"
#include "Scene.h"
#include "imgui.h"
#include <algorithm>
#include <cmath>


/// <summary>
/// 익명 namespace
/// 사용하는 이유
/// 이름(심볼) 충돌 방지
/// 헤더를 단순하게 유지하기 위해 (ImGui 의존성이 높아짐)
/// 멤버 변수를 직접 쓰지 않고 매개변수로 받은 값만 계산하기 때문
/// </summary>
namespace
{
    const int NoHandle = -1;
    const int UniformHandle = 3; //Scale 가운데 상자 (모든 축을 같은 비율로)
    const float HandlePixels = 90.0f; //핸들 길이 / 회전 고리 반지름(픽셀)
    const float PickPixels = 8.0f; //핸들로 인정하는 마우스 거리(픽셀)
    const float MinAxisPixels = 12.0f; //축이 시선과 나란해 이보다 짧게 보이면 숨긴다
    const float MinScaleFactor = 0.01f; //크기가 0이나 음수로 뒤집히지 않게 하는 최소 배율
    const int RingSegments = 64;

    struct GizmoFrame
    {
        XMMATRIX viewProjection;
        XMVECTOR center; //오브젝트 월드 위치
        XMVECTOR axes[3]; //로컬 X / Y / Z 축의 월드 방향 (단위 벡터)
        XMVECTOR toCamera; //오브젝트에서 카메라로 향하는 방향 (단위 벡터)
        float length; //화면에서 HandlePixels로 보이는 월드 길이
        EditorContext::ViewportState view;
    };

    /// <summary>
    /// 월드 좌표를 클라이언트 픽셀 좌표로 바꾼다. 카메라 뒤쪽이면 false
    /// </summary>
    /// <param name="frame">이번 프레임 기즈모 값</param>
    /// <param name="point">변환할 월드 좌표</param>
    /// <param name="out">결과 픽셀 좌표를 받을 변수</param>
    /// <returns></returns>
    bool ToScreen(const GizmoFrame& frame, FXMVECTOR point, ImVec2& out)
    {
        XMFLOAT4 clip;
        XMStoreFloat4(&clip, XMVector4Transform(XMVectorSetW(point, 1.0f), frame.viewProjection));
        if (clip.w < 1e3f) return false;

        out.x = frame.view.x + (clip.x / clip.w * 0.5f + 0.5f) * frame.view.width;
        out.y = frame.view.y + (0.5f - clip.y / clip.w * 0.5f) * frame.view.height;
        return true;
    }

    /// <summary>
    /// 기즈모 위치 / 축 / 크기를 계산한다. Scene 창이 안 보이거나 오브젝트가 카메라 뒤에 있으면 false
    /// 축 방향은 로컬 회전을 부모 쪽으로 곱해 구한다 (행렬 분해와 달리 크기가 0이어도 안전하다)
    /// </summary>
    /// <param name="context">카메라와 Scene 창 상태를 가진 에디터 상태</param>
    /// <param name="transform">기즈모를 붙일 Transform</param>
    /// <param name="frame">계산 결과를 받을 변수</param>
    /// <returns></returns>
    bool BuildFrame(EditorContext& context, const Transform& transform, GizmoFrame& frame)
    {
        frame.view = context.GetSceneView();
        if (frame.view.width < 1.0f || frame.view.height < 1.0f) return false;

        const Camera& camera = context.GetCamera().GetCamera();
        const XMFLOAT3 position = transform.GetPosition();
        frame.center = XMLoadFloat3(&position);

        const float depth = XMVectorGetZ(XMVector3TransformCoord(frame.center, 
            camera.GetViewMatrix()));
        if (depth <= camera.GetNearZ()) return false;

        frame.viewProjection = XMMatrixMultiply(camera.GetViewMatrix(),
            camera.GetProjectionMatrix());
        frame.length = HandlePixels * 2.0f * depth * tanf(XMConvertToRadians(camera.GetFOV()) * 0.5f) / frame.view.height;
        frame.toCamera = XMVector3Normalize(XMVectorSubtract(XMLoadFloat3(&context.GetCamera().GetPosition()), frame.center));

        XMVECTOR rotation = XMQuaternionIdentity();
        for (const Transform* t = &transform; t != nullptr; t = t->GetParent())
        {
            const XMFLOAT4 local = t->GetLocalRotation();
            rotation = XMQuaternionMultiply(rotation, XMLoadFloat4(&local));
        }

        frame.axes[0] = XMVector3Rotate(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotation);
        frame.axes[1] = XMVector3Rotate(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), rotation);
        frame.axes[2] = XMVector3Rotate(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
        return true;
    }

    /// <summary>
    /// 이동 / 크기 핸들 축의 화면 선분을 구한다. 시선과 거의 나란해 조작할 수 없는 축이면 false
    /// </summary>
    /// <param name="frame">이번 프레임 기즈모 값</param>
    /// <param name="axis">축 번호(0: X, 1: Y, 2: Z)</param>
    /// <param name="start">기즈모 중심의 픽셀 좌표를 받을 변수</param>
    /// <param name="end">축 끝의 픽셀 좌표를 받을 변수</param>
    bool GetAxisSegment(const GizmoFrame& frame, int axis, ImVec2& start, ImVec2& end)
    {
        if (ToScreen(frame, frame.center, start) == false) return false;
        if (ToScreen(frame, XMVectorAdd(frame.center, XMVectorScale(frame.axes[axis], frame.length)), end) == false) return false;
        //hypotf: 인자 x, y의 제곱합의 제곱근을 중간 오버플로·언더플로 없이 계산해 float를 반환해주는  cmath 내장 함수 
        return hypotf(end.x - start.x, end.y - start.y) >= MinAxisPixels;
    }

    /// <summary>
    /// 회전 고리의 index번째 화면 선분을 구한다. 카메라 반대쪽(뒤쪽 절반)이면 false
    /// start에서 end로 가는 방향이 그 축의 + 최전 방향이다
    /// </summary>
    /// <param name="frame">이번 프레임 기즈모 값</param>
    /// <param name="axis">회전 축 번호(0: X, 1: Y, 2: Z)</param>
    /// <param name="index">선분 번호 (0부터 RingSegments - 1까지)</param>
    /// <param name="start">선분 시작의 픽셀 좌표를 받을 변수</param>
    /// <param name="end">선분 끝의 픽셀 좌표를 받을 변수</param>
    bool GetRingSegment(const GizmoFrame& frame, int axis, int index, ImVec2& start, ImVec2& end)
    {
        ImVec2* const outputs[2] = { &start, &end };
        for (int i = 0; i < 2; i++)
        {
            const float angle = XM_2PI * static_cast<float>(index + i) / RingSegments;
            const XMVECTOR direction = XMVectorAdd(
                XMVectorScale(frame.axes[(axis + 1) % 3], cosf(angle)),
                XMVectorScale(frame.axes[(axis + 2) % 3], sinf(angle)));

            // 0보다 조금 작은 값까지 허용해, 고리를 정면에서 볼 때 절반이 깜빡이지 않게 한다
            if (XMVectorGetX(XMVector3Dot(direction, frame.toCamera)) < -0.1f) return false;
            if (ToScreen(frame, XMVectorAdd(frame.center, XMVectorScale(direction, frame.length)), *outputs[i]) == false) return false;
        }

        return true;
    }

    /// <summary>
    /// 점과 선분 사이의 최단 거리(픽셀)
    /// </summary>
    /// <param name="point">기준 점</param>
    /// <param name="start">선분 시작</param>
    /// <param name="end">선분 끝</param>
    float DistanceToSegment(const XMFLOAT2& point, const ImVec2& start, const ImVec2& end)
    {
        const float dx = end.x - start.x;
        const float dy = end.y - start.y;
        const float lengthSqr = dx * dx + dy * dy;
        float t = 0.0f;
        if (lengthSqr > 0.0f)
        {
            t = (std::max)(0.0f, (std::min)(1.0f, ((point.x - start.x) * dx + (point.y - 
                start.y) * dy) / lengthSqr));
            return hypotf(point.x - (start.x + dx * t), point.y - (start.y + dy * t));
        }
    }

    /// <summary>
    /// 마우스에서 가장 가까운 핸들 번호를 찾는다. PickPixels 안에 없으면 NoHandle
    /// </summary>
    /// <param name="frame">이번 프레임 기즈모 값</param>
    /// <param name="mode">현재 핸들 종류</param>
    /// <param name="mouse">마우스 픽셀 좌표</param>
    /// <param name="direction">드래그할 때 값이 커지는 화면 방향(단위 벡터)을 받을 변수</param>
    int HitTest(const GizmoFrame& frame, TransformGizmo::Mode mode, const XMFLOAT2& mouse, XMFLOAT2& direction)
    {
        ImVec2 start, end;

        if (mode == TransformGizmo::Mode::Scale && ToScreen(frame, frame.center, start) &&
            hypotf(mouse.x - start.x, mouse.y - start.y) <= PickPixels)
        {
            direction = XMFLOAT2(0.7071f, -0.7071f); //오른쪽 위로 끌면 커짐
            return UniformHandle;
        }

        int best = NoHandle;
        float bestDistance = PickPixels;
        const bool isRotate = (mode == TransformGizmo::Mode::Rotate);
        const int segmentCount = isRotate ? RingSegments : 1;

        for (int axis = 0; axis < 3; axis++)
        {
            for (int i = 0; i < segmentCount; i++)
            {
                const bool visible = isRotate ? GetRingSegment(frame, axis, i, start, end) :
                    GetAxisSegment(frame, axis, start, end);
                if (visible == false) continue;

                const float length = hypotf(end.x - start.x, end.y - start.y);
                const float distance = DistanceToSegment(mouse, start, end);
                if (distance > bestDistance || length < 1e-3f) continue;

                best = axis;
                bestDistance = distance;
                direction = XMFLOAT2((end.x - start.x) / length, (end.y - start.y) / length);
            }
        }

        return best;
    }

    /// <summary>
    /// 마우스 반직선과 가장 가까운 축 위의 점을 origin부터의 거리로 구한다
    /// 축과 시선이 나란하거나, 그 점이 카메라 뒤 / 원평면 밖이면 값이 튀므로 false
    /// </summary>
    /// <param name="context">카메라와 Scene 창 상태를 가진 에디터 상태</param>
    /// <param name="mouse">마우스 픽셀 좌표</param>
    /// <param name="origin">축의 시작점(월드)</param>
    /// <param name="axis">축 방향(월드, 단위 벡터)</param>
    /// <param name="outDistance">축 위 거리를 받을 변수</param>
    bool GetDistanceOnAxis(EditorContext& context, const XMFLOAT2& mouse, const XMFLOAT3& origin, const XMFLOAT3& axis, float& outDistance)
    {
        const EditorContext::ViewportState& view = context.GetSceneView();
        const Camera& camera = context.GetCamera().GetCamera();
        if (view.width < 1.0f || view.height < 1.0f) return false;

        const Ray ray = camera.ScreenPointToRay(mouse.x - view.x, mouse.y - view.y, view.width, view.height);
        const XMVECTOR a = XMLoadFloat3(&axis);
        const XMVECTOR d = XMLoadFloat3(&ray.direction);
        const XMVECTOR w = XMVectorSubtract(XMLoadFloat3(&origin), XMLoadFloat3(&ray.origin));

        const float ad = XMVectorGetX(XMVector3Dot(a, d));
        const float aw = XMVectorGetX(XMVector3Dot(a, w));
        const float dw = XMVectorGetX(XMVector3Dot(d, w));
        const float denominator = 1.0f - ad * ad;
        if (denominator < 1e-4f) return false;

        const float distance = (ad * dw - aw) / denominator;
        const float rayDistance = ad * distance + dw;
        if (rayDistance <= 0.0f || rayDistance > camera.GetFarZ()) return false;

        outDistance = distance;
        return true;
    }
}

/// <summary>
/// 드래그 중이면 버튼을 뗄 때까지 Transform을 갱신하고, 아니면 마우스 아래 핸들을 찾아 클릭 시 드래그를 시작한다
/// 드래그는 Scene 창 밖을 나가도 유지된다. Alt / 우클릭 / 휠클릭은 카메라 조작이므로 새로 잡지 않는다
/// </summary>
/// <param name="context">선택 오브젝트, 에디터 카메라, Scene 창 상태를 가진 에디터 상태</param>
bool TransformGizmo::Update(EditorContext& context)
{
    InputManager* input = InputManager::GetInstance();
    GameObject* selected = context.GetSelected();
    const XMFLOAT2 mouse(static_cast<float>(input->GetMouseX()), static_cast<float>(input->GetMouseY()));

    if (m_isDragging)
    {
        if (selected != nullptr && selected->GetId() == m_targetId && input->IsKeyPressed(VK_LBUTTON))
        {
            ApplyDrag(context, *selected->GetTransform(), mouse);
            return true;
        }
        m_isDragging = false;
    }

    m_activeHandle = NoHandle;
    if (selected == nullptr || context.GetSceneView().hovered == false) return false;
    if (input->IsKeyPressed(VK_MENU) || input->IsKeyPressed(VK_RBUTTON) || input->IsKeyPressed(VK_MBUTTON)) return false;

    Transform* transform = selected->GetTransform();
    GizmoFrame frame;
    if (BuildFrame(context, *transform, frame) == false) return false;

    m_activeHandle = HitTest(frame, m_mode, mouse, m_dragDirection);
    if (m_activeHandle == NoHandle) return false;
    if (input->IsKeyDown(VK_LBUTTON) == false) return true;

    m_targetId = selected->GetId();
    m_startMouse = mouse;
    m_startPosition = transform->GetPosition();
    m_startRotation = transform->GetLocalRotation();
    m_startScale = transform->GetLocalScale();
    m_isDragging = true;

    if (m_mode == Mode::Move)
    {
        XMStoreFloat3(&m_dragAxis, frame.axes[m_activeHandle]);
        m_isDragging = GetDistanceOnAxis(context, mouse, m_startPosition, m_dragAxis, m_startAxisDistance);
    }

    return true;
}

/// <summary>
/// X 빨강 / Y 초록 / Z 파랑으로 그리고, 마우스가 올라갔거나 잡고 있는 핸들은 노랑으로 강조한다
/// 이미 그린 Scene 창을 다시 열어(Begin) 이미지 위에 이어 그린다. 이름은 Scene 패널의 이름과 같아야 한다
/// </summary>
/// <param name="context">선택 오브젝트, 에디터 카메라, Scene 창 상태를 가진 에디터 상태</param>
void TransformGizmo::Draw(EditorContext& context)
{
    GameObject* selected = context.GetSelected();
    if (selected == nullptr) return;

    GizmoFrame frame;
    if (BuildFrame(context, *selected->GetTransform(), frame) == false) return;

    const ImU32 axisColors[3] = { IM_COL32(230, 70, 70, 255), IM_COL32(110, 210, 70, 255),
        IM_COL32(70, 130, 240, 255) };
    const ImU32 activeColor = IM_COL32(255, 220, 50, 255);
    const float boxHalf = 5.0f;

    if (ImGui::Begin("Scene"))
    {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->PushClipRect(ImVec2(frame.view.x, frame.view.y),
            ImVec2(frame.view.x + frame.view.width, frame.view.y + frame.view.height), true);

        ImVec2 start, end;
        for (int axis = 0; axis < 3; axis++)
        {
            const ImU32 color = (m_activeHandle == axis) ? activeColor : axisColors[axis];

            if (m_mode == Mode::Rotate)
            {
                for (int i = 0; i < RingSegments; i++)
                {
                    if (GetRingSegment(frame, axis, i, start, end))
                    {
                        drawList->AddLine(start, end, color, 2.5f);
                    }
                    continue;
                }
            }

            if (GetAxisSegment(frame, axis, start, end) == false) continue;
            drawList->AddLine(start, end, color, 3.0f);

            if (m_mode == Mode::Move)
            {
                const float length = hypotf(end.x - start.x, end.y - start.y);
                const float dx = (end.x - start.x) / length;
                const float dy = (end.y - start.y) / length;
                drawList->AddTriangleFilled(
                    ImVec2(end.x + dx * 14.0f, end.y + dy * 14.0f),
                    ImVec2(end.x - dy * 6.0f, end.y + dx * 6.0f),
                    ImVec2(end.x + dy * 6.0f, end.y - dx * 6.0f), color);
            }
            else
            {
                drawList->AddRectFilled(ImVec2(end.x - boxHalf, end.y - boxHalf), ImVec2(end.x + boxHalf, end.y + boxHalf), color);
            }
        }

        if (m_mode == Mode::Scale && ToScreen(frame, frame.center, start))
        {
            const ImU32 color = (m_activeHandle == UniformHandle) ? activeColor : IM_COL32(220, 220, 220, 255);
            drawList->AddRectFilled(ImVec2(start.x - boxHalf, start.y - boxHalf), ImVec2(start.x + boxHalf, start.y + boxHalf), color);
        }
        drawList->PopClipRect();
    }
    ImGui::End();
}

/// <summary>
/// 매번 시작 값에서 다시 계산하므로 오차가 쌓이지 않고, 마우스를 되돌리면 원래 값으로 돌아온다
/// Move: 잡은 지점이 마우슬글 따라오도록 축 위 거리 차이만큼 이동
/// Rotate: 고리의 접선 방향으로 끈 픽셀 / 반지름 픽셀 = 회전각(라디안)
/// Scale: 핸들 길이만큼 끌면 두배
/// </summary>
/// <param name="context">에디터 카메라와 Scene 창 상태를 가진 에디터 상태</param>
/// <param name="transform">드래그 중인 오브젝트의 Transform</param>
/// <param name="mouse">현재 마우스 위치 (클라이언트 픽셀 좌표)</param>
void TransformGizmo::ApplyDrag(EditorContext& context, Transform& transform, const XMFLOAT2& mouse) const
{
    const float amount = ((mouse.x - m_startMouse.x) * m_dragDirection.x + (mouse.y - m_startMouse.y) * m_dragDirection.y) / HandlePixels;

    switch (m_mode)
    {
    case Mode::Move:
    {
        float distance = 0.0f;
        if (GetDistanceOnAxis(context, mouse, m_startPosition, m_dragAxis, distance) == false) return;

        const float move = distance - m_startAxisDistance;
        transform.SetPosition(XMFLOAT3(
            m_startPosition.x + m_dragAxis.x * move,
            m_startPosition.y + m_dragAxis.y * move,
            m_startPosition.z + m_dragAxis.z * move));
        break;
    }
    case Mode::Rotate:
    {
        const XMVECTOR axis = XMVectorSet(
            m_activeHandle == 0 ? 1.0f : 0.0f, //x
            m_activeHandle == 1 ? 1.0f : 0.0f, //y
            m_activeHandle == 2 ? 1.0f : 0.0f , 0.0f); //z, w

        const XMVECTOR rotation = XMQuaternionMultiply(XMQuaternionRotationNormal(axis, amount), XMLoadFloat4(&m_startRotation));

        XMFLOAT4 result;
        XMStoreFloat4(&result, XMQuaternionNormalize(rotation));
        transform.SetLocalRotation(result);
        break;
    }
    case Mode::Scale:
    {
        const float factor = (std::max)(MinScaleFactor, 1.0f + amount);
        XMFLOAT3 scale = m_startScale;
        if (m_activeHandle == 0 || m_activeHandle == UniformHandle)
        {
            scale.x *= factor;
        }
        if (m_activeHandle == 1 || m_activeHandle == UniformHandle)
        {
            scale.y *= factor;
        }
        if (m_activeHandle == 2 || m_activeHandle == UniformHandle)
        {
            scale.z *= factor;
        }
        transform.SetLocalScale(scale);
        break;
    }
    }
}
