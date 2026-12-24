/*
 * Copyright (c) 2019-2026 Meworla
 *
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef RHEA_MESHCOMPONENT_H
#define RHEA_MESHCOMPONENT_H

#include <Rhea/Component.h>
#include <Rhea/Ref.h>
#include <string>

namespace rhea
{
    class Mesh;
    class Material;
    
    /** Manages logical mesh asset - both reference and resolved instance */
    class MeshComponent : public Component
    {
        RECLASS(MeshComponent, Component, "//rhea/mesh_component")
        REPROPERTY(Ref<Mesh>, "meshRef", Label("Mesh Reference"), Edit, Read);
        REPROPERTY(Ref<Material>, "materialRef", Label("Material Reference"), Edit, Read);
    public:
        MeshComponent(std::string name, std::string type_name) :
            Component(name, type_name),
            m_mesh(nullptr)
        {}
		void onParented() override {
			if (m_parent && !m_parent->getComponent<MeshComponent>()) {
				m_parent->addComponent(this);
			}
		}       

        // Asset reference (unresolved)
        const Ref<Mesh>& meshRef() const { return m_meshRef; }
        void setMeshRef(Ref<Mesh> ref) { 
            m_meshRef = std::move(ref);
			m_mesh = nullptr;
        }

		// Material reference (unresolved)
		const Ref<Material>& materialRef() const { return m_materialRef; }
		void setMaterialRef(Ref<Material> ref) {
			m_materialRef = std::move(ref);
            m_material = nullptr;
		}

        // Resolved asset
        Mesh* getMesh() const { return m_mesh; }
        void setMesh(Mesh* m) { m_mesh = m; }
		Material* getMaterial() const { return m_material; }
		void setMaterial(Material* m) { m_material = m; }

        static void initializeType(simpleparser::Type* type)
        {
            registerResourceProperty(type, "meshRef", &MeshComponent::m_meshRef, ResourceUsage::Load);
            registerResourceProperty(type, "materialRef", &MeshComponent::m_materialRef, ResourceUsage::Load);
        }

    private:
        // Unresolved reference
        Ref<Mesh> m_meshRef;
        // override material
        Ref<Material> m_materialRef;
        
        // Resolved instance
        Mesh* m_mesh = nullptr;
		// Resolved material instance
		Material* m_material = nullptr;
    };
}
#endif