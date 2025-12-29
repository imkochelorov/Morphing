#pragma once

#include "Entity.h"
#include "OpenGLContext.h"
#include "SceneRenderer.h"
#include "tiny_gltf.h"

#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <memory>
#include <vector>

class Camera;

struct Vertex {
	float position[3];
	float normal[3];
	float texCoord[2];

	float position2[3];
	float normal2[3];
};

struct Mesh {
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	int textureIndex = -1;
};

class ModelEntity : public Entity
{
public:
	ModelEntity(const std::string & name = "Model");
	~ModelEntity() override;

	bool loadFromGLTF(const QString & filePath);
    bool loadFromGLTF(const QString& basePath, const QString& targetPath);

	float getMorphFactor() const { return morphFactor_; }

	void setShaderProgram(std::shared_ptr<QOpenGLShaderProgram> program);

	void render(Camera * camera, const QVector3D & lightPos, const QVector3D & lightColor, const DirLight & dirLight, const SpotLight & spotLight,  OpenGLContextPtr context) override;

    void setMorphFactor(float factor);

	const std::vector<Mesh> & getMeshes() const { return meshes_; }
	bool isLoaded() const { return !meshes_.empty(); }

private:
	struct MorphMesh {
		std::vector<Vertex> vertices;
		std::vector<uint32_t> indices;
		int textureIndex = -1;
	};

	void setupMeshBuffers();
	void cleanupResources();

	std::shared_ptr<QOpenGLShaderProgram> shaderProgram_;
	std::vector<std::unique_ptr<QOpenGLTexture>> textures_;
	std::vector<Mesh> meshes_;


	std::vector<MorphMesh> morphMeshes_;
	float morphFactor_ = 0.0f;

	GLint morphFactorUniform_ = -1;
	bool needsBufferUpdate_;
	bool hasSecondModel_ = false;

	std::vector<std::unique_ptr<QOpenGLBuffer>> vbos_;
    std::vector<std::unique_ptr<QOpenGLBuffer>> morphVBOs_;
	std::vector<std::unique_ptr<QOpenGLBuffer>> ibos_;
	std::vector<std::unique_ptr<QOpenGLVertexArrayObject>> vaos_;


	GLint mvpUniform_ = -1;
	GLint modelUniform_ = -1;
	GLint normalMatrixUniform_ = -1;
	GLint lightPosUniform_ = -1;
	GLint viewPosUniform_ = -1;
	GLint lightColorUniform_ = -1;

	GLint dirLightDirection_ = -1;
	GLint dirLightAmbient_ = -1;
	GLint dirLightDiffuse_ = -1;
	GLint dirLightSpecular_ = -1;
	GLint dirLightUse_ = -1;

	GLint spotLightPosition_ = -1;
	GLint spotLightDirection_ = -1;
	GLint spotLightCutOff_ = -1;
	GLint spotLightOuterCutOff_ = -1;
	GLint spotLightDiffuse_ = -1;
	GLint spotLightSpecular_ = -1;
	GLint spotLightConstant_ = -1;
	GLint spotLightLinear_ = -1;
	GLint spotLightQuadratic_ = -1;
	GLint spotLightUse_ = -1;
};