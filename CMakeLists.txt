cmake_minimum_required(VERSION 3.26)      # copy_directory_if_different, plus bas

# ── Numéro de version : une seule source, src/core/Version.h ────────────────
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/src/core/Version.h" _bbfx_version_line
     REGEX "^#define BBFX_VERSION_STRING")
string(REGEX REPLACE ".*\"([0-9.]+)\".*" "\\1" _bbfx_version "${_bbfx_version_line}")

# ── vcpkg : retrouvé même si VCPKG_ROOT est vide (console neuve) ────────────
if(NOT CMAKE_TOOLCHAIN_FILE OR NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
    set(_bbfx_toolchain "")
    foreach(_root "$ENV{VCPKG_ROOT}" "C:/vcpkg" "$ENV{USERPROFILE}/vcpkg"
                  "$ENV{HOME}/vcpkg" "${CMAKE_CURRENT_LIST_DIR}/extern/vcpkg" "/opt/vcpkg")
        if(_root AND EXISTS "${_root}/scripts/buildsystems/vcpkg.cmake")
            set(_bbfx_toolchain "${_root}/scripts/buildsystems/vcpkg.cmake")
            break()
        endif()
    endforeach()
    if(NOT _bbfx_toolchain)
        message(FATAL_ERROR "vcpkg est introuvable. Définissez VCPKG_ROOT ou installez vcpkg dans C:/vcpkg.")
    endif()
    set(CMAKE_TOOLCHAIN_FILE "${_bbfx_toolchain}" CACHE FILEPATH "vcpkg" FORCE)
endif()

project(BBFx VERSION ${_bbfx_version} LANGUAGES CXX)
if(WIN32)
    enable_language(RC)
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/core/Version.h)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Renderer selection ──────────────────────────────────────────────────────
# Default: OpenGL 3+ (cross-platform). Use -DBBFX_USE_D3D11=ON for Direct3D11.
option(BBFX_USE_D3D11 "Use Direct3D11 renderer instead of OpenGL 3+" OFF)

# ── Partage d'image avec un autre programme : préparé, l'envoi reste à écrire ─
# Ces options compilent ce qui est prêt. Rien n'est envoyé, et BBFx le dit (TextureShareSender.cpp).
option(BBFX_HAS_SPOUT  "Compiler ce qui prépare Spout (Windows)" OFF)
option(BBFX_HAS_DMABUF "Compiler ce qui prépare DMA-BUF (Linux, demande EGL et GBM)" OFF)
if(BBFX_HAS_SPOUT OR BBFX_HAS_DMABUF)
    message(WARNING "BBFx : le partage d'image n'est pas encore écrit, rien ne sera envoyé.")
endif()
if(BBFX_HAS_DMABUF)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(EGL REQUIRED egl)
    pkg_check_modules(GBM REQUIRED gbm)
endif()
if(BBFX_USE_D3D11)
    add_compile_definitions(BBFX_USE_D3D11)
    message(STATUS "BBFx: Using Direct3D11 renderer")
else()
    message(STATUS "BBFx: Using OpenGL 3+ renderer (default)")
endif()

# ── MSVC: /bigobj for sol2 heavy template instantiation ──────────────────────
# /EHsc : sémantiques d'unwinding C++ standard (fiabilise les try/catch — ex.
# boucle StudioApp::run) et supprime les ~196 warnings C4530 sur <chrono>/STL.
# /MP : autant de fichiers à la fois que le PC en supporte, un fichier avec sol2 prenant plus de 1 Go.
if(MSVC)
    cmake_host_system_information(RESULT _cores QUERY NUMBER_OF_LOGICAL_CORES)
    cmake_host_system_information(RESULT _memory QUERY TOTAL_PHYSICAL_MEMORY)      # en Mo
    math(EXPR _at_once "${_memory} / 3072")
    if(_at_once GREATER _cores)
        set(_at_once ${_cores})
    endif()
    if(_at_once LESS 1)
        set(_at_once 1)
    endif()
    set(BBFX_FILES_AT_ONCE ${_at_once} CACHE STRING "Fichiers compilés à la fois dans un projet Visual Studio")
    add_compile_options(/bigobj /EHsc /MP${BBFX_FILES_AT_ONCE})
endif()

# ── Détecteur d'erreurs mémoire (préréglage windows-asan) ─────────────────────
# Avant les dépendances compilées ici : tout le programme doit porter la même option.
option(BBFX_ASAN "Arrêter le programme à la première erreur mémoire (MSVC)" OFF)
if(BBFX_ASAN)
    if(NOT MSVC)
        message(FATAL_ERROR "BBFX_ASAN : prévu pour MSVC")
    endif()
    add_compile_options(/fsanitize=address /Zi /Oy-)
    add_link_options(/DEBUG /INCREMENTAL:NO)
endif()

# ── sol2 : mêmes contrôles en Debug et en Release ───────────────────────────
# Sans ces options, un script qui se trompe d'argument affiche une erreur en Debug et
# plante en Release. Un nombre à virgule donné pour un entier est arrondi dans les deux.
add_compile_definitions(SOL_ALL_SAFETIES_ON=1 SOL_SAFE_NUMERICS=0 SOL_NO_CHECK_NUMBER_PRECISION=1)

# ── ogre-lua dependency (fetched from GitHub) ────────────────────────────────
# Override with: cmake -DFETCHCONTENT_SOURCE_DIR_OGRE-LUA=/path/to/local/ogre-lua
include(FetchContent)
FetchContent_Declare(ogre-lua
    GIT_REPOSITORY https://github.com/sebastien-jullien/ogre-lua.git
    GIT_TAG        v0.1.0-alpha
)
FetchContent_MakeAvailable(ogre-lua)

# ── Dear ImGui (docking branch) ──────────────────────────────────────────────
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.92.7-docking
    GIT_SHALLOW    TRUE            # 9 Mo de sources, sans les 127 Mo d'historique
)
FetchContent_MakeAvailable(imgui)

# Build imgui as a static library (core + backends used by bbfx-studio)
add_library(imgui_studio STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_studio PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${imgui_SOURCE_DIR}/misc/cpp
)
target_link_libraries(imgui_studio PUBLIC SDL3::SDL3)
if(WIN32)
    target_link_libraries(imgui_studio PUBLIC opengl32)
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(imgui_studio PUBLIC OpenGL::GL)
endif()

# ── Dear ImGui Test Engine ────────────────────────────────────────────────────
FetchContent_Declare(imgui_test_engine
    GIT_REPOSITORY https://github.com/ocornut/imgui_test_engine.git
    GIT_TAG        d1ef3072ed915d4068732b86bcc7b7eb69fd9986   # main, 29/05/2026
)
FetchContent_MakeAvailable(imgui_test_engine)

# Add test engine sources to imgui_studio library
target_sources(imgui_studio PRIVATE
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_engine.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_context.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_coroutine.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_exporters.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_perftool.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_utils.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_capture_tool.cpp
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/imgui_te_ui.cpp
)
target_include_directories(imgui_studio PUBLIC
    ${imgui_test_engine_SOURCE_DIR}/imgui_test_engine
)
target_compile_definitions(imgui_studio PUBLIC
    IMGUI_ENABLE_TEST_ENGINE
    IMGUI_TEST_ENGINE_ENABLE_STD_FUNCTION
    IMGUI_TEST_ENGINE_ENABLE_COROUTINE_STDTHREAD_IMPL=1
)

