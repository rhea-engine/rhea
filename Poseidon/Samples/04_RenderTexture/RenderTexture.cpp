/* Copyright (c) 2019-2026 Meworla. MIT License; see LICENSE in the project root. */
#include "../SampleScene.h"
#include <Poseidon/Texture.h>

using namespace poseidon;
using namespace poseidon::samples;

class RenderTextureSample : public PoseidonApp {
public:
    void setup() override {
        m_preview = getViewport()->getWindow()->createViewport("preview", 0, 0, 512, 512);
        if (!m_preview->enableOffscreen(512, 512))
            throw std::runtime_error("Offscreen render target creation failed.");
        m_cube.init(getCore(), m_preview->getRenderContext("default"), createSampleShader("preview_cube", false));
        m_cube.setMesh(createCubeMesh(m_preview, m_cube.material.get(), true));
        m_display.init(getCore(), getContext(), createSampleShader("preview_display", true));
        m_texture = m_preview->getColorTexture();
        m_display.material->addTexture(m_texture);
        const float top = m_preview->isColorTextureYFlipped() ? 1.f : 0.f;
        SampleVertex vertices[] = {
            {{-1, 1, 0}, {1,1,1,1}, {0,top}},
            {{ 1, 1, 0}, {1,1,1,1}, {1,top}},
            {{ 1,-1, 0}, {1,1,1,1}, {1,1-top}},
            {{-1,-1, 0}, {1,1,1,1}, {0,1-top}},
        };
        const uint32_t indices[] = {0, 1, 2, 0, 2, 3};
        auto mesh = std::make_unique<Mesh>();
        mesh->setViewport(getViewport());
        mesh->setVertices(sizeof(SampleVertex), 4, vertices);
        mesh->setMesh(0, sizeof(uint32_t), 2, indices, m_display.material.get());
        m_display.setMesh(std::move(mesh));
        if (m_preview->resizeOffscreen(0, 0))
            throw std::runtime_error("Accepted invalid offscreen dimensions.");
    }
    void update(float delta) override {
        // Exercise replacement of the GPU attachment during the render loop.
        if (++m_frames == 2) resize(768, 384);
        if (m_frames == 120) resize(512, 512);
        m_rotation += delta;
        m_cube.setTransform(math::Matrix4::compose(math::Vector3::ZERO,
            math::Quaternion(m_rotation, math::Vector3::UNIT_Y), math::Vector3::UNIT_SCALE));
        const float aspect = float(m_preview->getWidth()) / m_preview->getHeight();
        m_cube.setCamera({0, 2, -6}, aspect);
        m_display.setTransform(math::Matrix4::compose(math::Vector3::ZERO,
            math::Quaternion::IDENTITY, {aspect, 1, 1}));
        m_display.setCamera({0, 0, -4}, float(getWidth()) / getHeight());
    }
private:
    void resize(int width, int height) {
        if (!m_preview->resizeOffscreen(width, height) ||
            m_preview->getColorTexture() != m_texture ||
            m_texture->get_texture()->getDesc().width != unsigned(width) ||
            m_texture->get_texture()->getDesc().height != unsigned(height))
            throw std::runtime_error("Offscreen resize failed.");
    }
    Viewport* m_preview = nullptr;
    Texture* m_texture = nullptr;
    SampleScene m_cube, m_display;
    float m_rotation = 0;
    int m_frames = 0;
};

int main(int argc, char** argv) {
    return runSample<RenderTextureSample>(argc, argv, "Poseidon 04: Render to Texture");
}
