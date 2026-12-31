cmake_minimum_required(VERSION 3.21)

project(Rhea VERSION 0.5.0 LANGUAGES C CXX)

# Require C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT COMMAND rhea_register_fabric)
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/rhea_fabrics.cmake)
    rhea_fabrics_begin()
    set(RHEA_OWNS_FABRIC_REGISTRY TRUE)
else()
    set(RHEA_OWNS_FABRIC_REGISTRY FALSE)
endif()

add_subdirectory(ThirdParty)
add_subdirectory(Fabrics)

option(RHEA_BUILD_SAMPLES "Build Rhea samples" ${PROJECT_IS_TOP_LEVEL})

add_library(RheaBase "src/Unit.cpp" "src/UnitTree.cpp" "src/Realm.cpp" "src/Dispatcher.cpp"  "src/Platform/PlatformService.cpp" 
 "src/EventInput.cpp" "src/Application.cpp" "src/Component.cpp"
"src/Core/Material.cpp" "src/Core/SceneLoader.cpp" "src/Core/Scene.cpp" "src/Core/Avatar.cpp" "src/Core/Position.cpp"
"src/Core/Transform.cpp" "src/Core/Shader.cpp" "src/Core/Item.cpp" "src/Core/Item2D.cpp"
"src/World/WorldService.cpp" "src/Core/Lighting.cpp"
"src/Core/Camera.cpp" "src/Core/Mesh.cpp" 
"src/Core/Light.cpp" "src/Core/DirectionalLight.cpp" "src/Core/PointLight.cpp" 
"src/Core/SpotLight.cpp"
"src/Physics/PhysicsManagerService.cpp" "include/Rhea/Graphics/SizeEvent.h" "include/Rhea/ConfigFile.h" "src/ConfigFile.cpp" 
"src/Input/InputMap.cpp" "include/Rhea/Graphics/Window.h" 
"include/Rhea/Components/PhysicsDataComponent.h" "src/Components/PhysicsDataComponent.cpp"
"include/Rhea/Components/ColliderComponent.h" "src/Components/ColliderComponent.cpp" "include/Rhea/World/World.h" "src/World/World.cpp"
"include/Rhea/Components/ActiveComponent.h" "include/Rhea/Core/Trigger.h" "src/Core/Trigger.cpp" 
"include/Rhea/Core/Area.h" "src/Core/AreaService.cpp" "src/Core/Area.cpp" "include/Rhea/Core/AreaService.h"
"include/Rhea/Core/AreaComponent.h" "src/Core/AreaComponent.cpp" "src/Core/Controller.cpp" "include/Rhea/World/SceneEntryPoint.h" "src/Core/SceneResource.cpp"
"include/Rhea/Core/SceneInstance.h" "include/Rhea/Core/SceneDocument.h" "include/Rhea/Core/SceneDefinitionComponent.h"
"include/Rhea/Core/SceneResourcePath.h" "include/Rhea/Resources/ResourceContext.h" "include/Rhea/Resources/ResourceTreePath.h"
"include/Rhea/Components/ComponentAttachement.h" "ThirdParty/MikkTSpace/mikktspace.h" "include/Rhea/Resources/ResourceLoadOptions.h"
"include/Rhea/Core/SceneFormat.h"
)

add_subdirectory(src/Resources)

add_library(Rhea::Core ALIAS RheaBase)

target_link_libraries(RheaBase PUBLIC Meworla::Math Meworla::Orion SimpleParser Psio)

