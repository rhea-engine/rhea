/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <RheaPhysicsBulletDebug/BtDebugDraw.h>
#include <RheaPhysicsBulletDebug/BtWorldDebugDrawer.h>
#include <btBulletDynamicsCommon.h>
#include <Rhea/Application.h>
#include <Poseidon/Mesh.h>
#include <Poseidon/RenderQueue.h>
#include <Poseidon/FrameRenderer.h>
#include <Hippios/VertexBuffer.h>
#include <Poseidon/Shader.h>
#include <Poseidon/RenderContext.h>
#include <Poseidon/Material.h>
#include <Rhea/Components/MeshComponent.h>
#include <Rhea/DebugDraw/LineBatchMesh.h>
#include <Psio/Log.h>
#include <RheaPhysicsBullet/RheaPhysicsBulletService.h>

namespace rhea::physics::bullet::debug
{
	BulletDebugDraw::BulletDebugDraw(std::string name, std::string type_name) :
		m_drawer(),
		IPhysicsDebugDraw(name, type_name)
	{
	}

	void BulletDebugDraw::setup(rhea::Application* app)
	{
		rhea::IPhysicsDebugDraw::setup(app, {}, {});
		
		addComponentUnique<rhea::VisualComponent>("visual")->setVisible(false);
		rhea::MeshComponent* ownerLineMeshComp = addComponentUnique<rhea::MeshComponent>("mesh");
		m_line_mesh = simpleparser::Type::create<rhea::LineBatchMesh>("cube_line_mesh");
		m_line_mesh->setup(m_app, {}, {});
		addChild(m_line_mesh);
		ownerLineMeshComp->setMesh(m_line_mesh);
	}

	BulletDebugDraw::~BulletDebugDraw()
	{
	}

	void BulletDebugDraw::onFrame(float delta)
	{
		if (auto* vis = getComponent<VisualComponent>(); !vis || !vis->isVisible())
			return;

		const auto drawer = m_drawer.lock();
		if (!drawer)
			return;

		m_line_mesh->clearLines();

		float fact = 1.0f;
		for (const auto& line : drawer->lines) {
			const math::Vector4 color(line.color.x, line.color.y, line.color.z, 1.0f);
			m_line_mesh->addLine(line.p0, line.p1, color * fact);
		}

		m_line_mesh->update();

		// render triangles
		/*
		std::vector<hippios::vertex> t_vertices;
		std::vector<unsigned long> t_indices;
		for (auto t_it = m_drawer.lock()->triangles.begin(); t_it != m_drawer.lock()->triangles.end(); t_it++) {
			const Triangle& tri = *t_it;
			t_indices.push_back(t_vertices.size());
			t_vertices.push_back({ tri.p0.x, tri.p0.y, tri.p0.z, tri.color.x, tri.color.y, tri.color.z, 1.0 });
			t_indices.push_back(t_vertices.size());
			t_vertices.push_back({ tri.p1.x, tri.p1.y, tri.p1.z, tri.color.x, tri.color.y, tri.color.z, 1.0 });
			t_indices.push_back(t_vertices.size());
			t_vertices.push_back({ tri.p2.x, tri.p2.y, tri.p2.z, tri.color.x, tri.color.y, tri.color.z, 1.0 });
		}
		if (t_vertices.size() && m_num_faces) {
			m_mesh->setVertices(sizeof(hippios::vertex), t_vertices.size(), t_vertices.data());
			m_num_faces = t_indices.size() / 3;
			m_mesh->setIndices(sizeof(unsigned long), m_num_faces, t_indices.data());
		}
		*/

	}

	void BulletDebugDraw::setEnabled(bool enabled) {
		if (auto* visual = getComponent<VisualComponent>())
			visual->setVisible(enabled);
	}

	bool BulletDebugDraw::isEnabled() const {
		auto* visual = getComponent<VisualComponent>();
		return visual ? visual->isVisible() : false;
	}

	void BulletDebugDraw::toggle() {
		setEnabled(!isEnabled());
	}

	
}
