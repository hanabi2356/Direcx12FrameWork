#pragma once
#include<memory>
#include<string>
#include<utility>
#include<vector>
#include"Common.h"

class Mesh;

/// <summary>
/// 이름으로 공유 메시를 보관하고 꺼내 쓰는 저장소
/// 같은 이름의 메시는 한 번만 만들어 여러 MeshRenderer가 공유한다.
/// 등록 순서를 유지하므로 에디터 목록(Inspector 드롭다운 등)에 그대로 쓸 수 있다.
/// </summary>
class MeshLibrary
{
public:
	/// <summary>
	/// 기본 도형(Cube, Sphere, Plane)을 만들어 등록한다.
	/// </summary>
	bool Initialize(ID3D12Device* device);

	/// <summary>
	/// 이름으로 메시를 등록한다. 같은 이름이 있으면 교체한다.
	/// </summary>
	void Add(const std::string& name, std::shared_ptr<Mesh> mesh);

	/// <summary>
	/// 이름으로 메시를 찾는다. 없으면 nullptr
	/// </summary>
	std::shared_ptr<Mesh> Get(const std::string& name) const;

	/// <summary>
	/// 메시 포인터로 등록 이름을 찾는다. 없으면 빈 문자열
	/// </summary>
	std::string FindName(const Mesh* mesh) const;

	/// <summary>
	/// 등록 순서대로 이름 목록을 반환한다.
	/// </summary>
	std::vector<std::string> GetNames() const;

	/// <summary>
	/// 보관 중인 메시를 모두 놓는다. (GPU 작업이 끝난 뒤 호출)
	/// </summary>
	void Clear() { m_meshes.clear(); }

private:
	std::vector<std::pair<std::string, std::shared_ptr<Mesh>>> m_meshes;
};
