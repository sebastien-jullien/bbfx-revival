# Ce qui est optimisé dans toutes les versions, Debug comprise : le résumé d'image que les essais demandent des milliers
# de fois. Dans un dossier à part, seul moyen de retirer « /RTC1 », que Visual Studio refuse à côté de « /O2 ».
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Od" "/O2" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Ob0" "/Ob2" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
else()
    string(APPEND CMAKE_CXX_FLAGS_DEBUG " -O2")
endif()

add_library(bbfx-pictures STATIC ${PROJECT_SOURCE_DIR}/src/studio/PictureStats.cpp)
