# Synchronise les fichiers d'exécution (lua, resources, data, tests) vers le
# dossier de sortie, avec un manifeste.
#
# Usage : cmake -DSRC=<sources> -DDST=<sortie> -DDIRS="lua|resources|data|tests"
#               -DFILES="resources.cfg" -P SyncRuntimeFiles.cmake
#
# Règles :
#   - un fichier des sources est copié s'il diffère de la copie ;
#   - un fichier retiré des sources est effacé de la sortie seulement si le
#     manifeste prouve qu'une compilation l'y avait posé ET qu'il n'a pas été
#     modifié depuis ;
#   - tout autre fichier (projet, preset ou script posé à la main) est gardé et
#     inscrit dans « fichiers_en_trop.txt ».
#
# Lire les 270 Mo des deux côtés à chaque compilation prendrait plus de temps que
# de compiler une retouche. « .bbfx-stamps » garde donc la taille et l'heure de
# chaque source et de sa copie : un fichier n'est relu que si l'une a changé.

cmake_minimum_required(VERSION 3.21)

foreach(_var SRC DST DIRS)
    if(NOT DEFINED ${_var})
        message(FATAL_ERROR "SyncRuntimeFiles : ${_var} manquant")
    endif()
endforeach()

string(REPLACE "|" ";" DIRS "${DIRS}")
string(REPLACE "|" ";" FILES "${FILES}")
set(_manifest "${DST}/.bbfx-manifest")
set(_extra_file "${DST}/fichiers_en_trop.txt")
set(_stamps_file "${DST}/.bbfx-stamps")
file(MAKE_DIRECTORY "${DST}")

# Deux compilations peuvent se croiser : un seul passage à la fois.
file(LOCK "${DST}/.bbfx-manifest.lock" GUARD PROCESS TIMEOUT 120)

# ── Liste des fichiers voulus ────────────────────────────────────────────────
set(_wanted ${FILES})
foreach(_dir IN LISTS DIRS)
    file(GLOB_RECURSE _found LIST_DIRECTORIES false RELATIVE "${SRC}" "${SRC}/${_dir}/*")
    list(APPEND _wanted ${_found})
endforeach()

# ── Tailles et heures du passage précédent ───────────────────────────────────
# Taille et heure à la microseconde ; une heure à la seconde (CMake avant 3.23) laisserait passer deux retouches de suite.
function(stamp_of _path _out)
    set(_stamp "")
    if(EXISTS "${_path}" AND NOT CMAKE_VERSION VERSION_LESS 3.23)
        file(SIZE "${_path}" _size)
        file(TIMESTAMP "${_path}" _time "%s.%f")
        set(_stamp "${_size}:${_time}")
    endif()
    set(${_out} "${_stamp}" PARENT_SCOPE)
endfunction()
if(EXISTS "${_stamps_file}")
    file(STRINGS "${_stamps_file}" _old_stamps ENCODING UTF-8)
    foreach(_line IN LISTS _old_stamps)
        if(_line MATCHES "^([^ ]+ [^ ]+) ([0-9a-f]+) (.+)$")
            set_property(GLOBAL PROPERTY "heures:${CMAKE_MATCH_3}" "${CMAKE_MATCH_1}")
            set_property(GLOBAL PROPERTY "empreinte:${CMAKE_MATCH_3}" "${CMAKE_MATCH_2}")
        endif()
    endforeach()
endif()

# ── Copie des différences, manifeste « empreinte chemin » ────────────────────
set(_lines "")
set(_stamps "")
set(_copied 0)
foreach(_rel IN LISTS _wanted)
    set(_from "${SRC}/${_rel}")
    set(_to "${DST}/${_rel}")
    set_property(GLOBAL PROPERTY "voulu:${_rel}" TRUE)
    stamp_of("${_from}" _stamp_from)
    stamp_of("${_to}" _stamp_to)
    get_property(_before GLOBAL PROPERTY "heures:${_rel}")
    if(_stamp_from AND _stamp_to AND _before STREQUAL "${_stamp_from} ${_stamp_to}")
        get_property(_hash GLOBAL PROPERTY "empreinte:${_rel}")
        string(APPEND _lines "${_hash} ${_rel}\n")
        string(APPEND _stamps "${_before} ${_hash} ${_rel}\n")
        continue()
    endif()
    file(MD5 "${_from}" _hash)
    set(_same FALSE)
    if(EXISTS "${_to}")
        file(MD5 "${_to}" _hash_to)
        if(_hash_to STREQUAL _hash)
            set(_same TRUE)
        endif()
    endif()
    if(NOT _same)
        get_filename_component(_to_dir "${_to}" DIRECTORY)
        file(MAKE_DIRECTORY "${_to_dir}")
        file(COPY_FILE "${_from}" "${_to}")
        math(EXPR _copied "${_copied} + 1")
    endif()
    string(APPEND _lines "${_hash} ${_rel}\n")
    # L'heure de la source est celle d'avant sa lecture : une retouche faite entre-temps sera vue au passage suivant.
    stamp_of("${_to}" _stamp_to)
    if(_stamp_from AND _stamp_to)
        string(APPEND _stamps "${_stamp_from} ${_stamp_to} ${_hash} ${_rel}\n")
    endif()
endforeach()

# ── Fichiers posés par une compilation précédente et retirés des sources ─────
set(_removed 0)
if(EXISTS "${_manifest}")
    file(STRINGS "${_manifest}" _old ENCODING UTF-8)
    foreach(_line IN LISTS _old)
        string(SUBSTRING "${_line}" 0 32 _hash)
        string(SUBSTRING "${_line}" 33 -1 _rel)
        get_property(_keep GLOBAL PROPERTY "voulu:${_rel}")
        if(NOT _keep AND EXISTS "${DST}/${_rel}")
            file(MD5 "${DST}/${_rel}" _hash_now)
            if(_hash_now STREQUAL _hash)
                file(REMOVE "${DST}/${_rel}")
                math(EXPR _removed "${_removed} + 1")
            endif()
        endif()
    endforeach()
endif()
file(WRITE "${_manifest}" "${_lines}")
file(WRITE "${_stamps_file}" "${_stamps}")

# ── Fichiers en trop : signalés, jamais effacés ──────────────────────────────
set(_extra "")
set(_extra_count 0)
foreach(_dir IN LISTS DIRS)
    file(GLOB_RECURSE _found LIST_DIRECTORIES false RELATIVE "${DST}" "${DST}/${_dir}/*")
    foreach(_rel IN LISTS _found)
        get_property(_keep GLOBAL PROPERTY "voulu:${_rel}")
        if(NOT _keep)
            string(APPEND _extra "${_rel}\n")
            math(EXPR _extra_count "${_extra_count} + 1")
        endif()
    endforeach()
endforeach()
if(_extra_count GREATER 0)
    file(WRITE "${_extra_file}"
        "Fichiers présents dans la sortie mais absents des sources (gardés tels quels) :\n${_extra}")
    message(STATUS "BBFx : ${_extra_count} fichier(s) hors sources gardé(s), liste dans ${_extra_file}")
elseif(EXISTS "${_extra_file}")
    file(REMOVE "${_extra_file}")
endif()

message(STATUS "BBFx : ${_copied} fichier(s) copié(s), ${_removed} retiré(s)")
