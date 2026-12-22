# Direcx12FrameWork
Directx12를 이용한 게임 엔진 FrameWork

# 구현사항
- [x] DX12 기본 렌더링 (SwapChain / RTV / DSV / Root Signature / PSO)
- [x] 서브시스템 구조 (Engine + ISubsystem: Time / Input / Renderer / ImGui)
- [x] Scene / GameObject / Component / Transform (계층 구조, Dirty Flag)
- [x] 기본 메시 (Cube / Sphere / Plane) + MeshLibrary
- [x] 레이캐스트 픽킹 (AABB → 삼각형)
- [x] 에디터 UI: Hierarchy / Inspector / Scene 창 / Game 창
- [x] 에디터 카메라 (비행 / Pan / Orbit / Zoom)
- [x] RenderTexture로 카메라별 오프스크린 렌더링
- [x] CameraComponent (Main Camera를 GameObject로 관리)
- [x] 창 크기 변경 대응: Window에서 WM_SIZE 처리 → EngineGraphicsCore::OnResize 호출 (지금은 OnResize가 있어도 불리지 않음)
- [x] ImGui docking 브랜치로 교체해 창 도킹 지원
- [x] ImGui SRV 슬롯 관리: AllocateImGuiSrv가 인덱스를 늘리기만 하고 반납이 없음 → RenderTexture::Release 시 슬롯 반환(free list)


# 앞으로 할 일
## 1. 엔진 기반 (우선)
- [ ] 카메라 / RenderTexture 개수 제한(MaxCameraCount, MaxRenderTextureCount = 4)을 늘릴 수 있는 구조로 변경
- [ ] Material / Shader 분리: 지금은 MeshRenderer가 색만 가짐 → Material(셰이더 + 파라미터) 도입
- [ ] 텍스처 로딩 (WIC 또는 DDS) + ResourceManager로 리소스 공유 / 해제 관리
- [ ] 조명: Light 컴포넌트 (Directional → Point / Spot), 조명 상수 버퍼

## 2. 에디터 기능
- [ ] Transform 기즈모 (이동 / 회전 / 크기 핸들, W/E/R 단축키)
- [ ] 카메라 같은 메시 없는 오브젝트 표시와 픽킹 (아이콘 / 카메라 프러스텀 기즈모)
- [ ] Inspector "Add Component" 메뉴 (컴포넌트 등록 방식으로 바꿔 InspectorPanel 하드코딩 제거)
- [ ] Undo / Redo (EditorCommand를 되돌릴 수 있는 명령으로 확장)
- [ ] 편의 단축키: Ctrl+D 복제, F 선택 오브젝트로 포커스
- [ ] Game 창에 그릴 카메라가 없을 때 "No cameras rendering" 표시 (지금은 마지막 프레임이 남음)
- [ ] Camera.main처럼 메인 카메라를 자동으로 찾는 방식 (지금은 id를 FrameWorkMain에 고정)

## 3. 데이터 / 실행
- [ ] Scene 저장 / 불러오기 (JSON 직렬화)
- [ ] Play / Stop 모드 (재생 전 Scene 상태 저장 후 복원)

# 사용된 기술 레포트 (디잔인 패턴, 알고리즘 등등)

# 이슈 레포트
- 해결됨: Main Camera의 Position을 옮기면 Euler 회전처럼 움직임
  - 원인: SetLookAt에 방향(forward)을 넘겨 원점 근처 점을 바라봄 → 위치 + forward로 수정
- 해결됨: 카메라가 없는 오브젝트를 선택하면 Inspector에서 ImGui assert
  - 원인: DrawCamera 앞에서 return하면서 PopID / End가 호출되지 않음
- 정리 필요: Window의 m_widht 오타, EngineGraphicsCore.cpp:115의 오래된 주석("폰트만이면 1개로 충분"), MeshLibrary 초기화 실패 시 RenderTexture 해제 누락
