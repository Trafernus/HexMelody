# Marca DJAMP. En cualquier plugin, después de juce_add_plugin:
#   include(Brand/brand.cmake)
#   target_link_libraries(MiPlugin PRIVATE DjampBrand)
#   #include "DjampBrand.h"
# (No lo llames CMakeLists.txt: la compilación en GitHub busca un único archivo con ese nombre.)
juce_add_binary_data(DjampBrandData HEADER_NAME DjampBrandData.h NAMESPACE DjampBrandData SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/Fonts/Saira-Medium.ttf
    ${CMAKE_CURRENT_LIST_DIR}/Fonts/Saira-SemiBold.ttf
    ${CMAKE_CURRENT_LIST_DIR}/Fonts/SairaSemiCondensed-Medium.ttf
    ${CMAKE_CURRENT_LIST_DIR}/Fonts/SairaSemiCondensed-SemiBold.ttf)
set_target_properties(DjampBrandData PROPERTIES POSITION_INDEPENDENT_CODE ON)
add_library(DjampBrand INTERFACE)
target_include_directories(DjampBrand INTERFACE ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(DjampBrand INTERFACE DjampBrandData)