target_include_directories(RheaBase PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# helpers for consumers
set(RHEA_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}/cmake" CACHE INTERNAL "")
add_library(RheaRuntime INTERFACE)
add_library(Rhea::Runtime ALIAS RheaRuntime)

target_link_libraries(RheaRuntime INTERFACE
  Rhea::Core
)

# Type registry build time generation
option(RHEA_GENERATE_TYPE_REGISTRY "Generate type registry at build time" ON)

if(RHEA_GENERATE_TYPE_REGISTRY)
	# Load cmake function
	include(${CMAKE_CURRENT_LIST_DIR}/cmake/GenerateTypeRegistry.cmake)

	# Find Python (optional, but recommended)
	find_package(Python3 COMPONENTS Interpreter QUIET)

	set(
		RHEA_TYPE_REGISTRY
	    "${CMAKE_CURRENT_BINARY_DIR}/.rhea/type_registry.json"
	)

	# Generate type registry for Rhea
	generate_type_registry(
		RheaBase
		TARGET_NAME RheaTypeRegistry
		OUTPUT_FILE "${RHEA_TYPE_REGISTRY}"
		PYTHON_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/scripts/scan_types.py"
	)

	target_sources(RheaBase PRIVATE ${ARG_OUTPUT_FILE})
endif()

# Export registry path for other targets
set(RHEA_TYPE_REGISTRY "${CMAKE_CURRENT_BINARY_DIR}/.rhea/type_registry.json" 
	CACHE FILEPATH "Path to Rhea type registry")

if(RHEA_BUILD_SAMPLES)
    add_subdirectory(Samples)
endif()

if(RHEA_OWNS_FABRIC_REGISTRY)
    rhea_fabrics_end()
endif()
if(RHEA_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(rhea_world_lifecycle_test tests/WorldLifecycle.test.cpp)
    target_link_libraries(rhea_world_lifecycle_test PRIVATE Rhea::Core GTest::gtest_main)
    add_test(NAME rhea_world_lifecycle_test COMMAND rhea_world_lifecycle_test)

    add_executable(rhea_camera_navigation_test tests/CameraNavigation.test.cpp)
    target_link_libraries(rhea_camera_navigation_test PRIVATE Rhea::Core GTest::gtest_main)
    add_test(NAME rhea_camera_navigation_test COMMAND rhea_camera_navigation_test)

    add_executable(rhea_resource_loader_test tests/ResourceLoader.test.cpp)
    target_link_libraries(rhea_resource_loader_test PRIVATE Rhea::Core GTest::gtest_main)
    add_test(NAME rhea_resource_loader_test COMMAND rhea_resource_loader_test)

    add_executable(rhea_asset_dependencies_test tests/AssetDependencies.test.cpp)
    target_link_libraries(rhea_asset_dependencies_test PRIVATE Rhea::Core rhea::ObjFile rhea::Gltf GTest::gtest_main)
    add_test(NAME rhea_asset_dependencies_test COMMAND rhea_asset_dependencies_test)

    add_executable(rhea_resource_context_test tests/ResourceContext.test.cpp)
    target_link_libraries(rhea_resource_context_test PRIVATE Meworla::Orion GTest::gtest_main)
    target_include_directories(rhea_resource_context_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    add_test(NAME rhea_resource_context_test COMMAND rhea_resource_context_test)

    add_executable(rhea_component_references_test tests/ComponentReferences.test.cpp)
    target_link_libraries(rhea_component_references_test PRIVATE Rhea::Core GTest::gtest_main)
    add_test(NAME rhea_component_references_test COMMAND rhea_component_references_test)

    add_executable(rhea_scene_format_test tests/SceneFormat.test.cpp)
    target_link_libraries(rhea_scene_format_test PRIVATE Rhea::Core GTest::gtest_main)
    target_compile_definitions(rhea_scene_format_test PRIVATE RHEA_SCENE_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/..")
    add_test(NAME rhea_scene_format_test COMMAND rhea_scene_format_test)

    add_executable(rhea_material_input_value_test tests/MaterialInputValue.test.cpp)
    target_link_libraries(rhea_material_input_value_test PRIVATE Rhea::Core GTest::gtest_main)
    add_test(NAME rhea_material_input_value_test COMMAND rhea_material_input_value_test)
endif()
