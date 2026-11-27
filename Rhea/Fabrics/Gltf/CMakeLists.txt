add_library (RheaGltf
"include/Rhea/Gltf/GlbLoader.h" 
"include/Rhea/Gltf/GltfLoader.h" 
"src/GltfLoader.cpp" 
"include/Rhea/Gltf/GltfFabric.h" 
"src/GltfFabric.cpp" 
"include/Rhea/Gltf/GltfMesh.h" 
"src/GltfMesh.cpp" 
"include/Rhea/Gltf/GltfDocument.h" 
"src/GltfDocument.cpp" "include/Rhea/Gltf/GltfGeometry.h" "src/GltfGeometry.cpp")
add_library(rhea::Gltf ALIAS RheaGltf)

# Scoped includes are under include/Rhea/GUI/**
target_include_directories(RheaGltf PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(RheaGltf PRIVATE Meworla::Math rhea::TinyGltf Rhea::Core Meworla::Orion Rhea::Animation Meworla::StbImage nlohmann_json::nlohmann_json 
Rhea::MikktSpace)

# register for auto registry generation
rhea_register_fabric("${CMAKE_CURRENT_SOURCE_DIR}/fabric.json")