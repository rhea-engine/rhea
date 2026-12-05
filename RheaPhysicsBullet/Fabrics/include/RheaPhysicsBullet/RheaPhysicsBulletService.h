/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_BULLET_PHYSICS_SERVICE_H
#define RHEA_BULLET_PHYSICS_SERVICE_H

#include <Rhea/Physics/PhysicsService.h>
#include <Rhea/Physics/PhysicsBodyDescriptor.h>
#include <Rhea/Physics/IPhysicsDebugDraw.h>

class btDynamicsWorld;
class btIDebugDraw;
class btRigidBody;

namespace rhea
{
	class Controller;
	class Scene;
	class PhysicsDataComponent;
}

namespace rhea::physics::bullet
{
	class BulletPhysicsService : public rhea::PhysicsService
	{
		RECLASS(BulletPhysicsService, rhea::PhysicsService, "//meworla/bulletphysicsservice")
	public:
		BulletPhysicsService(std::string name, std::string type_name);
		~BulletPhysicsService();

		// Lifecycle functions
		void onInit() override;
		void shutdown() override;

		// process physics with delta seconds (usually 1/60)
		void onPhysicsStep(float delta);

		// get the physics world
		btDynamicsWorld* getWorld() { return m_world; }

		// set scene and initialize objects in it
		void activateScene(rhea::Scene* scene);
		// deactivate scene and bulk deregister items
		void deactivateScene(rhea::Scene* scene);

		// initalize one object
		void initializeItem(rhea::Item* item);

		// remove one object
		void removeItem(rhea::Item* item);

		// ray trace
		Unit* ray(math::Vector3 origin, math::Vector3 direction);
		bool sphereCast(const math::Vector3& from, const math::Vector3& to, float radius, PhysicsQueryHit& hit, const Unit* ignoredUnit = nullptr);

		std::unique_ptr<rhea::PhysicsBody> createBody(const rhea::PhysicsDataComponent* pdc, rhea::Item* item);

		class IBulletWorldDebugDrawer {
		public:
			virtual ~IBulletWorldDebugDrawer() = default;
			virtual void detach() = 0;
			virtual void collect() = 0;
			virtual rhea::IPhysicsDebugDraw* ensureItem(rhea::Application& app, rhea::Scene& scene) = 0;
		};

		using BulletDrawerFactory =	std::function<std::shared_ptr<IBulletWorldDebugDrawer>(btDynamicsWorld&)>;
		void setDrawerFactory(BulletDrawerFactory f) { m_drawer_factory = f; }
		rhea::IPhysicsDebugDraw* ensureDebugDrawer(rhea::Scene* scene) override {
			if (!m_world || !scene || m_scene_states.find(scene) == m_scene_states.end())
				return nullptr;
			if (!m_world_debug_drawer && m_drawer_factory) m_world_debug_drawer = m_drawer_factory(*m_world);
			return m_world_debug_drawer ? m_world_debug_drawer->ensureItem(*m_app, *scene) : nullptr;
		}

		bool onItemAdd(rhea::Event* ev, rhea::Unit* unit);
		bool onItemRemove(rhea::Event* ev, rhea::Unit* unit);

		void dumpStats() const override;

		bool onFrame(float delta) override;

	protected:
		struct ScenePhysicsState
		{
			btRigidBody* ground = nullptr;
		};
		btDynamicsWorld* m_world;
		BulletDrawerFactory m_drawer_factory;
		std::unordered_map<Scene*, ScenePhysicsState> m_scene_states;
		std::shared_ptr<IBulletWorldDebugDrawer> m_world_debug_drawer;
	};
}

#endif // !RHEA_BULLET_PHYSICS_SERVICE_H
