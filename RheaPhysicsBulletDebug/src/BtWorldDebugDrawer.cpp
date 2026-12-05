#include <RheaPhysicsBulletDebug/BtWorldDebugDrawer.h>
#include <RheaPhysicsBulletDebug/BtDebugDraw.h>
#include <btBulletDynamicsCommon.h>
#include <Rhea/Components/MeshComponent.h>
#include <Rhea/DebugDraw/LineBatchMesh.h>
#include <Rhea/Core/Item.h>
#include <Psio/Log.h>
#include <Rhea/Core/Scene.h>

namespace rhea::physics::bullet::debug
{
	BulletWorldDebugDrawer::BulletWorldDebugDrawer(Application* a, btDynamicsWorld* w)
		: m_app(a),
		m_world(w)
	{
		int mode = DBG_DrawText |
			DBG_DrawFeaturesText |
			DBG_DrawContactPoints;
		mode |= btIDebugDraw::DBG_DrawWireframe /* + btIDebugDraw::DBG_DrawConstraints + btIDebugDraw::DBG_DrawConstraintLimits*/;
		mode |= DBG_DrawAabb;
		setDebugMode(mode);

		m_world->setDebugDrawer(this);
	}

	BulletWorldDebugDrawer::~BulletWorldDebugDrawer()
	{
		detach();
	}

	void BulletWorldDebugDrawer::detach()
	{
		if (m_world && m_world->getDebugDrawer() == this)
			m_world->setDebugDrawer(nullptr);
		m_world = nullptr;
	}

	// Helpers
	void BulletWorldDebugDrawer::clearFrameData()
	{
		lines.clear();
		triangles.clear();
	}

	void BulletWorldDebugDrawer::collect()
	{
		if (!m_world)
			return;

		lines.clear();
		triangles.clear();
		m_world->debugDrawWorld();
	}

	// implementation of btIDebugDraw interface

	void BulletWorldDebugDrawer::setDebugMode(int mode)
	{
		m_mode = mode;
	}

	int BulletWorldDebugDrawer::getDebugMode() const
	{
		return m_mode;
	}

	void BulletWorldDebugDrawer::reportErrorWarning(const char* warning)
	{
		LOG(LOG_DEBUG) << "btDbgWarn: " << warning;
	}

	void BulletWorldDebugDrawer::drawLine(const btVector3& from, const btVector3& to, const btVector3& color)
	{
		float r = color.getX();
		float g = color.getY();
		float b = color.getZ();

		//printf("(%f,%f,%f)/(%f,%f,%f)\n", from.x(), from.y(), from.z(), to.x(), to.y(), to.z());

		// Hack to get rid of triangle normals.  The hack is based on the assumption
		// that only normals are drawn in yellow.
		if (m_normals == false && r == 1.0f && g == 1.0f && b == 0.0f) return;

		Line line;

		line.p0 = math::Vector3((float)from.getX(),
			(float)from.getY(),
			(float)from.getZ());
		line.p1 = math::Vector3((float)to.getX(),
			(float)to.getY(),
			(float)to.getZ());
		line.color = math::Vector3((float)r,
			(float)g,
			(float)b);

		lines.push_back(line);
	}

	void BulletWorldDebugDrawer::drawContactPoint(const btVector3& point, const btVector3& normal, btScalar distance, int lifetime, const btVector3& color)
	{
		const btVector3 to = point + normal * distance;
		const btVector3& from = point;

		drawLine(from, to, color);
	}
	void BulletWorldDebugDrawer::draw3dText(const btVector3& location, const char* text)
	{
		printf("draw3dText not implemented: %s\n", text);
	}

	void BulletWorldDebugDrawer::drawTriangle(const btVector3& v0, const btVector3& v1, const btVector3& v2, const btVector3& color, btScalar)
	{
		btScalar r = color.getX();
		btScalar g = color.getY();
		btScalar b = color.getZ();

		Triangle tri;

		tri.p0 = math::Vector3((float)v0.getX(),
			(float)v0.getY(),
			(float)v0.getZ());

		tri.p1 = math::Vector3((float)v1.getX(),
			(float)v1.getY(),
			(float)v1.getZ());

		tri.p2 = math::Vector3((float)v2.getX(),
			(float)v2.getY(),
			(float)v2.getZ());

		tri.color = math::Vector3((float)r,
			(float)g,
			(float)b);

		triangles.push_back(tri);
		btIDebugDraw::drawTriangle(v0, v1, v2, color, 1.0f);
	}

	void BulletWorldDebugDrawer::drawTriangle(const btVector3& v0, const btVector3& v1, const btVector3& v2, const btVector3& n0, const btVector3& n1, const btVector3& n2, const btVector3& color, btScalar alpha)
	{
		drawTriangle(v0, v1, v2, color, alpha);
	}

	void BulletWorldDebugDrawer::drawSphere(btScalar radius, const btTransform& transform, const btVector3& color)
	{
		btVector3 center = transform.getOrigin();

		const btVector3 xoffs = transform.getBasis() * btVector3(1, 0, 0);
		const btVector3 yoffs = transform.getBasis() * btVector3(0, 1, 0);
		const btVector3 zoffs = transform.getBasis() * btVector3(0, 0, 1);

		drawArc(center, xoffs, yoffs, radius, radius, 0, SIMD_2_PI, color, false, 10.0);
		drawArc(center, yoffs, zoffs, radius, radius, 0, SIMD_2_PI, color, false, 10.0);
		drawArc(center, zoffs, xoffs, radius, radius, 0, SIMD_2_PI, color, false, 10.0);
	}

	rhea::IPhysicsDebugDraw* BulletWorldDebugDrawer::ensureItem(rhea::Application& app, rhea::Scene& scene)
	{
		if (auto* child = scene.getChild("btDebugDrawer")) {
			auto* drawer = doCast<BulletDebugDraw>(child);
			if (drawer)
				drawer->setWorldDrawer(weak_from_this());
			return drawer;
		}

		auto drawer = std::make_unique<BulletDebugDraw>("btDebugDrawer");
		drawer->setup(&app);
		drawer->setWorldDrawer(weak_from_this());
		drawer->ready();
		if (!scene.addChild(drawer.get()))
			return nullptr;
		return drawer.release();
	}
}
