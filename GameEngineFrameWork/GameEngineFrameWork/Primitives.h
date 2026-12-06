#pragma once
#include"MeshData.h"

/// <summary>
/// 기본 도형 MeshData 생성 함수 모음. 순수 계산만 하며 그래픽스 API에 의존하지 않는다.
/// 크기 기본값은 Unity 기본 도형과 같다. (Cube 1, Sphere 지름 1, Plane 10x10)
/// </summary>
namespace Primitives
{
	/// <summary>
	/// 원점 중심, 한 변이 size인 정육면체. 면마다 정점을 따로 두어 법선이 각진다. (24 정점, 36 인덱스)
	/// </summary>
	MeshData CreateCube(float size = 1.0f);

	/// <summary>
	/// 원점 중심 UV 구. slices는 경도 분할 수, stacks는 위도 분할 수
	/// </summary>
	MeshData CreateSphere(float radius = 0.5f, uint32_t slices = 32, uint32_t stacks = 16);

	/// <summary>
	/// y = 0 평면 위의 위쪽(+Y)을 향하는 사각형
	/// </summary>
	MeshData CreatePlane(float width = 10.0f, float depth = 10.0f);
}