# ── imgui-node-editor (thedmd) ────────────────────────────────────────────────
# imgui-node-editor requires imgui headers; point it to our FetchContent copy.
set(IMGUI_DIR ${imgui_SOURCE_DIR} CACHE PATH "ImGui source directory for imgui-node-editor" FORCE)

FetchContent_Declare(imgui_node_editor
    GIT_REPOSITORY https://github.com/thedmd/imgui-node-editor.git
    GIT_TAG        b302971455b3719ec9b5fb94b2f92d27c62b9ff0   # develop, 22/07/2024
)
FetchContent_MakeAvailable(imgui_node_editor)

# ── Patches imgui-node-editor for ImGui v1.92 compatibility ───────────────────
# 1) operator*(float, ImVec2) now defined natively in ImGui v1.92 — guard redefinition
# Une seule fois : récrire ces fichiers à chaque configuration recompilerait tout ce qui les inclut.
file(READ "${imgui_node_editor_SOURCE_DIR}/imgui_extra_math.inl" _ne_math)
string(FIND "${_ne_math}" "# if IMGUI_VERSION_NUM < 19200\ninline ImVec2 operator*(const float lhs" _ne_done)
if(_ne_done EQUAL -1)
    string(REPLACE
        "inline ImVec2 operator*(const float lhs, const ImVec2& rhs)\n{\n    return ImVec2(lhs * rhs.x, lhs * rhs.y);\n}"
        "# if IMGUI_VERSION_NUM < 19200\ninline ImVec2 operator*(const float lhs, const ImVec2& rhs)\n{\n    return ImVec2(lhs * rhs.x, lhs * rhs.y);\n}\n# endif"
        _ne_math "${_ne_math}")
    file(WRITE "${imgui_node_editor_SOURCE_DIR}/imgui_extra_math.inl" "${_ne_math}")
endif()

# 2) ImRect::Floor() removed in v1.92 — replace 2 in-place calls with manual floor
file(READ "${imgui_node_editor_SOURCE_DIR}/imgui_node_editor.cpp" _ne_cpp)
set(_ne_before "${_ne_cpp}")
string(REPLACE "newBounds.Floor();"
    "newBounds.Min = ImFloor(newBounds.Min); newBounds.Max = ImFloor(newBounds.Max);" _ne_cpp "${_ne_cpp}")
string(REPLACE "m_NodeRect.Floor();"
    "m_NodeRect.Min = ImFloor(m_NodeRect.Min); m_NodeRect.Max = ImFloor(m_NodeRect.Max);" _ne_cpp "${_ne_cpp}")
string(REPLACE "node->m_Bounds.Floor();"
    "node->m_Bounds.Min = ImFloor(node->m_Bounds.Min); node->m_Bounds.Max = ImFloor(node->m_Bounds.Max);" _ne_cpp "${_ne_cpp}")
string(REPLACE "node->m_GroupBounds.Floor();"
    "node->m_GroupBounds.Min = ImFloor(node->m_GroupBounds.Min); node->m_GroupBounds.Max = ImFloor(node->m_GroupBounds.Max);" _ne_cpp "${_ne_cpp}")
string(REPLACE "m_CurrentPin->m_Bounds.Floor();"
    "m_CurrentPin->m_Bounds.Min = ImFloor(m_CurrentPin->m_Bounds.Min); m_CurrentPin->m_Bounds.Max = ImFloor(m_CurrentPin->m_Bounds.Max);" _ne_cpp "${_ne_cpp}")
string(REPLACE "m_GroupBounds.Floor();"
    "m_GroupBounds.Min = ImFloor(m_GroupBounds.Min); m_GroupBounds.Max = ImFloor(m_GroupBounds.Max);" _ne_cpp "${_ne_cpp}")
if(NOT _ne_cpp STREQUAL _ne_before)
    file(WRITE "${imgui_node_editor_SOURCE_DIR}/imgui_node_editor.cpp" "${_ne_cpp}")
endif()

