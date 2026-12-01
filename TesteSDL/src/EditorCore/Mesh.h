#pragma once
#include "EditorCore/BaseMesh.h"

struct face {
	std::vector<int> vertices;
	glm::vec3 normal;
};

class Mesh : public BaseMesh {
public:
	Mesh(const std::string& name, glm::vec3 firstVertex = { 0.0f,0.0f,0.0f }, std::vector<glm::vec3> v = {});
	virtual ~Mesh() override;

	//virtual void BeginPlay();
	//virtual void EventTick(float deltaTime);
	//virtual void EventInput(SDL_Event* event);
	virtual nlohmann::json Serialize() override;
	virtual void Deserialize(nlohmann::json& j) override;

	virtual void addVertex(glm::vec3 newVertex) override;
	
	void addFace(const std::vector<int>& vertexIndices, glm::vec3 normal);
	void addNormal(glm::vec3 newNormal);

	inline std::vector<face>& GetFaces() { return m_Faces; }
	inline std::vector<glm::vec3>& GetNormals() { return m_Normals; }
	inline bool& GetAfectedByLights() { return m_AfectedByLights; }
	inline bool& GetUseZBuffer() { return m_UseZBuffer; }
	inline bool& GetUseBackFaceCulling() { return m_UseBackFaceCulling; }
	inline bool& GetUsePerspective() { return m_UsePerspective; }
	inline std::vector<glm::vec3>& GetVertexNormals() { return m_VertexNormals; }

	// do outro renderer
	inline SDL_GPUBuffer* GetGPUBuffer() const { return m_VertexBufferGPU; }
	inline void SetGPUBuffer(SDL_GPUBuffer* new_buffer) { m_VertexBufferGPU = new_buffer; }
	inline uint32_t& GetVertexCount() { return m_GpuVertexCount; }

private:
	std::vector<face> m_Faces = {}; // Faces da mesh
	std::vector<glm::vec3> m_Normals = {}; // os vetores normais dos vértices
	std::vector<glm::vec3> m_VertexNormals = {}; // os vetores normais dos vértices (pra usar no gouraud)

protected:
	// do outro renderer
	SDL_GPUBuffer* m_VertexBufferGPU = nullptr;
	uint32_t m_GpuVertexCount = 0;

	// Atributos personalizáveis
	bool m_AfectedByLights = true;
	bool m_UseZBuffer = true;
	bool m_UseBackFaceCulling = true;
	bool m_UsePerspective = false;
};
