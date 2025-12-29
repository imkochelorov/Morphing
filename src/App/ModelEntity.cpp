#include "ModelEntity.h"
#include "Camera.h"
#include "SceneRenderer.h"

#include <QImage>
#include <QOpenGLFunctions>
#include <qfileinfo.h>
#include <tinygltf/tiny_gltf.h>

namespace
{
    bool loadTinyGltfModelFromQtResource(const QString& filePath, tinygltf::Model& outModel)
    {
        QFile f(filePath);
        if (!f.open(QIODevice::ReadOnly))
            return false;

        const QByteArray data = f.readAll();
        if (data.isEmpty())
            return false;

        tinygltf::TinyGLTF loader;
        std::string err, warn;

        const bool ok = loader.LoadBinaryFromMemory(
            &outModel, &err, &warn,
            reinterpret_cast<const unsigned char*>(data.constData()),
            static_cast<unsigned int>(data.size())
        );

        if (!warn.empty())
            qDebug() << "TinyGLTF warn:" << warn.c_str();

        if (!ok)
        {
            qDebug() << "TinyGLTF err:" << err.c_str();
            return false;
        }
        return true;
    }

    bool readAccessorVec3Float(const tinygltf::Model& model, int accessorIndex, std::vector<QVector3D>& out)
    {
        if (accessorIndex < 0 || accessorIndex >= static_cast<int>(model.accessors.size()))
            return false;

        const auto& acc = model.accessors[accessorIndex];
        if (acc.type != TINYGLTF_TYPE_VEC3 || acc.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
            return false;

        const auto& view   = model.bufferViews[acc.bufferView];
        const auto& buffer = model.buffers[view.buffer];

        const size_t stride = view.byteStride ? view.byteStride : sizeof(float) * 3;
        const unsigned char* base =
            buffer.data.data() + view.byteOffset + acc.byteOffset;

        out.resize(acc.count);
        for (size_t i = 0; i < acc.count; ++i)
        {
            const float* f = reinterpret_cast<const float*>(base + stride * i);
            out[i] = QVector3D(f[0], f[1], f[2]);
        }
        return true;
    }

    bool readAccessorVec2Float(const tinygltf::Model& model, int accessorIndex, std::vector<QVector2D>& out)
    {
        if (accessorIndex < 0 || accessorIndex >= static_cast<int>(model.accessors.size()))
            return false;

        const auto& acc = model.accessors[accessorIndex];
        if (acc.type != TINYGLTF_TYPE_VEC2 || acc.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
            return false;

        const auto& view   = model.bufferViews[acc.bufferView];
        const auto& buffer = model.buffers[view.buffer];

        const size_t stride = view.byteStride ? view.byteStride : sizeof(float) * 2;
        const unsigned char* base =
            buffer.data.data() + view.byteOffset + acc.byteOffset;

        out.resize(acc.count);
        for (size_t i = 0; i < acc.count; ++i)
        {
            const float* f = reinterpret_cast<const float*>(base + stride * i);
            out[i] = QVector2D(f[0], f[1]);
        }
        return true;
    }

	struct Aabb {
    QVector3D min{ std::numeric_limits<float>::max(),
                  std::numeric_limits<float>::max(),
                  std::numeric_limits<float>::max() };
    QVector3D max{ -std::numeric_limits<float>::max(),
                  -std::numeric_limits<float>::max(),
                  -std::numeric_limits<float>::max() };

    void expand(const QVector3D& p) {
        min.setX(std::min(min.x(), p.x()));
        min.setY(std::min(min.y(), p.y()));
        min.setZ(std::min(min.z(), p.z()));
        max.setX(std::max(max.x(), p.x()));
        max.setY(std::max(max.y(), p.y()));
        max.setZ(std::max(max.z(), p.z()));
    }

    QVector3D center() const
    {
	    return (min + max) * 0.5f;
    }
    QVector3D size() const
    {
	    return (max - min);
    }
    float maxExtent() const {
        auto s = size();
        return std::max({s.x(), s.y(), s.z()});
    }
};

struct Triangle {
    QVector3D a,b,c;
    QVector3D na,nb,nc;
};

Aabb computeAabbBase(const std::vector<Mesh>& meshes) {
    Aabb aabb;
    for (const auto& m : meshes) {
        for (const auto& v : m.vertices) {
            aabb.expand(QVector3D(v.position[0], v.position[1], v.position[2]));
        }
    }
    return aabb;
}

Aabb computeAabbTarget(const std::vector<Triangle>& tris) {
    Aabb aabb;
    for (const auto& t : tris) {
        aabb.expand(t.a); aabb.expand(t.b); aabb.expand(t.c);
    }
    return aabb;
}

void alignTargetToBase(std::vector<Triangle>& tris, const Aabb& base, const Aabb& target) {
    const float baseE   = base.maxExtent();
    const float targetE = target.maxExtent();
    if (baseE <= 1e-8f || targetE <= 1e-8f) return;

    const float s = baseE / targetE;
    const QVector3D tc = target.center();
    const QVector3D bc = base.center();
    const QVector3D t = bc - s * tc;

    for (auto& tri : tris) {
        tri.a = s * tri.a + t;
        tri.b = s * tri.b + t;
        tri.c = s * tri.c + t;
    }
}

QVector3D closestPointOnTriangle(
    const QVector3D& p,
    const QVector3D& a,
    const QVector3D& b,
    const QVector3D& c,
    float& u, float& v, float& w)
{
    const QVector3D ab = b - a;
    const QVector3D ac = c - a;
    const QVector3D ap = p - a;

    const float d1 = QVector3D::dotProduct(ab, ap);
    const float d2 = QVector3D::dotProduct(ac, ap);
    if (d1 <= 0.0f && d2 <= 0.0f) { u=1; v=0; w=0; return a; }

    const QVector3D bp = p - b;
    const float d3 = QVector3D::dotProduct(ab, bp);
    const float d4 = QVector3D::dotProduct(ac, bp);
    if (d3 >= 0.0f && d4 <= d3) { u=0; v=1; w=0; return b; }

    const float vc = d1*d4 - d3*d2;
    if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
        const float t = d1 / (d1 - d3);
        u = 1.0f - t; v = t; w = 0.0f;
        return a + t * ab;
    }

    const QVector3D cp = p - c;
    const float d5 = QVector3D::dotProduct(ab, cp);
    const float d6 = QVector3D::dotProduct(ac, cp);
    if (d6 >= 0.0f && d5 <= d6) { u=0; v=0; w=1; return c; }

    const float vb = d5*d2 - d1*d6;
    if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
        const float t = d2 / (d2 - d6);
        u = 1.0f - t; v = 0.0f; w = t;
        return a + t * ac;
    }

    const float va = d3*d6 - d5*d4;
    if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
        const float t = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        u = 0.0f; v = 1.0f - t; w = t;
        return b + t * (c - b);
    }

