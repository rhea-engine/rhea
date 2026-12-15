/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include <Rhea/Physics/PhysicsManagerService.h>
#include <Rhea/Physics/PhysicsService.h>
#include <Rhea/Physics/PhysicsBody.h>
#include <Rhea/Core/Item.h>
#include <Rhea/World/WorldService.h>
#include <Rhea/Application.h>
#include <Psio/Log.h>

namespace rhea
{
	PhysicsManagerService::PhysicsManagerService(std::string name, std::string type_name)
		: Service(std::move(name), std::move(type_name))
	{
	}

	PhysicsManagerService::~PhysicsManagerService() = default;

	void PhysicsManagerService::registerBackend(const std::string& id, BackendCreator creator)
	{
		m_backend_creators[id] = std::move(creator);
	}

	void PhysicsManagerService::registerBodyForType(simpleparser::Type* typedesc, PhysicsBodyDesc desc)
	{
		if (!typedesc) return;
		m_type_to_body[typedesc] = std::move(desc);
	}

	const PhysicsBodyDesc* PhysicsManagerService::getBodyDescFor(Item* item) const
	{
		if (!item) return nullptr;
		simpleparser::Type* t = item->getType();
		while (t) {
			auto it = m_type_to_body.find(t);
			if (it != m_type_to_body.end())
				return &it->second;
			t = t->getParent();
		}
		return nullptr;
	}

	void PhysicsManagerService::registerPhysicsComponent(const std::string& name, ComponentCreator creator)
	{
		m_component_creators[name] = std::move(creator);

		// if a service already exists, forward register immediately
		if (m_phy_service) {
			m_phy_service->registerPhysicsComponent(name, m_component_creators[name]);
		}
	}

	std::unique_ptr<PhysicsService> PhysicsManagerService::makePhysicsService(const std::string& backend_id)
	{
		auto backend = m_backend_creators.find(backend_id);
		if (backend == m_backend_creators.end())
			return nullptr;
		return backend->second(m_app);
	}

	void PhysicsManagerService::installPhysicsService(std::unique_ptr<PhysicsService> service)
	{
		if (m_phy_service)
			m_phy_service->shutdown();

		m_phy_service = std::move(service);
		if (!m_phy_service)
			return;

		m_phy_service->setup(m_app);
		for (auto& [name, creator] : m_component_creators)
			m_phy_service->registerPhysicsComponent(name, creator);

		for (auto& hook : m_backend_hooks)
			hook(m_phy_service.get());
	}

	PhysicsService* PhysicsManagerService::createPhysicsService(const std::string& backend_id)
	{
		auto service = makePhysicsService(backend_id);
		if (!service)
			return nullptr;
		installPhysicsService(std::move(service));
		return m_phy_service.get();
	}

	void PhysicsManagerService::onInit()
	{
		auto* worlds = doCast<WorldService>(m_app->getService("world"));
		if (!worlds)
			return;

		worlds->addWorldPrepareHandler([this](WorldService::WorldPrepareContext* context,
			WorldService::PrepareCompletion complete) {
			Unit* root = context->world ? static_cast<Unit*>(context->world) : context->standalone_scene;
			if (!root) {
				complete(Error(Error::Code::UNAVAILABLE, "Physics requires a world or standalone scene"));
				return;
			}

			auto backend = root->getValueString("physics", "none");
			if (backend == "bullet")
				backend = "world";

			std::unique_ptr<PhysicsService> service;
			if (!backend.empty() && backend != "none") {
				service = makePhysicsService(backend);
				if (!service) {
					complete(Error(Error::Code::UNAVAILABLE, "Failed to create physics service for backend: " + backend));
					return;
				}
			}

			m_pending_physics = std::move(service);
			m_pending_generation = context->open_generation;
			complete({});
		});

		worlds->addWorldActivateHandler([this](WorldService::WorldPrepareContext* context) {
			if (m_pending_generation != context->open_generation)
				return;

			m_pending_generation = 0;
			installPhysicsService(std::move(m_pending_physics));
			m_app->setPhysicsService(m_phy_service.get());
			if (m_phy_service)
				m_phy_service->onInit();
		});

		worlds->addDiscardHandler([this](uint64_t generation) {
			if (m_pending_generation == generation) {
				m_pending_physics.reset();
				m_pending_generation = 0;
			}
		});
	}

	// note: currently physics_service is stored directly in application
	bool PhysicsManagerService::onPrePhysics(float delta)
	{
		if (m_phy_service)
			return m_phy_service->onPrePhysics(delta);
		return false;
	}

	void PhysicsManagerService::onPhysicsStep(float frame_slice)
	{
		if (m_phy_service)
			m_phy_service->onPhysicsStep(frame_slice);
	}

	bool PhysicsManagerService::onFrame(float delta)
	{
		if (m_phy_service)
			return m_phy_service->onFrame(delta);
		return false;
	}

	bool PhysicsManagerService::onFrameFinal(float delta)
	{
		if (m_phy_service)
			return m_phy_service->onFrameFinal(delta);
		return false;
	}
}
