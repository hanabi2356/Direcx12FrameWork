#include "MeshLibrary.h"
#include "Mesh.h"
#include "Primitives.h"

/// <summary>
/// Primitives로 기본 도형 MeshData를 만들어 GPU 메시로 올리고 등록한다. 하나라도 실패하면 false
/// </summary>
bool MeshLibrary::Initialize(ID3D12Device* device)
{
	std::shared_ptr<Mesh> cube = Mesh::Create(device, Primitives::CreateCube());
	std::shared_ptr<Mesh> sphere = Mesh::Create(device, Primitives::CreateSphere());
	std::shared_ptr<Mesh> plane = Mesh::Create(device, Primitives::CreatePlane());
	if (cube == nullptr || sphere == nullptr || plane == nullptr) return false;

	Add("Cube", cube);
	Add("Sphere", sphere);
	Add("Plane", plane);
	return true;
}

/// <summary>
/// 같은 이름이 있으면 교체하고, 없으면 끝에 추가한다.
/// </summary>
void MeshLibrary::Add(const std::string& name, std::shared_ptr<Mesh> mesh)
{
	for (auto& entry : m_meshes)
	{
		if (entry.first == name)
		{
			entry.second = std::move(mesh);
			return;
		}
	}
	m_meshes.emplace_back(name, std::move(mesh));
}

/// <summary>
/// 이름이 일치하는 메시를 반환한다.
/// </summary>
std::shared_ptr<Mesh> MeshLibrary::Get(const std::string& name) const
{
	for (const auto& entry : m_meshes)
	{
		if (entry.first == name) return entry.second;
	}
	return nullptr;
}

/// <summary>
/// 포인터가 같은 메시의 이름을 반환한다.
/// </summary>
std::string MeshLibrary::FindName(const Mesh* mesh) const
{
	for (const auto& entry : m_meshes)
	{
		if (entry.second.get() == mesh) return entry.first;
	}
	return std::string();
}

/// <summary>
/// 등록된 이름을 순서대로 모은다.
/// </summary>
std::vector<std::string> MeshLibrary::GetNames() const
{
	std::vector<std::string> names;
	names.reserve(m_meshes.size());
	for (const auto& entry : m_meshes)
		names.push_back(entry.first);
	return names;
}
