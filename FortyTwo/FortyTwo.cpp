/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "World.h"
#include "FortyTwo.h"

#include <string>
#include <Psio/Log.h>
#include <Rhea/UnitTree.h>
#include <Rhea/Core/Avatar.h>
#include <Rhea/Core/SceneResource.h>
#include <Rhea/Resources/ResourceService.h>
#include <FortyTwo/Accounts/AccountService.h>
#include "Authorization/AuthorizationService.h"
#include <Rhea/Network/ServerService.h>
#include "ConnectionHandler.h"
#include "AuthHandler.h"
#include <Rhea/Physics/PhysicsManagerService.h>

void FortyTwo::init(int argc, char* argv[])
{
	rhea::Application::init(argc, argv);

	// ignore controller and spectator defs
	simpleparser::Type::registerType<rhea::Unit>("//meworla/controller");
	simpleparser::Type::registerType<rhea::Unit>("//meworla/spectator");

	// user and avatar types
	AccountService::RegisterFabrics(this);
	AuthorizationService::RegisterFabrics(this);
	rhea::Avatar::_register_Avatar();

	// add world server item
	simpleparser::Type::registerType<World>("//meworla/world");

	// setup network server
	simpleparser::Type::registerType<rhea::ServerService>("//meworla/serverservice");

}

void FortyTwo::setServer(std::string scene)
{
	m_server_name = scene;
}

void FortyTwo::setPort(std::string port)
{
	uint16_t port_i = (uint16_t)atoi(port.c_str());
	if (port_i) {
		m_port = port_i;
	}
}


void FortyTwo::setup()
{
	rhea::Application::setup();

	if (!m_server_name.length()) {
		LOG(LOG_ERROR) << "No scene defined. Exiting.";
		exit(1);
	}

	// load the world server definition
	auto start_server = [this](rhea::ErrorReport report, rhea::Unit* scene_unit) {
		rhea::Scene* world_scene = doCast<rhea::Scene>(scene_unit);
		if (world_scene && !report.isError()) {

			// get the server service
			m_server_service = world_scene->findByType<rhea::ServerService>();
			if (!m_server_service) {

				LOG(LOG_FATAL) << "no server service defined";
				exit(1);
			}

			// Check setup
			// not configured services will use basic internal version

			// get the account service
			AccountService* account_service = world_scene->findByType<AccountService>();
			if (!account_service) {
				auto fallback = std::make_unique<AccountService>("AccountService", "//meworla/accountservice");
				std::unordered_map<std::string, std::string> attributes;
				std::unordered_map<std::string, Variant> values;
				values["provider"] = "memory";
				fallback->setup(this, attributes, values);
				registerService("accounts", std::move(fallback));
				LOG(LOG_INFO) << "No account service defined. Using memory provider.";
			}

			World* world = world_scene->findByType<World>();
			if (!world) {
				LOG(LOG_FATAL) << "world not defined";
				exit(1);
			}
			rhea::Scene* scene = world->getScene();
			if (scene) {
				m_server_service->setPort(m_port);
				m_server_service->setScene(scene);
				m_server_service->onConnection([this, scene](rhea::ClientConnection* connection) {
					LOG(LOG_INFO) << "client connected";
					//  add protocols
					std::unique_ptr<ConnectionHandler> data = std::make_unique<ConnectionHandler>(this, scene);
					data->Initialize(connection);
					connection->setConnectionData(std::move(data));
					});
				m_server_service->ready();
				LOG(LOG_INFO) << "server started.";
			}
			else {
				LOG(LOG_FATAL) << "scene not found";
				exit(1);
			}

			// set physics cache
			auto* mgr = getService<rhea::PhysicsManagerService>();
			if (mgr)
				m_physics = mgr->getPhysicsService();
		}
		else {
			LOG(LOG_FATAL) << "FortyTwo::setup: could not load scene " << m_server_name;
			exit(1);
		}
	};
	getService<rhea::ResourceService>()->loadResource(m_server_name, "//rhea/scene",
		[this, start_server](rhea::Component* component, rhea::ErrorReport report) {
			auto* resource = doCast<rhea::SceneResource>(component);
			if (report.isError() || !resource) {
				start_server(std::move(report), nullptr);
				return;
			}
			auto* parent = doCast<rhea::Unit>(getUnitTree()->find(resource->getBaseId()));
			resource->spawn(parent, {}, start_server);
		});
}

bool FortyTwo::onFrameEnd()
{
	if (m_server_service)
		return m_server_service->onFrameEnd();
	else
		return false;
}

void FortyTwo::onScene(rhea::Scene* scene)
{
}

int main(int argc, char* argv[])
{
	FortyTwo* f42 = new FortyTwo();
	f42->setAppname("FortyTwo");
	int argi = 1;

	f42->init(argc, argv);

	while (argi < argc) {
		if (!strcmp(argv[argi], "-key")) {
			argi++;
			//set the ssl key
		}
		else if (!strcmp(argv[argi], "-d")) {
			argi++;
			f42->setAppDir(argv[argi]);
		}
		else if (!strcmp(argv[argi], "-p")) {
			argi++;
			f42->setPort(argv[argi]);
		}
		else if (!strcmp(argv[argi], "-log")) {
			argi++;
			Log::logger().setLogFile(argv[argi]);
		}
		else {
			f42->setServer(argv[argi]);
		}
		argi++;
	}

	f42->setup();

	f42->loop();

	f42->close();
}