# imgui-node-editor creates a target named 'imgui-node-editor'
# Ensure it can find imgui headers (CMakeLists in the library uses IMGUI_DIR)
if(TARGET imgui-node-editor)
    target_include_directories(imgui-node-editor PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
endif()

# ── Dépendances via vcpkg ──────────────────────────────────────────────────────
find_package(OGRE  REQUIRED COMPONENTS Overlay)
find_package(SDL3  REQUIRED CONFIG)
find_package(sol2  REQUIRED CONFIG)
find_package(Lua   REQUIRED)
find_package(Ogg REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(rtmidi CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)                  # XML des fiches de lampes

# v3.5 Lot E/F/R dependencies
find_package(CURL       REQUIRED)                  # HTTP client (Lot E)
find_package(minizip-ng CONFIG REQUIRED)           # ZIP extraction (Lot F)
# v3.5 Lot Q — assimp for 3D model import (OBJ/FBX/glTF/...), stb for
# multi-frame GIF decoding. Both optional: the factories in
# src/media/*.cpp fall back to a Null path when the SDK is absent.
find_package(assimp     CONFIG QUIET)
find_path(STB_INCLUDE_DIR stb_image.h REQUIRED)
find_path(DRLIBS_INCLUDE_DIR dr_flac.h REQUIRED)       # WAV, FLAC et MP3
find_package(PkgConfig QUIET)
# libtheora doesn't have a CMake config — use manual find
find_path(THEORA_INCLUDE_DIR theora/theoradec.h)
find_library(THEORA_LIBRARY NAMES theora)
find_library(THEORADEC_LIBRARY NAMES theoradec)
find_library(THEORAENC_LIBRARY NAMES theoraenc REQUIRED)
if(NOT WIN32)
    find_package(OpenGL REQUIRED)
endif()

# ── Core library ─────────────────────────────────────────────────────────────
add_library(bbfx-core
    src/core/Gl.cpp
    src/core/Language.cpp
    src/core/PlainText.cpp
    src/core/KeptGlState.cpp
    src/core/AnyCaseFolder.cpp
    src/core/MeshNormals.cpp
    src/core/Meter.cpp
    src/core/Preload.cpp
    src/core/GraphicsMemory.cpp
    src/core/ShaderCache.cpp
    src/core/AnimationPort.cpp
    src/core/PortRef.cpp
    src/core/AnimationNode.cpp
    src/core/Animator.cpp
    src/core/PrimitiveNodes.cpp
    src/core/Engine.cpp
    src/core/StatsOverlay.cpp
    src/fx/MeshTexCoords.cpp
    src/fx/MeshSurfaces.cpp
    src/fx/SoftwareVertexShader.cpp
    src/fx/PerlinVertexShader.cpp
    src/fx/PerlinFxNode.cpp
    src/fx/MeshFxNode.cpp
    src/fx/DeformNode.cpp
    src/fx/TextureBlitter.cpp
    src/fx/OwnedTexture.cpp
    src/fx/TextureBlitterNode.cpp
    src/fx/WaveVertexShader.cpp
    src/fx/ColorShiftNode.cpp
    src/fx/ShaderFxNode.cpp
    src/fx/PostProcessEffect.cpp
    src/fx/PostProcessStack.cpp
    src/fx/Look.cpp
    src/fx/TextureBlendNode.cpp
    src/fx/TextureFeedbackNode.cpp
    src/fx/NoiseTextureNode.cpp
    src/fx/SpectrogramTextureNode.cpp
    src/fx/GrayscaleNode.cpp
    src/bindings/bbfx_bindings.cpp
    src/bindings/LuaJson.cpp
    src/bindings/ScoreScript.cpp
    src/bindings/show_bindings.cpp
    src/core/ParamSpec.cpp
    src/core/AssetManifest.cpp
    src/core/Sha256.cpp
    src/core/UserPaths.cpp
    src/core/ChildProgram.cpp
    src/core/KnownCode.cpp
    src/core/CrashDump.cpp
    src/core/AutomationData.cpp
    src/core/AutomationEngine.cpp
    src/input/KeyboardManager.cpp
    src/input/MouseManager.cpp
    src/input/GamepadManager.cpp
    src/input/GamepadNode.cpp
    src/input/GamepadMappingProfile.cpp
    src/input/InputManager.cpp
    src/input/StdinReader.cpp
    src/network/TcpServer.cpp
    src/network/Secret.cpp
    src/network/HttpClient.cpp
    src/network/HttpStream.cpp
    src/network/WebSocketClient.cpp
    src/network/ZipExtractor.cpp
    # v3.5 Lot M — Art-Net listener singleton (UDP 6454). Core because the
    # Lua bindings in bbfx-core access it directly.
    src/network/ArtnetInput.cpp
    src/light/FixtureProfile.cpp
    src/light/FixtureLibrary.cpp
    src/light/FixtureImport.cpp
    src/light/ZipBox.cpp
    src/light/FixtureDraft.cpp
    src/light/BodyPieces.cpp
    src/light/QlcImport.cpp
    src/light/GdtfImport.cpp
    src/bindings/fixture_bindings.cpp
    src/light/LightLayer.cpp
    src/light/LightBlend.cpp
    src/light/FixtureSignal.cpp
    src/light/LampLayout.cpp
    src/light/Desk.cpp
    src/light/DmxSocket.cpp
    src/light/ArtnetWire.cpp
    src/light/SacnWire.cpp
    src/light/DmxUniverses.cpp
    src/light/DmxSender.cpp
    src/light/DmxReceiver.cpp
    src/light/DmxTape.cpp
    src/light/DmxRecorder.cpp
    # v3.5 Lot M — UdpServer + OscMessage + OscBus are dependencies of the
    # bbfx.osc.* bindings in bbfx-core. They are pure network code (no
    # Studio dependency) so it's safe to ship them here — bbfx-studio
    # continues to link them transitively via bbfx-core.
    src/network/UdpServer.cpp
    src/osc/OscMessage.cpp
    src/osc/OscBus.cpp
    src/osc/OscReceiver.cpp
    # v3.5 Lot M — MIDI stack moved to bbfx-core so bbfx_bindings.cpp can
    # reference it from the headless executable as well. rtmidi is linked
    # into bbfx-core a few lines below.
    src/midi/MidiDeviceManager.cpp
    src/midi/MidiDriver.cpp
    src/midi/MidiLearnManager.cpp
    src/midi/MidiClock.cpp
    src/midi/MidiClockGenerator.cpp
    src/midi/MappingProfile.cpp
    # v3.5 Lot M — Texture sharing receiver. OGRE-only dependency, fits in
    # core without pulling ImGui or any Studio infra.
    src/studio/TextureShareReceiver.cpp
    # v3.5 Lot N — noise + tempo + timeline (all pure C++ + OGRE texture)
    src/procedural/NoiseGenerator.cpp
    src/timing/TempoManager.cpp
    src/timing/LuaTimeline.cpp
    # v3.5 Lot R — procedural geometry + SDF + L-system
    src/procedural/GeometryGenerator.cpp
    src/procedural/SDFPrimitives.cpp
    src/procedural/LSystem.cpp
    # MeshGenerator moved to bbfx-core so GeometryGenerator can delegate
    # to its primitive builders without a reverse dependency on
    # bbfx-studio. Pure OGRE + std, no ImGui or Studio infra.
    src/studio/generators/MeshGenerator.cpp
    # v3.5 Lot Q — media pipeline (ffmpeg subprocess + image loader +
    # sequence player + assimp-backed mesh import). All optional — the
    # factories fall back to an inert handle when the backend is absent.
    src/media/FFmpegBridge.cpp
    src/media/ImageLoader.cpp
    src/media/SequencePlayer.cpp
    src/media/MeshImporter.cpp
    # Dedicated TU for the stb_image implementation (see comments inside).
    src/media/stb_image_impl.cpp
    src/audio/AudioCapture.cpp
    src/audio/AudioAnalyzer.cpp
    src/audio/BeatDetector.cpp
    # Morceau de musique : lecture, analyse, transport et partition.
    src/audio/AudioClip.cpp
    src/audio/MusicPlayer.cpp
    src/audio/TrackMap.cpp
    src/audio/TrackAnalysis.cpp
    src/audio/Music.cpp
    src/audio/MusicNode.cpp
    src/audio/Sound.cpp
    src/core/Transport.cpp
    src/core/Stage.cpp
    src/core/Score.cpp
    src/video/OggReader.cpp
    src/video/TheoraSeekMap.cpp
    src/video/TheoraReader.cpp
    src/video/TheoraWriter.cpp
    src/video/TheoraBlitter.cpp
    src/video/TheoraClip.cpp
    src/video/ClipOpening.cpp
    src/video/Cameras.cpp
    src/video/TextureCrossfader.cpp
    src/video/TheoraClipNode.cpp
    src/video/PictureLook.cpp
    src/fx/Picture.cpp
    src/fx/SmallPicture.cpp
    src/record/InputRecorder.cpp
    src/record/InputPlayer.cpp
    src/record/VideoExporter.cpp
    src/record/VideoEncoder.cpp
    src/record/VideoImport.cpp
    src/plugin/PluginManifest.cpp
    src/plugin/PluginValidator.cpp
    src/plugin/PluginManager.cpp
    src/plugin/PluginRegistry.cpp
    src/plugin/PluginSandbox.cpp
    src/plugin/PluginNode.cpp
    src/plugin/PluginSandboxApi.cpp
    src/plugin/InspectorWidgetRegistry.cpp
    src/plugin/PluginErrorLog.cpp
    src/plugin/CommunityIndex.cpp
    src/plugin/DeepLinkHandler.cpp
    src/plugin/DeepLinkRegistry.cpp
    src/plugin/GithubReactionsFetcher.cpp
    src/plugin/PluginAuthoringBackend.cpp
    src/plugin/PluginHotReloader.cpp
    src/plugin/GitHubPublisher.cpp
    # ResourceEnumerator is used by PluginManager::load/unload to invalidate
    # the AssetBrowser cache when plugins come or go. Pure OGRE dependency,
    # fits naturally in core alongside NodeTypeRegistry.
    src/studio/MaterialEdits.cpp
    src/studio/ResourceEnumerator.cpp
    # SettingsManager is used by PluginManager to persist enabled plugins
    # across sessions (auto-enable at startup). Pure nlohmann/json dep,
    # already available in core.
    src/studio/SettingsManager.cpp
    # SceneObjectNode is referenced by PerlinFxNode + WaveVertexShader (both
    # in bbfx-core) via SceneObjectNode::isNodeVisible(). It has no Studio-
    # specific dependencies (only AnimationNode/Ogre headers), so it lives
    # in core even though the file sits under src/studio/nodes/ for
    # historical reasons.
    src/studio/nodes/SceneObjectNode.cpp
    src/studio/nodes/Covering.cpp
    src/studio/nodes/FacesNode.cpp          # habille les faces d'un SceneObjectNode
    src/studio/render/LaidPicture.cpp
    src/studio/render/Matter.cpp
    src/studio/nodes/EntityRef.cpp
    # NodeTypeRegistry is needed in core because the plugin sandbox API
    # (src/plugin/PluginSandboxApi.cpp) has to register custom node types
    # even when the headless engine is used. It only depends on ImGui for
    # the ImVec4 colour field — imgui is header-only so core just needs the
    # include path (target_include_directories below).
    src/studio/NodeTypeRegistry.cpp
)

target_include_directories(bbfx-core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${LUA_INCLUDE_DIR}
    # NodeTypeRegistry.h uses ImVec4 from imgui.h (header-only); expose the
    # include path so bbfx-core compiles without linking imgui_studio.
    ${imgui_SOURCE_DIR}
)

target_link_libraries(bbfx-core PUBLIC
    OgreMain
    OgreOverlay
    OgreRTShaderSystem
    SDL3::SDL3
    sol2::sol2
    ${LUA_LIBRARIES}
    ogre-lua
    Ogg::ogg
    nlohmann_json::nlohmann_json
    CURL::libcurl
    MINIZIP::minizip-ng
    pugixml::pugixml
    # v3.5 Lot M — MIDI now lives in bbfx-core (bindings reference it).
    RtMidi::rtmidi
)
if(WIN32)
    target_link_libraries(bbfx-core PUBLIC opengl32)        # core/Gl.cpp dessine sans passer par OGRE
else()
    target_link_libraries(bbfx-core PUBLIC OpenGL::GL ${CMAKE_DL_LIBS})
endif()
# v3.5 Lot Q — optional assimp + stb
if(TARGET assimp::assimp)
    target_link_libraries(bbfx-core PUBLIC assimp::assimp)
    target_compile_definitions(bbfx-core PUBLIC BBFX_HAS_ASSIMP)
    message(STATUS "BBFx: assimp enabled (3D model import)")
else()
    message(STATUS "BBFx: assimp disabled (3D model import = Null fallback)")
endif()
target_include_directories(bbfx-core PUBLIC ${STB_INCLUDE_DIR})
target_include_directories(bbfx-core PRIVATE ${DRLIBS_INCLUDE_DIR})
target_compile_definitions(bbfx-core PUBLIC BBFX_HAS_STB)
if(THEORA_LIBRARY AND THEORADEC_LIBRARY)
    target_link_libraries(bbfx-core PUBLIC ${THEORA_LIBRARY} ${THEORADEC_LIBRARY} ${THEORAENC_LIBRARY})
    target_include_directories(bbfx-core PRIVATE ${THEORA_INCLUDE_DIR})
endif()

# ── Exécutable principal (headless) ───────────────────────────────────────────
add_executable(bbfx src/main.cpp)
if(MSVC)
    target_sources(bbfx PRIVATE src/bbfx.manifest src/bbfx.rc)
endif()
target_link_libraries(bbfx PRIVATE bbfx-core)

# ── Pont entre BBFx et un programme d'IA (MCP) ────────────────────────────────
# Ni OGRE ni interface : un petit programme, qui ne parle qu'à BBFx, sur ce PC.
add_executable(bbfx-mcp
    $<$<BOOL:${MSVC}>:src/bbfx.manifest>
    src/mcp/main.cpp
    src/mcp/Bridge.cpp
    src/network/LineClient.cpp
    src/network/Secret.cpp
    src/core/Sha256.cpp
    src/core/PlainText.cpp
    src/studio/assistant/Catalogue.cpp
    src/studio/assistant/Documentation.cpp
)
target_link_libraries(bbfx-mcp PRIVATE nlohmann_json::nlohmann_json)
if(WIN32)
    target_link_libraries(bbfx-mcp PRIVATE ws2_32 crypt32 advapi32)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(bbfx-mcp PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()

# Un faux Claude Code et un faux Codex, pour la recette seulement : ni compilés d'office, ni livrés.
foreach(_fake bbfx-fake-claude bbfx-fake-codex)
    add_executable(${_fake} EXCLUDE_FROM_ALL
        tests/fake_agent.cpp
        src/mcp/Bridge.cpp
        src/network/LineClient.cpp
        src/network/Secret.cpp
        src/core/Sha256.cpp
        src/core/PlainText.cpp
        src/studio/assistant/Catalogue.cpp
        src/studio/assistant/Documentation.cpp
    )
    target_link_libraries(${_fake} PRIVATE nlohmann_json::nlohmann_json)
    if(WIN32)
        target_link_libraries(${_fake} PRIVATE ws2_32 crypt32 advapi32)
    else()
        target_link_libraries(${_fake} PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
    endif()
endforeach()

# ── Windows-specific link libraries ──────────────────────────────────────────
if(WIN32)
    target_link_libraries(bbfx-core PUBLIC xinput winmm imm32 ws2_32 shell32 ole32 crypt32 dxgi dbghelp)
endif()

# ── BBFx Studio (ImGui GUI application) ───────────────────────────────────────
add_executable(bbfx-studio
    $<$<BOOL:${MSVC}>:src/bbfx.manifest>
    $<$<BOOL:${MSVC}>:src/bbfx.rc>
    src/studio/main_studio.cpp
    src/studio/StudioApp.cpp
    src/studio/StudioProject.cpp
    src/studio/StudioNodeTypes.cpp
    src/studio/StudioDialogs.cpp
    src/studio/StudioTests.cpp
    src/studio/FileDialogs.cpp
    src/studio/assistant/Catalogue.cpp
    src/studio/assistant/Cards.cpp
    src/studio/assistant/Channel.cpp
    src/studio/assistant/Photographer.cpp
    src/studio/assistant/Pointer.cpp
    src/studio/assistant/Tools.cpp
    src/studio/assistant/ToolsSee.cpp
    src/studio/assistant/ToolsFind.cpp
    src/studio/assistant/ToolsBuild.cpp
    src/studio/assistant/ToolsPlay.cpp
    src/studio/assistant/ToolsFiles.cpp
    src/studio/assistant/ToolsLight.cpp
    src/studio/assistant/Documentation.cpp
    src/studio/assistant/Provider.cpp
    src/studio/assistant/Programs.cpp
    src/studio/assistant/Service.cpp
    src/studio/assistant/Conversations.cpp
    src/studio/assistant/Assistant.cpp
    src/studio/StudioEngine.cpp
    # v3.5 Lot P — ImGui Lua bindings + script-panel registry
    src/studio/bbfx_imgui_bindings.cpp
    src/studio/ScriptPanelRegistry.cpp
    # NodeTypeRegistry.cpp + ResourceEnumerator.cpp + SettingsManager.cpp moved to bbfx-core above
    src/studio/TextureThumbnailCache.cpp
    src/studio/ShaderPreviewRenderer.cpp
    src/studio/DagSnapshot.cpp
    src/studio/ToastSystem.cpp
    src/studio/dialogs/PermissionPromptDialog.cpp
    src/studio/dialogs/PluginInstall.cpp
    src/studio/panels/PluginManagerPanel.cpp
    src/studio/panels/PluginErrorsPanel.cpp
    src/studio/panels/CommunityBrowserPanel.cpp
    src/studio/panels/CommandPalette.cpp
    src/studio/panels/AuthorProfilePanel.cpp
    src/studio/panels/GamepadPanel.cpp
    src/studio/panels/PluginAuthoringDialog.cpp
    src/studio/MarkdownRenderer.cpp
    src/studio/OpenExternal.cpp
    # MIDI stack + OscMessage.cpp + UdpServer.cpp moved to bbfx-core
    # (v3.5 Lot M).
    src/studio/nodes/MidiInputNode.cpp
    src/studio/nodes/MidiOutputNode.cpp
    src/studio/nodes/OscInputNode.cpp
    src/studio/nodes/OscOutputNode.cpp
    src/studio/nodes/NdiOutputNode.cpp
    src/studio/Debugger.cpp
    src/studio/Autotest.cpp
    src/studio/PresetLoader.cpp
    src/studio/SceneCode.cpp
    src/studio/TestHooks.cpp
    src/studio/AssistantHooks.cpp
    src/studio/CameraConsent.cpp
    src/studio/CameraHooks.cpp
    src/studio/LearnBindingManager.cpp
    # MeshGenerator.cpp moved to bbfx-core (v3.5 Lot R).
    # SceneObjectNode.cpp moved to bbfx-core above
    src/studio/nodes/LightNode.cpp
    src/studio/render/FirstStart.cpp
    src/studio/render/HdrChain.cpp
    src/studio/render/ShadowMaterials.cpp
    src/studio/render/StageLight.cpp
    src/studio/render/StageField.cpp
    src/studio/render/FixtureBodies.cpp
    src/studio/render/Surroundings.cpp
    src/studio/nodes/EnvironmentNode.cpp
    src/studio/nodes/LightRigNode.cpp
    src/studio/nodes/FixtureNode.cpp
    src/studio/nodes/TrussNode.cpp
    src/studio/nodes/LightPatternNode.cpp
    src/studio/nodes/LightPatterns.cpp
    src/studio/nodes/LightDrawings.cpp
    src/studio/nodes/LightEar.cpp
    src/studio/nodes/LitGroup.cpp
    src/studio/LayerHooks.cpp
    src/studio/nodes/PictureLightsNode.cpp
    src/studio/nodes/LightGroupNode.cpp
    src/studio/nodes/DmxInputNode.cpp
    src/studio/nodes/DmxOutputNode.cpp
    src/studio/nodes/DmxTapeNode.cpp
    src/studio/panels/LightsPanel.cpp
    src/studio/panels/LightDeskBar.cpp
    src/studio/panels/DmxTapeBar.cpp
    src/studio/LightConsent.cpp
    src/studio/LightRig.cpp
    src/studio/LightPatch.cpp
    src/studio/LightLooks.cpp
    src/studio/LightHooks.cpp
    src/studio/DmxHooks.cpp
    src/studio/FixtureHooks.cpp
    src/studio/FieldProbe.cpp
    src/studio/nodes/SwarmNode.cpp
    src/studio/nodes/GpuParticleNode.cpp
    src/studio/nodes/TextNode.cpp
    src/studio/nodes/ControlsNode.cpp
    src/studio/nodes/PaletteNode.cpp
    src/studio/nodes/RibbonNode.cpp
    src/studio/nodes/SculptNode.cpp
    src/studio/nodes/TunnelNode.cpp
    src/studio/nodes/WorldNode.cpp
    src/studio/nodes/GraphicNode.cpp
    src/studio/nodes/FluidNode.cpp
    src/studio/nodes/LiveCameraNode.cpp
    src/studio/nodes/SilhouetteNode.cpp
    src/studio/nodes/TunnelWay.cpp
    src/studio/render/Fonts.cpp
    src/studio/render/WordPicture.cpp
    src/studio/render/PointCloud.cpp
    src/studio/render/Shapes.cpp
    src/studio/nodes/ShotNode.cpp
    src/studio/ShowCamera.cpp
    src/studio/nodes/FullscreenOverlayNode.cpp
    src/studio/nodes/TextureCycleNode.cpp
    src/studio/nodes/TextureSetNode.cpp
    src/studio/nodes/VideoCrossfadeNode.cpp
    src/studio/nodes/MaterialAnimNode.cpp
    src/studio/nodes/VideoLibraryNode.cpp
    src/studio/nodes/BillboardLayerNode.cpp
    src/studio/nodes/JoystickRouterNode.cpp
    src/studio/nodes/VideoSlicerNode.cpp
    src/studio/nodes/MultiTextureBankNode.cpp
    src/studio/nodes/ArtnetVideoMapperNode.cpp
    src/studio/nodes/ParticleNode.cpp
    src/studio/nodes/PostProcessNode.cpp
    src/studio/nodes/TextureNode.cpp
    src/studio/nodes/MaterialNode.cpp
    src/studio/nodes/MaterialBridgeNode.cpp
    src/studio/nodes/CameraNode.cpp
    src/studio/nodes/SkyboxNode.cpp
    src/studio/nodes/FogNode.cpp
    src/studio/nodes/BeatTriggerNode.cpp
    src/studio/nodes/MathNode.cpp
    src/studio/nodes/MixerNode.cpp
    src/studio/nodes/MapperNode.cpp
    src/studio/nodes/TriggerNode.cpp
    src/studio/nodes/SplitterNode.cpp
    src/studio/nodes/StepSequencerNode.cpp
    src/studio/nodes/SceneNode.cpp
    src/studio/ScoreRunner.cpp
    src/studio/ShowConsole.cpp
    src/studio/gallery/Contents.cpp
    src/studio/gallery/Previews.cpp
    src/studio/gallery/GalleryPanel.cpp
    src/studio/gallery/GuidePanel.cpp
    src/studio/gallery/ShowRoom.cpp
    src/studio/panels/ScoreTrack.cpp
    src/studio/panels/MusicPanel.cpp
    src/studio/panels/MeterPanel.cpp
    src/studio/panels/LookPanel.cpp
    src/studio/panels/DocumentationPanel.cpp
    src/studio/panels/AssistantPanel.cpp
    src/studio/panels/AssistantSetUp.cpp
    src/studio/nodes/MissingNode.cpp
    src/studio/commands/CommandManager.cpp
    src/studio/commands/NodeCommands.cpp
    src/studio/commands/LinkCommands.cpp
    src/studio/commands/EditCommands.cpp
    src/studio/commands/ChordCommands.cpp
    src/studio/commands/PluginCommands.cpp
    src/studio/commands/GraphCommands.cpp
    src/studio/panels/ViewportPanel.cpp
    src/studio/panels/NodeEditorPanel.cpp
    src/studio/panels/InspectorPanel.cpp
    src/studio/panels/TimelinePanel.cpp
    src/studio/panels/PresetBrowserPanel.cpp
    src/studio/panels/ShaderGalleryPanel.cpp
    src/studio/panels/MaterialEditorPanel.cpp
    src/studio/panels/UndoHistoryPanel.cpp
    src/studio/panels/MidiActivityPanel.cpp
    src/studio/panels/MidiMappingPanel.cpp
    src/studio/panels/EffectRackPanel.cpp
    src/studio/panels/OutputManagerPanel.cpp
    src/studio/OutputManager.cpp
    src/studio/WarpProfile.cpp
    src/studio/BlendProfile.cpp
    src/studio/GridWarpProfile.cpp
    src/studio/WarpWizard.cpp
    src/studio/SurfaceMap.cpp
    src/studio/ZoneSnapshot.cpp
    src/studio/panels/SurfaceEditorPanel.cpp
    src/studio/panels/NetworkPanel.cpp
    src/studio/panels/MasterViewPanel.cpp
    src/studio/TextureShareSender.cpp
    src/studio/SpoutTextureSender.cpp
    src/studio/DmaBufTextureSender.cpp
    # TextureShareReceiver.cpp moved to bbfx-core (v3.5 Lot M).
    src/studio/nodes/TextureShareOutputNode.cpp
    src/studio/nodes/ArtnetOutputNode.cpp
    src/studio/nodes/ArtnetInputNode.cpp
    src/network/Door.cpp
    src/network/LineClient.cpp
    src/network/LinkClock.cpp
    src/network/ShowLink.cpp
    src/studio/CommandPort.cpp
    src/studio/SharedShow.cpp
    src/studio/NetworkConsole.cpp
    src/studio/StageState.cpp
    src/studio/Takes.cpp
    src/studio/panels/TakesMenu.cpp
    src/record/Take.cpp
    src/studio/nodes/WarpNode.cpp
    src/studio/nodes/BlendNode.cpp
    src/studio/panels/OscBrowserPanel.cpp
    src/studio/panels/PerformanceModePanel.cpp
    src/studio/panels/ConsolePanel.cpp
    src/studio/panels/SetEditorPanel.cpp
    src/studio/panels/CompositorStackPanel.cpp
    src/studio/viewport/ViewportCameraController.cpp
    src/studio/viewport/ViewportPicker.cpp
    src/studio/viewport/ViewportGrid.cpp
    src/studio/viewport/ViewportGizmo.cpp
    src/studio/viewport/ViewportToolbar.cpp
    src/studio/commands/TransformCommands.cpp
    src/studio/commands/SceneCommands.cpp
    src/studio/panels/SceneHierarchyPanel.cpp
    src/studio/panels/AssetBrowserPanel.cpp
    src/studio/panels/LearnPanel.cpp
    src/studio/project/NodeState.cpp
    src/studio/project/ProjectSerializer.cpp
    src/studio/project/ExportDialog.cpp
    src/studio/project/ShowExporter.cpp
    # imgui-node-editor (compiled directly — FetchContent target unreliable)
    ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor.cpp
    ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor_api.cpp
    ${imgui_node_editor_SOURCE_DIR}/imgui_canvas.cpp
    ${imgui_node_editor_SOURCE_DIR}/crude_json.cpp
)
target_include_directories(bbfx-studio PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    ${imgui_node_editor_SOURCE_DIR}
)
target_compile_definitions(bbfx-studio PRIVATE IMGUI_DEFINE_MATH_OPERATORS)
if(BBFX_HAS_SPOUT)
    target_compile_definitions(bbfx-studio PRIVATE BBFX_HAS_SPOUT)
endif()
if(BBFX_HAS_DMABUF)
    target_compile_definitions(bbfx-studio PRIVATE BBFX_HAS_DMABUF)
    target_link_libraries(bbfx-studio PRIVATE ${EGL_LIBRARIES} ${GBM_LIBRARIES})
    target_include_directories(bbfx-studio PRIVATE ${EGL_INCLUDE_DIRS} ${GBM_INCLUDE_DIRS})
endif()
add_subdirectory(cmake/optimized)
target_link_libraries(bbfx-studio PRIVATE
    bbfx-core
    bbfx-pictures
    imgui_studio
    nlohmann_json::nlohmann_json
    RtMidi::rtmidi
)
if(WIN32)
    target_link_libraries(bbfx-studio PRIVATE opengl32 comdlg32)
    set_target_properties(bbfx-studio PROPERTIES WIN32_EXECUTABLE FALSE)
endif()

# ── Fichiers d'exécution : lua, resources, data, tests ───────────────────────
# Synchronisés à chaque compilation, même quand aucun exécutable n'est relié.
# Voir cmake/SyncRuntimeFiles.cmake : un fichier retiré des sources disparaît de
# la sortie, un fichier posé à la main y reste.
if(CMAKE_CONFIGURATION_TYPES)
    set(BBFX_RUNTIME_DIR "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
else()
    set(BBFX_RUNTIME_DIR "${CMAKE_CURRENT_BINARY_DIR}")
endif()
# Plugins OGRE : copiés ici une seule fois. Deux copies simultanées par bbfx et bbfx-studio
# faisaient échouer la compilation au hasard.
set(BBFX_PLUGIN_COPY)
if(WIN32)
    cmake_path(GET OGRE_PLUGIN_DIR PARENT_PATH _ogre_prefix)
    cmake_path(GET _ogre_prefix PARENT_PATH _ogre_prefix)
    foreach(_plugins "${OGRE_PLUGIN_DIR}" "${_ogre_prefix}/debug/plugins/ogre")
        if(EXISTS "${_plugins}")
            list(APPEND BBFX_PLUGIN_COPY COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                "${_plugins}" "${BBFX_RUNTIME_DIR}")
        endif()
    endforeach()
else()
    # Dans `lib`, où le paquet les met aussi (Engine::loadOgrePlugins).
    list(APPEND BBFX_PLUGIN_COPY COMMAND ${CMAKE_COMMAND} -E copy_directory "${OGRE_PLUGIN_DIR}" "${BBFX_RUNTIME_DIR}/lib")
    # Les noms des fonctions restent lisibles dans la trace d'un arrêt brutal (CrashDump.cpp), et les
    # bibliothèques du paquet se trouvent à côté du programme.
    set_target_properties(bbfx bbfx-studio PROPERTIES ENABLE_EXPORTS ON INSTALL_RPATH "$ORIGIN/lib")
endif()
if(BBFX_ASAN)
    cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH _compiler_dir)
    list(APPEND BBFX_PLUGIN_COPY COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_compiler_dir}/clang_rt.asan_dynamic-x86_64.dll" "${BBFX_RUNTIME_DIR}")
endif()
add_custom_target(bbfx-runtime-files
    ${BBFX_PLUGIN_COPY}
    COMMAND ${CMAKE_COMMAND}
        "-DSRC=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DDST=${BBFX_RUNTIME_DIR}"
        "-DDIRS=lua|resources|data|tests"
        "-DFILES=resources.cfg"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SyncRuntimeFiles.cmake"
    VERBATIM
    COMMENT "Synchronisation des scripts et des ressources"
)
add_dependencies(bbfx bbfx-runtime-files)
add_dependencies(bbfx-studio bbfx-runtime-files bbfx-mcp)       # l'assistant du Studio passe par le pont

# ── Avertissements ────────────────────────────────────────────────────────────
# Le code de BBFx se compile au niveau 4 et un avertissement arrête la compilation.
# Celui des bibliothèques, inclus entre chevrons, n'est pas jugé.
# Avec Visual Studio 2019, celui du projet. Un compilateur plus récent a d'autres avertissements : il les montre et continue.
set(_strict OFF)
if(MSVC AND MSVC_VERSION LESS 1930)
    set(_strict ON)
endif()
option(BBFX_WARNINGS_AS_ERRORS "Un avertissement arrête la compilation" ${_strict})
if(MSVC)
    foreach(_target bbfx-core bbfx bbfx-studio bbfx-mcp bbfx-pictures)
        target_compile_definitions(${_target} PRIVATE _CRT_SECURE_NO_WARNINGS)   # fonctions C standard, gardées pour Linux
        target_compile_options(${_target} PRIVATE /W4 /external:anglebrackets /external:W0 $<$<BOOL:${BBFX_WARNINGS_AS_ERRORS}>:/WX>)
        target_include_directories(${_target} SYSTEM PRIVATE ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends ${imgui_SOURCE_DIR}/misc/cpp ${imgui_node_editor_SOURCE_DIR})
    endforeach()
    set_source_files_properties(
        ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor.cpp ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor_api.cpp
        ${imgui_node_editor_SOURCE_DIR}/imgui_canvas.cpp ${imgui_node_editor_SOURCE_DIR}/crude_json.cpp
        PROPERTIES COMPILE_OPTIONS "/W0;/WX-")
endif()

# ── En-tête précompilé ────────────────────────────────────────────────────────
# Ceux de la bibliothèque standard, d'OGRE, de sol2 et de json sont lus une fois par programme, et non une fois par fichier.
# Chaque fichier garde ses propres `#include` : compiler avec « OFF » le vérifie.
option(BBFX_PRECOMPILED_HEADERS "Lire une seule fois les en-têtes des bibliothèques" ON)
if(BBFX_PRECOMPILED_HEADERS)
    set(_often
        <algorithm> <array> <atomic> <chrono> <cmath> <cstdint> <cstdio> <cstdlib> <cstring> <deque> <filesystem> <format> <fstream>
        <functional> <future> <iostream> <map> <memory> <mutex> <optional> <set> <sstream> <stdexcept> <string> <string_view> <thread>
        <unordered_map> <utility> <vector>
        <nlohmann/json.hpp> <sol/sol.hpp>
        <OgreCamera.h> <OgreEntity.h> <OgreMaterialManager.h> <OgreMeshManager.h> <OgrePass.h> <OgreResourceGroupManager.h> <OgreSceneManager.h>
        <OgreSceneNode.h> <OgreSubMesh.h> <OgreTechnique.h> <OgreTextureManager.h>)
    target_precompile_headers(bbfx-core PRIVATE ${_often})
    target_precompile_headers(bbfx-studio PRIVATE ${_often} <imgui.h>)
    set_source_files_properties(
        ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor.cpp ${imgui_node_editor_SOURCE_DIR}/imgui_node_editor_api.cpp
        ${imgui_node_editor_SOURCE_DIR}/imgui_canvas.cpp ${imgui_node_editor_SOURCE_DIR}/crude_json.cpp
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

# ── Tests ─────────────────────────────────────────────────────────────────────
enable_testing()

add_test(
    NAME test_regression
    COMMAND $<TARGET_FILE:test_runner> --headless
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/lua/test_regression.lua"
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:test_runner>"
)

# ── Installation ──────────────────────────────────────────────────────────────
# Un dossier autonome : programmes, bibliothèques, lua, resources et data côte à côte.
# BBFx y trouve tout d'après l'emplacement de l'exécutable et n'y écrit jamais rien.
#   cmake --build <dossier> --config Release --target package
set(BBFX_INSTALL_DIR ".")
set(BBFX_LICENSES_DIR "licenses")
if(WIN32)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ".")
    include(InstallRequiredSystemLibraries)   # le PC peut ne pas avoir les bibliothèques de Visual C++
endif()
install(TARGETS bbfx-studio bbfx bbfx-mcp RUNTIME DESTINATION "${BBFX_INSTALL_DIR}")
foreach(_folder lua resources data)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_folder}" DESTINATION "${BBFX_INSTALL_DIR}"
        PATTERN "CVS" EXCLUDE PATTERN "tests" EXCLUDE PATTERN "dbg_autotest.lua" EXCLUDE
        REGEX "/video/.*\\.dll$" EXCLUDE)
endforeach()
# La documentation en texte : l'assistant y cherche, même sans Internet.
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/docs/documentation" DESTINATION docs FILES_MATCHING PATTERN "*.md"
    PATTERN "site" EXCLUDE PATTERN "outils" EXCLUDE PATTERN "images" EXCLUDE PATTERN "donnees" EXCLUDE PATTERN "_*" EXCLUDE)
install(FILES resources.cfg LICENSE CHANGELOG.md DESTINATION "${BBFX_INSTALL_DIR}")
# Le README du paquet : un lien vers une page qui n'est pas livrée mène au dépôt en ligne.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS README.md)
file(READ README.md _readme)
string(REGEX REPLACE "\\]\\((docs/documentation/|resources/|LICENSE|CHANGELOG\\.md)" "](\\\\\\1" _readme "${_readme}")      # livrés : mis de côté
string(REGEX REPLACE "\\]\\(([A-Za-z.][^):]*)\\)" "](https://github.com/sebastien-jullien/bbfx-revival/blob/main/\\1)" _readme "${_readme}")
string(REPLACE "](\\" "](" _readme "${_readme}")
string(REGEX REPLACE "/blob/main/([^)]*\\.(jpg|png|gif|webp))\\)" "/raw/main/\\1)" _readme "${_readme}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/package/README.md" "${_readme}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/package/README.md" DESTINATION "${BBFX_INSTALL_DIR}")
# Les licences des bibliothèques livrées avec le programme : la plupart demandent à l'accompagner.
file(GLOB _licences "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/*/copyright")
foreach(_licence ${_licences})
    get_filename_component(_library "${_licence}" DIRECTORY)
    get_filename_component(_library "${_library}" NAME)
    if(NOT _library MATCHES "^(vcpkg-|sdl2$)")        # SDL2 ne sert qu'à une partie d'OGRE qui n'est pas livrée
        install(FILES "${_licence}" DESTINATION "${BBFX_LICENSES_DIR}" RENAME "${_library}.txt")
    endif()
endforeach()
install(FILES "${ogre-lua_SOURCE_DIR}/LICENSE" DESTINATION "${BBFX_LICENSES_DIR}" RENAME ogre-lua.txt)
install(FILES "${imgui_SOURCE_DIR}/LICENSE.txt" DESTINATION "${BBFX_LICENSES_DIR}" RENAME imgui.txt)
install(FILES "${imgui_test_engine_SOURCE_DIR}/imgui_test_engine/LICENSE.txt" DESTINATION "${BBFX_LICENSES_DIR}" RENAME imgui-test-engine.txt)
install(FILES "${imgui_node_editor_SOURCE_DIR}/LICENSE" DESTINATION "${BBFX_LICENSES_DIR}" RENAME imgui-node-editor.txt)
if(WIN32)
    # Les greffons d'OGRE sont chargés par leur nom : eux et les bibliothèques des deux programmes.
    install(CODE "
        set(_built \"$<TARGET_FILE_DIR:bbfx-studio>\")
        set(_plugins)
        foreach(_name RenderSystem_GL3Plus RenderSystem_Direct3D11 Plugin_ParticleFX Plugin_OctreeSceneManager Codec_STBI)
            list(APPEND _plugins \"\${_built}/\${_name}.dll\")
        endforeach()
        file(GET_RUNTIME_DEPENDENCIES
            EXECUTABLES \"$<TARGET_FILE:bbfx-studio>\" \"$<TARGET_FILE:bbfx>\" \"$<TARGET_FILE:bbfx-mcp>\"
            MODULES \${_plugins}
            RESOLVED_DEPENDENCIES_VAR _found UNRESOLVED_DEPENDENCIES_VAR _missing
            DIRECTORIES \"\${_built}\"
            PRE_EXCLUDE_REGEXES \"^api-ms-\" \"^ext-ms-\"
            POST_EXCLUDE_REGEXES \"[Ss]ystem32\" \"[Ss]ys[Ww][Oo][Ww]64\" \"[Ww]in[Ss]x[Ss]\")
        if(_missing)
            message(FATAL_ERROR \"Bibliothèques introuvables : \${_missing}\")
        endif()
        file(INSTALL \${_plugins} \${_found} DESTINATION \"\${CMAKE_INSTALL_PREFIX}/${BBFX_INSTALL_DIR}\")
    ")
else()
    # Les bibliothèques de vcpkg et les greffons d'OGRE vont dans `lib`. Celles du système (libc, pilote
    # graphique, X11, son) restent au système : les siennes vont avec sa carte et son bureau, et lisent ses réglages.
    # Les greffons partent de leur place chez vcpkg : c'est de là qu'ils trouvent leurs bibliothèques.
    install(CODE "
        set(_plugins)
        foreach(_name RenderSystem_GL3Plus Plugin_ParticleFX Plugin_OctreeSceneManager Codec_STBI)
            list(APPEND _plugins \"${OGRE_PLUGIN_DIR}/\${_name}.so\")
        endforeach()
        file(GET_RUNTIME_DEPENDENCIES
            EXECUTABLES \"$<TARGET_FILE:bbfx-studio>\" \"$<TARGET_FILE:bbfx>\" \"$<TARGET_FILE:bbfx-mcp>\"
            MODULES \${_plugins}
            RESOLVED_DEPENDENCIES_VAR _found UNRESOLVED_DEPENDENCIES_VAR _missing
            DIRECTORIES \"${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib\"
            POST_EXCLUDE_REGEXES \"^/lib\" \"^/usr/lib\" \"/libasound\")
        if(_missing)
            message(FATAL_ERROR \"Bibliothèques introuvables : \${_missing}\")
        endif()
        set(_ours)      # celles de vcpkg, reconnues à leur dossier : son nom peut contenir « + » ou des parenthèses
        cmake_path(SET _place \"${VCPKG_INSTALLED_DIR}\")
        foreach(_one IN LISTS _found)
            cmake_path(IS_PREFIX _place \"\${_one}\" _inside)
            if(_inside)
                list(APPEND _ours \"\${_one}\")
            endif()
        endforeach()
        file(INSTALL \${_plugins} \${_ours} DESTINATION \"\${CMAKE_INSTALL_PREFIX}/lib\" FOLLOW_SYMLINK_CHAIN)
    ")
endif()

# ── Paquets ───────────────────────────────────────────────────────────────────
set(CPACK_PACKAGE_NAME              "BBFx-Studio")
set(CPACK_PACKAGE_VENDOR            "Sébastien JULLIEN")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "BBFx Studio — Real-time 3D Animation Engine")
set(CPACK_PACKAGE_VERSION           "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "BBFx-Studio")
set(CPACK_PACKAGE_EXECUTABLES       "bbfx-studio;BBFx Studio")
set(CPACK_CREATE_DESKTOP_LINKS      "bbfx-studio")
set(CPACK_RESOURCE_FILE_LICENSE     "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_THREADS 0)
set(CPACK_VERBATIM_VARIABLES TRUE)      # les textes arrivent tels quels à l'installateur, barres obliques et guillemets compris

if(WIN32)
    set(CPACK_GENERATOR "ZIP")
    find_program(NSIS_MAKENSIS NAMES makensis PATHS "$ENV{ProgramFiles}/NSIS" "$ENV{ProgramFiles\(x86\)}/NSIS")
    if(NSIS_MAKENSIS)
        list(APPEND CPACK_GENERATOR "NSIS")
    else()
        message(STATUS "NSIS absent : seule l'archive ZIP sera produite")
    endif()
    set(CPACK_NSIS_DISPLAY_NAME       "BBFx Studio ${PROJECT_VERSION}")
    set(CPACK_NSIS_PACKAGE_NAME       "BBFx Studio")
    set(CPACK_NSIS_EXECUTABLES_DIRECTORY ".")
    set(CPACK_NSIS_MUI_ICON           "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
    set(CPACK_NSIS_MUI_UNIICON        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.ico")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    # Double-clic sur un projet et liens bbfx://. La désinstallation ne retire que le programme et
    # ces associations : projets, réglages et plugins personnels sont dans les dossiers de l'utilisateur.
    set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS [[
        WriteRegStr HKLM 'Software\Classes\.bbfx-project' '' 'BBFxStudio.Project'
        WriteRegStr HKLM 'Software\Classes\BBFxStudio.Project' '' 'BBFx Studio Project'
        WriteRegStr HKLM 'Software\Classes\BBFxStudio.Project\DefaultIcon' '' '"$INSTDIR\bbfx-studio.exe",0'
        WriteRegStr HKLM 'Software\Classes\BBFxStudio.Project\shell\open\command' '' '"$INSTDIR\bbfx-studio.exe" "%1"'
        WriteRegStr HKLM 'Software\Classes\bbfx' '' 'URL:BBFx Protocol'
        WriteRegStr HKLM 'Software\Classes\bbfx' 'URL Protocol' ''
        WriteRegStr HKLM 'Software\Classes\bbfx\shell\open\command' '' '"$INSTDIR\bbfx-studio.exe" --deep-link "%1"'
    ]])
    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS [[
        DeleteRegKey HKLM 'Software\Classes\.bbfx-project'
        DeleteRegKey HKLM 'Software\Classes\BBFxStudio.Project'
        DeleteRegKey HKLM 'Software\Classes\bbfx'
    ]])
else()
    set(CPACK_GENERATOR "TGZ")
endif()

include(CPack)

# ── Informations de build ──────────────────────────────────────────────────────
message(STATUS "BBFx v${PROJECT_VERSION} — C++${CMAKE_CXX_STANDARD}")
message(STATUS "OGRE   : ${OGRE_VERSION}")
message(STATUS "Lua    : ${LUA_VERSION_STRING}")
message(STATUS "OGRE plugins : ${OGRE_PLUGIN_DIR}")
