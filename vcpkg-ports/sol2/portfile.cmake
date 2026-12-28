# Recette de vcpkg (commit ff8f729), avec une correction de plus : one-name-per-lambda.diff. Avec g++, sol2 donnait le même
# nom à toutes les fonctions anonymes de même signature d'une fonction ; Lua rendait alors les données de l'une avec la
# méthode de l'autre, et le programme s'arrêtait. Rien ne change avec Visual Studio.
set(VCPKG_BUILD_TYPE release) # header-only

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO ThePhD/sol2
    REF "v${VERSION}"
    SHA512 5a6ec7e16dae05ad6abea02842f62db8f64935eda438d67b2c264cbee80cee6d82200bd060387c6df837fe9f212dbe22b2772af34df1ce8bd43296dd9429558d
    HEAD_REF develop
    PATCHES
        header-only.patch
        lua-5.5.diff # variation of https://github.com/ThePhD/sol2/pull/1723
        pkgconfig.diff
        one-name-per-lambda.diff
)

vcpkg_cmake_configure(SOURCE_PATH "${SOURCE_PATH}")
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(CONFIG_PATH share/cmake/sol2)
vcpkg_fixup_pkgconfig()

vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE.txt")