    const float denom = 1.0f / (va + vb + vc);
    v = vb * denom;
    w = vc * denom;
    u = 1.0f - v - w;
    return a + ab * v + ac * w;
}

void fillMorphTargetByClosestPointOnSurface(
    std::vector<Vertex>& baseVerts,
    const std::vector<Triangle>& targetTris)
{
    if (baseVerts.empty() || targetTris.empty())
        return;

    for (auto& vtx : baseVerts) {
        const QVector3D p(vtx.position[0], vtx.position[1], vtx.position[2]);

        float bestD2 = std::numeric_limits<float>::max();
        QVector3D bestPos;
        QVector3D bestNrm(0,1,0);

        for (const auto& tri : targetTris) {
            float u,v,w;
            const QVector3D q = closestPointOnTriangle(p, tri.a, tri.b, tri.c, u,v,w);
            const float d2 = (p - q).lengthSquared();
            if (d2 < bestD2) {
                bestD2 = d2;
                bestPos = q;

                QVector3D n = u*tri.na + v*tri.nb + w*tri.nc;
                if (n.lengthSquared() < 1e-10f) n = QVector3D(0,1,0);
                bestNrm = n.normalized();
            }
        }

        vtx.position2[0] = bestPos.x();
        vtx.position2[1] = bestPos.y();
        vtx.position2[2] = bestPos.z();

        vtx.normal2[0] = bestNrm.x();
        vtx.normal2[1] = bestNrm.y();
        vtx.normal2[2] = bestNrm.z();
    }
}

