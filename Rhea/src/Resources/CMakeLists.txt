include_directories(${CMAKE_CURRENT_SOURCE_DIR}/ ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/Rhea/)

target_sources(RheaBase PRIVATE
"Resource.cpp" "ResourceService.cpp" "ResourceLoader.cpp" "ResourceList.cpp"
"TextResource.cpp" "Resources.cpp" "Collection.cpp" "VertexBuffer.cpp" 
 "VertexBufferStandard.cpp"  "VertexBufferSkeletal.cpp"
"ImageResource.cpp" "CubeMap.cpp"
"TextLoader.cpp" "ResourceLibrary.cpp")

