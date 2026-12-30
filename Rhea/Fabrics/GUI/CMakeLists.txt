add_library(GUI)

# Source files
target_sources(GUI PRIVATE
    src/Box.cpp
    src/Button.cpp
    src/Column.cpp
    src/ColorGradient.cpp
    include/Rhea/GUI/ColorGradient.h
    src/ColorPicker.cpp
    include/Rhea/GUI/ColorPicker.h
    src/CssLoader.cpp
    src/Dialog.cpp
    src/GUIFabric.cpp
    src/GUIController.cpp
    src/GuiService.cpp
    src/Label.cpp
    src/List.cpp
    src/ListItem.cpp
    src/Row.cpp
    src/TextInput.cpp
    src/Widget.cpp
    src/Styles/CssShorthand.cpp
    src/Styles/Property.cpp
    src/Styles/StyleEngine.cpp
    src/Styles/StyleSheet.cpp
    "src/ScrollView.cpp"
    "src/ScrollBar.cpp"
 "include/Rhea/GUI/Styles/DefaultStyleSheet.h" 
    src/Docking/DockingArea.cpp
    src/Docking/Docking.cpp
    src/Docking/DockingSplitContainer.cpp
    src/Docking/DockingTabContainer.cpp
 "include/Rhea/GUI/Styles/DefaultStyleSheet.h" 
 "include/Rhea/GUI/Toolbar.h" "src/Toolbar.cpp" "include/Rhea/GUI/Popup.h" "src/Popup.cpp")
add_library(Rhea::GUI ALIAS GUI)

# Scoped includes are under include/Rhea/GUI/**
target_include_directories(GUI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(GUI PUBLIC Rhea::Core Rhea::Text)

# register for auto registry generation
rhea_register_fabric("${CMAKE_CURRENT_SOURCE_DIR}/fabric.json")

if(RHEA_BUILD_TESTS AND TARGET GTest::gtest_main)
    add_executable(rhea_text_input_test tests/TextInput.test.cpp)
    target_link_libraries(rhea_text_input_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_text_input_test COMMAND rhea_text_input_test)
    add_executable(rhea_list_widget_test tests/ListWidget.test.cpp)
    target_link_libraries(rhea_list_widget_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_list_widget_test COMMAND rhea_list_widget_test)

    add_executable(rhea_style_engine_test tests/StyleEngine.test.cpp)
    target_link_libraries(rhea_style_engine_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_style_engine_test COMMAND rhea_style_engine_test)

    add_executable(rhea_widget_clipping_test tests/WidgetClipping.test.cpp)
    target_link_libraries(rhea_widget_clipping_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_widget_clipping_test COMMAND rhea_widget_clipping_test)
    add_executable(rhea_color_gradient_test tests/ColorGradient.test.cpp)
    target_link_libraries(rhea_color_gradient_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_color_gradient_test COMMAND rhea_color_gradient_test)
    add_executable(rhea_color_picker_test tests/ColorPicker.test.cpp)
    target_link_libraries(rhea_color_picker_test PRIVATE Rhea::GUI GTest::gtest_main)
    add_test(NAME rhea_color_picker_test COMMAND rhea_color_picker_test)
endif()