bool readIndicesU32(const tinygltf::Model& model, int accessorIndex, std::vector<uint32_t>& out)
{
    if (accessorIndex < 0 || accessorIndex >= (int)model.accessors.size())
        return false;

    const auto& acc = model.accessors[accessorIndex];
    const auto& view = model.bufferViews[acc.bufferView];
    const auto& buf  = model.buffers[view.buffer];

    const unsigned char* base = buf.data.data() + view.byteOffset + acc.byteOffset;

    out.resize(acc.count);

    switch (acc.componentType)
    {
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE: {
            auto p = reinterpret_cast<const uint8_t*>(base);
            for (size_t i=0;i<acc.count;++i) out[i] = p[i];
            return true;
        }
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: {
            auto p = reinterpret_cast<const uint16_t*>(base);
            for (size_t i=0;i<acc.count;++i) out[i] = p[i];
            return true;
        }
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT: {
            auto p = reinterpret_cast<const uint32_t*>(base);
            for (size_t i=0;i<acc.count;++i) out[i] = p[i];
            return true;
        }
        default:
            return false;
    }
}

void collectTargetTriangles(const tinygltf::Model& m, std::vector<Triangle>& out)
{
    out.clear();

    for (const auto& mesh : m.meshes)
    {
        for (const auto& prim : mesh.primitives)
        {
            if (prim.mode != TINYGLTF_MODE_TRIANGLES && prim.mode != -1)
                continue;

            auto itPos = prim.attributes.find("POSITION");
            if (itPos == prim.attributes.end())
                continue;

            std::vector<QVector3D> pos, nrm;
            if (!readAccessorVec3Float(m, itPos->second, pos))
                continue;

            auto itNrm = prim.attributes.find("NORMAL");
            if (itNrm != prim.attributes.end())
                readAccessorVec3Float(m, itNrm->second, nrm);

            if (nrm.size() != pos.size())
                nrm.assign(pos.size(), QVector3D(0,1,0));

            std::vector<uint32_t> idx;
            if (prim.indices >= 0) {
                if (!readIndicesU32(m, prim.indices, idx))
                    continue;
            } else {
                idx.resize(pos.size());
                for (uint32_t i=0;i<(uint32_t)pos.size();++i) idx[i]=i;
            }

            const size_t triCount = idx.size() / 3;
            out.reserve(out.size() + triCount);

            for (size_t t = 0; t < triCount; ++t)
            {
                const uint32_t i0 = idx[t*3 + 0];
                const uint32_t i1 = idx[t*3 + 1];
                const uint32_t i2 = idx[t*3 + 2];

                if (i0 >= pos.size() || i1 >= pos.size() || i2 >= pos.size())
                    continue;

                Triangle tri;
                tri.a  = pos[i0]; tri.b  = pos[i1]; tri.c  = pos[i2];
                tri.na = nrm[i0]; tri.nb = nrm[i1]; tri.nc = nrm[i2];

                out.push_back(tri);
            }
        }
    }
}

}


ModelEntity::ModelEntity(const std::string & name)
	: Entity(name)
{
}

ModelEntity::~ModelEntity()
{
	cleanupResources();
}

bool ModelEntity::loadFromGLTF(const QString& basePath)
{
    return loadFromGLTF(basePath, QString());
}

