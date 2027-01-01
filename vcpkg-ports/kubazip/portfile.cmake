# Recette de vcpkg (commit ff8f729), dont seule l'empreinte change. L'auteur a réécrit l'historique de son dépôt :
# l'archive de la version 0.3.6 porte un autre numéro de commit, et vcpkg la refusait. Les 40 fichiers sont les mêmes.
# À retirer, ce dossier seulement (vcpkg-configuration.json sert aussi à sol2 et au triplet Linux), quand
# `builtin-baseline` passera à une version de vcpkg plus récente.
vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO kuba--/zip
    REF "v${VERSION}"
    SHA512 5434d90ec83d0fc99a367ccf075ac3ee454eb7a3eb9e9409e0ff49827ff17df29bfb230f79dc91518cf2445c34d38e7b2790b76b8616c4fca4220b1e8553930e
    FILE_DISAMBIGUATOR 1
    HEAD_REF master
    PATCHES
        fix-name-conflict.diff
        disable-werror.patch
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DCMAKE_DISABLE_TESTING=ON
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH "lib/cmake/zip" PACKAGE_NAME "zip-kuba--")

if(VCPKG_LIBRARY_LINKAGE STREQUAL "dynamic")
    vcpkg_replace_string("${CURRENT_PACKAGES_DIR}/include/kubazip/zip/zip.h" "#ifndef ZIP_SHARED" "#if 0")
endif()

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")

# legacy polyfill
file(INSTALL "${CURRENT_PORT_DIR}/kubazipConfig.cmake" "${CURRENT_PORT_DIR}/usage" DESTINATION "${CURRENT_PACKAGES_DIR}/share/${PORT}")

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE.txt")
