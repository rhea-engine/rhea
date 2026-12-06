# Define the main app
add_executable (Ceto "Ceto.h" "Ceto.cpp" "UserPrefs.h" "UserPrefs.cpp" "Gui/OpenBrowser.h" "Gui/OpenBrowser.cpp"
"Gui/AlertDialog.h" "Gui/AlertDialog.cpp" "AssetViewer.h" "AssetViewer.cpp" "Gui/CetoUI.h" "Gui/CetoUI.cpp" "Gui/BrowserPlace.h"
"BrowserController.h" "BrowserController.cpp" "ViewerSession.h" "ViewerSession.cpp" "Gui/ViewerPanel.h" "Gui/ViewerPanel.cpp" "WorldLink.h" "WorldLink.cpp")

# add the renderer engine
target_link_libraries(Ceto Rhea::Core Rhea::Client RheaFabrics nlohmann_json::nlohmann_json)

add_executable(ceto-prefilter-env EXCLUDE_FROM_ALL Tools/PrefilterEnvironment.cpp)
target_compile_features(ceto-prefilter-env PRIVATE cxx_std_17)
target_link_libraries(ceto-prefilter-env PRIVATE Meworla::StbImage)

include("${CMAKE_CURRENT_SOURCE_DIR}/../Rhea/cmake/rhea_assets.cmake")
rhea_copy_assets(Ceto "${CMAKE_CURRENT_SOURCE_DIR}/Assets" "ceto")
rhea_copy_assets(Ceto "${RHEA_ASSETS_DIR}" "rhea")