bool ModelEntity::loadFromGLTF(const QString& basePath, const QString& targetPath)
{
    cleanupResources();

    tinygltf::Model baseModel;
    if (!loadTinyGltfModelFromQtResource(basePath, baseModel))
        return false;

    for (const auto& texture : baseModel.textures)
    {
        if (texture.source >= 0 && texture.source < static_cast<int>(baseModel.images.size()))
        {
            const auto& image = baseModel.images[texture.source];

			QImage qimg;
			if (image.component == 3)
			{
				qimg = QImage(image.image.data(), image.width, image.height, QImage::Format_RGB888);
			}
			else if (image.component == 4)
			{
				qimg = QImage(image.image.data(), image.width, image.height, QImage::Format_RGBA8888);
			}

			auto tex = std::make_unique<QOpenGLTexture>(qimg);
			tex->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear, QOpenGLTexture::Linear);
			tex->setWrapMode(QOpenGLTexture::Repeat);
			tex->generateMipMaps();

			textures_.push_back(std::move(tex));
		}
	}

    for (const auto& mesh : baseModel.meshes)
    {
        for (const auto& prim : mesh.primitives)
        {
            Mesh meshData;

            auto itPos = prim.attributes.find("POSITION");
            if (itPos == prim.attributes.end())
                continue;

            std::vector<QVector3D> positions;
            if (!readAccessorVec3Float(baseModel, itPos->second, positions))
                continue;

            meshData.vertices.resize(positions.size());
            for (size_t i = 0; i < positions.size(); ++i)
            {
                const auto& p = positions[i];
                meshData.vertices[i].position[0] = p.x();
                meshData.vertices[i].position[1] = p.y();
                meshData.vertices[i].position[2] = p.z();
            }

            std::vector<QVector3D> normals;
            auto itNrm = prim.attributes.find("NORMAL");
            if (itNrm != prim.attributes.end())
                readAccessorVec3Float(baseModel, itNrm->second, normals);

            if (normals.size() != meshData.vertices.size())
                normals.assign(meshData.vertices.size(), QVector3D(0, 1, 0));

            for (size_t i = 0; i < meshData.vertices.size(); ++i)
            {
                const auto& n = normals[i];
                meshData.vertices[i].normal[0] = n.x();
                meshData.vertices[i].normal[1] = n.y();
                meshData.vertices[i].normal[2] = n.z();
            }

            std::vector<QVector2D> uvs;
            auto itUv = prim.attributes.find("TEXCOORD_0");
            if (itUv != prim.attributes.end())
                readAccessorVec2Float(baseModel, itUv->second, uvs);

            if (uvs.size() != meshData.vertices.size())
                uvs.assign(meshData.vertices.size(), QVector2D(0, 0));

            for (size_t i = 0; i < meshData.vertices.size(); ++i)
            {
                const auto& uv = uvs[i];
                meshData.vertices[i].texCoord[0] = uv.x();
                meshData.vertices[i].texCoord[1] = uv.y();
            }

            if (prim.indices >= 0)
            {
                const auto& acc = baseModel.accessors[prim.indices];
                const auto& view = baseModel.bufferViews[acc.bufferView];
                const auto& buffer = baseModel.buffers[view.buffer];

                const unsigned char* basePtr =
                    buffer.data.data() + view.byteOffset + acc.byteOffset;

                meshData.indices.resize(acc.count);

                if (acc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
                {
                    const uint16_t* idx = reinterpret_cast<const uint16_t*>(basePtr);
                    for (size_t i = 0; i < acc.count; ++i) meshData.indices[i] = idx[i];
                }
                else if (acc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
                {
                    const uint32_t* idx = reinterpret_cast<const uint32_t*>(basePtr);
                    for (size_t i = 0; i < acc.count; ++i) meshData.indices[i] = idx[i];
                }
                else if (acc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE)
                {
                    const uint8_t* idx = reinterpret_cast<const uint8_t*>(basePtr);
                    for (size_t i = 0; i < acc.count; ++i) meshData.indices[i] = idx[i];
                }
            }

            if (prim.material >= 0 && prim.material < static_cast<int>(baseModel.materials.size()))
            {
                const auto& mat = baseModel.materials[prim.material];
                if (mat.pbrMetallicRoughness.baseColorTexture.index >= 0)
                    meshData.textureIndex = mat.pbrMetallicRoughness.baseColorTexture.index;
            }

            for (auto& v : meshData.vertices)
            {
                v.position2[0] = v.position[0];
                v.position2[1] = v.position[1];
                v.position2[2] = v.position[2];

                v.normal2[0] = v.normal[0];
                v.normal2[1] = v.normal[1];
                v.normal2[2] = v.normal[2];
            }

            meshes_.push_back(std::move(meshData));
        }
    }
	for (auto& mesh : meshes_) {
		for (auto& v : mesh.vertices) {
			v.position2[0] = v.position[0];
			v.position2[1] = v.position[1];
			v.position2[2] = v.position[2];
			v.normal2[0] = v.normal[0];
			v.normal2[1] = v.normal[1];
			v.normal2[2] = v.normal[2];
		}
	}

	if (!targetPath.isEmpty())
	{
		tinygltf::Model targetModel;
		if (!loadTinyGltfModelFromQtResource(targetPath, targetModel))
			return false;

		std::vector<Triangle> tris;
		collectTargetTriangles(targetModel, tris);

		if (!tris.empty())
		{
			const Aabb baseAabb   = computeAabbBase(meshes_);
			const Aabb targetAabb = computeAabbTarget(tris);

			alignTargetToBase(tris, baseAabb, targetAabb);
			for (auto& mesh : meshes_) {
				fillMorphTargetByClosestPointOnSurface(mesh.vertices, tris);
			}
		}
	}

	setupMeshBuffers();
	return true;
}

void ModelEntity::setShaderProgram(std::shared_ptr<QOpenGLShaderProgram> program)
{
	shaderProgram_ = program;

	if (program)
	{
		program->bind();
		mvpUniform_ = program->uniformLocation("mvp");
		modelUniform_ = program->uniformLocation("model");
		normalMatrixUniform_ = program->uniformLocation("normalMatrix");
		lightPosUniform_ = program->uniformLocation("lightPos");
		viewPosUniform_ = program->uniformLocation("viewPos");
		lightColorUniform_ = program->uniformLocation("lightColor");

		dirLightDirection_ = program->uniformLocation("dirLight.direction");
		dirLightAmbient_ = program->uniformLocation("dirLight.ambient");
		dirLightDiffuse_ = program->uniformLocation("dirLight.diffuse");
		dirLightSpecular_ = program->uniformLocation("dirLight.specular");
		dirLightUse_ = program->uniformLocation("dirLight.useLight");

		spotLightPosition_ = program->uniformLocation("spotLight.position");
		spotLightDirection_ = program->uniformLocation("spotLight.direction");
		spotLightCutOff_ = program->uniformLocation("spotLight.cutOff");
		spotLightOuterCutOff_ = program->uniformLocation("spotLight.outerCutOff");
		spotLightDiffuse_ = program->uniformLocation("spotLight.diffuse");
		spotLightSpecular_ = program->uniformLocation("spotLight.specular");
		spotLightConstant_ = program->uniformLocation("spotLight.constant");
		spotLightLinear_ = program->uniformLocation("spotLight.linear");
		spotLightQuadratic_ = program->uniformLocation("spotLight.quadratic");
		spotLightUse_ = program->uniformLocation("spotLight.useLight");

		morphFactorUniform_ = program->uniformLocation("morphFactor");

		program->release();
	}
}

void ModelEntity::render(Camera * camera, const QVector3D & lightPos, const QVector3D & lightColor, const DirLight & dirLight, const SpotLight & spotLight, OpenGLContextPtr context)
{
	if (!shaderProgram_ || !camera || !context || meshes_.empty())
		return;

	shaderProgram_->bind();

	const auto & transform = getTransform();
	const auto mvp = camera->getViewProjectionMatrix() * transform;
	const auto normalMatrix = transform.normalMatrix();

	if (mvpUniform_ >= 0)
		shaderProgram_->setUniformValue(mvpUniform_, mvp);
	if (modelUniform_ >= 0)
		shaderProgram_->setUniformValue(modelUniform_, transform);
	if (normalMatrixUniform_ >= 0)
		shaderProgram_->setUniformValue(normalMatrixUniform_, normalMatrix);
	if (lightPosUniform_ >= 0)
		shaderProgram_->setUniformValue(lightPosUniform_, lightPos);
	if (viewPosUniform_ >= 0)
		shaderProgram_->setUniformValue(viewPosUniform_, camera->getPosition());
	if (lightColorUniform_ >= 0)
		shaderProgram_->setUniformValue(lightColorUniform_, lightColor);

	if (dirLightDirection_ >= 0)
		shaderProgram_->setUniformValue(dirLightDirection_, dirLight.direction);
	if (dirLightAmbient_ >= 0)
		shaderProgram_->setUniformValue(dirLightAmbient_, dirLight.ambient);
	if (dirLightDiffuse_ >= 0)
		shaderProgram_->setUniformValue(dirLightDiffuse_, dirLight.diffuse);
	if (dirLightSpecular_ >= 0)
		shaderProgram_->setUniformValue(dirLightSpecular_, dirLight.specular);
	if (dirLightUse_ >= 0)
		shaderProgram_->setUniformValue(dirLightUse_, dirLight.useLight);

	if (spotLightPosition_ >= 0)
		shaderProgram_->setUniformValue(spotLightPosition_, spotLight.position);
	if (spotLightDirection_ >= 0)
		shaderProgram_->setUniformValue(spotLightDirection_, spotLight.direction);
	if (spotLightCutOff_ >= 0)
		shaderProgram_->setUniformValue(spotLightCutOff_, spotLight.cutOff);
	if (spotLightOuterCutOff_ >= 0)
		shaderProgram_->setUniformValue(spotLightOuterCutOff_, spotLight.outerCutOff);
	if (spotLightDiffuse_ >= 0)
		shaderProgram_->setUniformValue(spotLightDiffuse_, spotLight.diffuse);
	if (spotLightSpecular_ >= 0)
		shaderProgram_->setUniformValue(spotLightSpecular_, spotLight.specular);
	if (spotLightConstant_ >= 0)
		shaderProgram_->setUniformValue(spotLightConstant_, spotLight.constant);
	if (spotLightLinear_ >= 0)
		shaderProgram_->setUniformValue(spotLightLinear_, spotLight.linear);
	if (spotLightQuadratic_ >= 0)
		shaderProgram_->setUniformValue(spotLightQuadratic_, spotLight.quadratic);
	if (spotLightUse_ >= 0)
		shaderProgram_->setUniformValue(spotLightUse_, spotLight.useLight);

	if (morphFactorUniform_ >= 0)
		shaderProgram_->setUniformValue(morphFactorUniform_, morphFactor_);


	for (size_t i = 0; i < meshes_.size(); ++i)
	{
		const auto & mesh = meshes_[i];

		if (i < vaos_.size() && vaos_[i])
		{
			vaos_[i]->bind();

			if (mesh.textureIndex >= 0 && mesh.textureIndex < static_cast<int>(textures_.size()))
			{
				textures_[mesh.textureIndex]->bind(0);
			}

			context->functions()->glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()), GL_UNSIGNED_INT, nullptr);

			if (mesh.textureIndex >= 0 && mesh.textureIndex < static_cast<int>(textures_.size()))
			{
				textures_[mesh.textureIndex]->release();
			}

			vaos_[i]->release();
		}
	}

	shaderProgram_->release();
}

