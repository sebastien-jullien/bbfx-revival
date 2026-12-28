# Bibliothèques de BBFx sous Linux : partagées, comme sous Windows (OGRE charge ses greffons par leur nom).
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE dynamic)
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
set(VCPKG_FIXUP_ELF_RPATH ON)
set(VCPKG_BUILD_TYPE release)       # les mêmes pour linux-debug et linux-release : sous Linux, rien ne les oppose

# OGRE dessine dans la fenêtre et le contexte ouverts par SDL. Avec EGL, il en ouvrirait d'autres par-dessus.
if(PORT STREQUAL "ogre")
    set(VCPKG_CMAKE_CONFIGURE_OPTIONS "-DOGRE_GLSUPPORT_USE_EGL=OFF")
endif()
