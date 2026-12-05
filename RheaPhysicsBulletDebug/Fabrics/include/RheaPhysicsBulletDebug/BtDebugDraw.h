/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_PHYSICS_BULLET_DEBUGDRAW_H
#define RHEA_PHYSICS_BULLET_DEBUGDRAW_H

#include <vector>
#include <memory>

#include <Math/Vector3.h>
#include <Rhea/Core/Item.h>
#include <Rhea/Physics/IPhysicsDebugDraw.h>
#include <Rhea/Physics/PhysicsService.h>
#include <RheaPhysicsBullet/RheaPhysicsBulletService.h>

namespace poseidon { class RenderQueue; class Camera; class Material; class Texture; class Mesh; class Core; }
namespace hippios { class VertexBuffer; class IndexBuffer; }
class btDynamicsWorld;

namespace rhea
{
    class Application;
    class LineBatchMesh;
}

namespace rhea::physics::bullet::debug
{
    class BulletWorldDebugDrawer;

	class BulletDebugDraw : public rhea::IPhysicsDebugDraw
	{      
		RECLASS(BulletDebugDraw, IPhysicsDebugDraw, "//meworla/bulletdebugdraw")
    public:
        BulletDebugDraw(std::string name, std::string type_name);       
        
        void setup(rhea::Application* app);
		~BulletDebugDraw();

        //  Renderable functions
		void onFrame(float delta) override;
 

        void toggle() override;        

        void setEnabled(bool on) override;
        bool isEnabled() const override;

        void setWorldDrawer(std::weak_ptr<const BulletWorldDebugDrawer> drawer) {
            m_drawer = std::move(drawer);
        }

    protected:
        std::weak_ptr<const BulletWorldDebugDrawer> m_drawer;
		rhea::LineBatchMesh* m_line_mesh = nullptr;
	};
}

#endif // ! RHEA_PHYSICS_BULLET_DEBUGDRAW_H