void ModelEntity::setupMeshBuffers()
{
	if (!shaderProgram_)
		return;

	for (const auto & mesh: meshes_)
	{
		auto vao = std::make_unique<QOpenGLVertexArrayObject>();
		vao->create();
		vao->bind();

		auto vbo = std::make_unique<QOpenGLBuffer>(QOpenGLBuffer::Type::VertexBuffer);
		vbo->create();
		vbo->bind();
		vbo->setUsagePattern(QOpenGLBuffer::StaticDraw);
		vbo->allocate(mesh.vertices.data(), static_cast<int>(mesh.vertices.size() * sizeof(Vertex)));

		auto ibo = std::make_unique<QOpenGLBuffer>(QOpenGLBuffer::Type::IndexBuffer);
		ibo->create();
		ibo->bind();
		ibo->setUsagePattern(QOpenGLBuffer::StaticDraw);
		ibo->allocate(mesh.indices.data(), static_cast<int>(mesh.indices.size() * sizeof(uint32_t)));

		shaderProgram_->bind();

		shaderProgram_->enableAttributeArray(0);
		shaderProgram_->setAttributeBuffer(0, GL_FLOAT, offsetof(Vertex, position), 3, sizeof(Vertex));

		shaderProgram_->enableAttributeArray(1);
		shaderProgram_->setAttributeBuffer(1, GL_FLOAT, offsetof(Vertex, normal), 3, sizeof(Vertex));

		shaderProgram_->enableAttributeArray(2);
		shaderProgram_->setAttributeBuffer(2, GL_FLOAT, offsetof(Vertex, texCoord), 2, sizeof(Vertex));

		shaderProgram_->enableAttributeArray(3);
		shaderProgram_->setAttributeBuffer(3, GL_FLOAT, offsetof(Vertex, position2), 3, sizeof(Vertex));

		shaderProgram_->enableAttributeArray(4);
		shaderProgram_->setAttributeBuffer(4, GL_FLOAT, offsetof(Vertex, normal2), 3, sizeof(Vertex));


		shaderProgram_->release();
		vao->release();

		vaos_.push_back(std::move(vao));
		vbos_.push_back(std::move(vbo));
		ibos_.push_back(std::move(ibo));
	}
}

void ModelEntity::cleanupResources()
{
	vaos_.clear();
	vbos_.clear();
	ibos_.clear();
	textures_.clear();
	meshes_.clear();
}

void ModelEntity::setMorphFactor(float f)
{
	morphFactor_ = f;
}