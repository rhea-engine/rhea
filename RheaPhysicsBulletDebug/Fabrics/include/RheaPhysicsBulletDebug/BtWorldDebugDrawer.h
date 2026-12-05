/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_PHYSICS_BULLET_WORLDDEBUGDRAWER_H
#define RHEA_PHYSICS_BULLET_WORLDDEBUGDRAWER_H

#include <RheaPhysicsBullet/RheaPhysicsBulletService.h>
#include <btBulletDynamicsCommon.h>

namespace rhea
{
	class Application;
	class Item;
	class LineBatchMesh;
}

namespace rhea::physics::bullet::debug
{
	struct Line {
		math::Vector3 p0;
		math::Vector3 p1;
		math::Vector3 color;
	};

	struct Triangle {
		math::Vector3 p0;
		math::Vector3 p1;
		math::Vector3 p2;
		math::Vector3 color;
	};	

	class BulletWorldDebugDrawer : public btIDebugDraw, public BulletPhysicsService::IBulletWorldDebugDrawer, public std::enable_shared_from_this<BulletWorldDebugDrawer>
	{
	public:
		BulletWorldDebugDrawer(Application* a, btDynamicsWorld* w);
		~BulletWorldDebugDrawer() override;
		void detach() override;

		virtual void setDebugMode(int mode);
		virtual int getDebugMode() const;
		virtual void reportErrorWarning(const char* warning);

		virtual void drawLine(const btVector3& from, const btVector3& to,
			const btVector3& color);
		virtual void drawContactPoint(const btVector3& point,
			const btVector3& normal, btScalar distance, int lifetime,
			const btVector3& color);
		virtual void draw3dText(const btVector3& location, const char* text);
		virtual void drawTriangle(const btVector3& v0, const btVector3& v1,
			const btVector3& v2, const btVector3& color, btScalar);
		virtual void drawTriangle(const btVector3& v0, const btVector3& v1,
			const btVector3& v2, const btVector3& n0, const btVector3& n1,
			const btVector3& n2, const btVector3& color, btScalar alpha);
		virtual void drawSphere(btScalar radius, const btTransform& transform,
			const btVector3& color);

		rhea::IPhysicsDebugDraw* ensureItem(rhea::Application& app, rhea::Scene& scene);

		Application* m_app = nullptr;
		btDynamicsWorld* m_world = nullptr;

		bool m_enabled = true;

		rhea::LineBatchMesh* ownerLineMesh = nullptr;

		bool m_normals = false;
		int m_mode = 0;

		// Debug geometry buffers
		std::vector<Line> lines;
		std::vector<Triangle> triangles;

		void clearFrameData();

		void collect();
	};
}


#endif // RHEA_PHYSICS_BULLET_WORLDDEBUGDRAWER_H
