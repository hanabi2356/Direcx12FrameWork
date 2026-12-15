# Direcx12FrameWork
Directx12를 이용한 게임 엔진 FrameWork

# 구현 예정사항

# 사용된 기술 레포트 (디잔인 패턴, 알고리즘 등등)

# 이슈 레포트
- Main Camera의 Position을 옮기면 Euler 회전 처럼 움직임 (해결)
  - 문제가 된 코드: `m_camera.SetLookAt(foward);`
  - 문제 이유: 방향만을 이용하여 카메라의 위치를 계산하면 보는 위치에 대한 정보가 forward만 들어가게 되면서 위치는 갱신되지만 보는 점에 대한 정보는 갱신이 안되면서 보는 곳은 고정된체 회전하는 것 처럼 보인것이다. 
  - 해결 방법:`m_camera.SetLookAt(XMVectorAdd(position, forward));`로 코드 수정
