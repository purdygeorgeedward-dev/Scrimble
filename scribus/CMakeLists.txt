#For those that want it, show the SVN version in the About dialog
if (WANT_SVNVERSION)
	add_definitions(-DHAVE_SVNVERSION)
	message(STATUS "SVN Version requested in About dialog")
	# a custom target that is always built

	if (NOT CMAKE_VERSION VERSION_LESS "3.2.0")
		add_custom_target(svnheader ALL COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_SOURCE_DIR}/cmake/modules/getsvn.cmake BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/svnversion.h)
	else ()
		add_custom_target(svnheader ALL DEPENDS svn_header ) # svn_header is nothing more than a unique string
		# creates svnheader.h using cmake script
		add_custom_command(OUTPUT svn_header ${CMAKE_CURRENT_BINARY_DIR}/svnversion.h
		COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_MODULE_PATH}/getsvn.cmake)
		set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/svnversion.h
			PROPERTIES GENERATED TRUE
			HEADER_FILE_ONLY TRUE)
	endif ()
endif ()

if(WIN32)
	add_definitions(-DQT_DLL)
endif()


include_directories(
	${CMAKE_SOURCE_DIR}
	${CMAKE_CURRENT_BINARY_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}
	${FREETYPE_INCLUDE_DIRS}
	${HARFBUZZ_INCLUDE_DIRS}
	${HARFBUZZ_SUBSET_INCLUDE_DIRS}
	${hunspell_INCLUDE_DIRS}
)

include(CMakeLists_Sources.txt)
include(api/CMakeLists.txt)
include(colormgmt/CMakeLists.txt)
include(desaxe/CMakeLists.txt)
include(fonts/CMakeLists.txt)
include(styles/CMakeLists.txt)
include(text/CMakeLists.txt)

add_subdirectory(dtd)
# add_subdirectory(ui/qml)
if(WITH_TESTS)
	add_subdirectory(tests)
endif()
if (WANT_DESIGNER)
	add_subdirectory(designer)
endif ()
add_subdirectory(third_party)





set(CMAKE_AUTOUIC_SEARCH_PATHS ui/)

set_property(SOURCE third_party/fparser/file.hh PROPERTY SKIP_AUTOGEN ON)
set_property(SOURCE third_party/fparser/fparser.hh PROPERTY SKIP_AUTOGEN ON)

#if(WANT_QTADS)
  MESSAGE(STATUS "Qt Advanced Docking System included")
  link_directories(${CMAKE_CURRENT_BINARY_DIR}/third_party/Qt-Advanced-Docking-System)
#endif()

link_directories(
	${CMAKE_CURRENT_BINARY_DIR}/third_party/wpg
	${CMAKE_CURRENT_BINARY_DIR}/third_party/pgf
	${CMAKE_CURRENT_BINARY_DIR}/third_party/rtf-qt
	${CMAKE_CURRENT_BINARY_DIR}/third_party/zip
	${HARFBUZZ_LIBRARY_DIRS}
	${HARFBUZZ_SUBSET_LIBRARY_DIRS}
	${hunspell_LIBRARY_DIRS}
	${ICU_LIBRARY_DIRS}
)

if(WITH_TESTS)
	link_directories( ${CMAKE_CURRENT_BINARY_DIR}/tests )
	set(SCRIBUS_TESTS_LIB "scribus_tests_lib")
else()
	set(SCRIBUS_TESTS_LIB "")
endif()

if(HAVE_OSG)
	link_directories( ${CMAKE_CURRENT_BINARY_DIR}/third_party/prc )
	set(SCRIBUS_PRC_LIB "scribus_prc_lib")
else()
	set(SCRIBUS_PRC_LIB "")
endif()

if(HAVE_BOOST)
	link_directories( ${CMAKE_CURRENT_BINARY_DIR}/third_party/lib2geom )
	set(SCRIBUS_2GEOM_LIB "scribus_2geom_lib")
else()
	set(SCRIBUS_2GEOM_LIB "")
endif()

set(SCRIBUS_WPG_LIB "scribus_wpg_lib")
set(SCRIBUS_PGF_LIB "scribus_pgf_lib")
set(SCRIBUS_ZIP_LIB "scribus_zip_lib")
set(SCRIBUS_RTF_LIB "scribus_rtf_lib")

if (GMAGICK_FOUND)
	message(STATUS "GMAGICK: Libs: ${GMAGICK_LDFLAGS}, Inc: ${GMAGICK_INCLUDE_DIRS}, Ldflags: ${GMAGICK_LDFLAGS}")
	include_directories(
		BEFORE ${GMAGICK_INCLUDE_DIRS}
	)
endif()

if(HAVE_PODOFO)
	if(OPENSSL_FOUND)
		message(STATUS "Including OpenSSL files for PoDoFo >= 0.9.5")
		include_directories(${OPENSSL_INCLUDE_DIR})
	else()
#		message(STATUS "Not including OpenSSL files because this system's PoDoFo does not require them")
	endif()
	include_directories(${LIBPODOFO_INCLUDE_DIR})

endif()

if(GESTURE_FRAME_PREVIEW)
	 message(STATUS "Enable gesture frame preview [experimental]")
	 set(GESTURE_FRAME_PREVIEW_SOURCES	pageitempreview.cpp)
	 add_definitions(-DGESTURE_FRAME_PREVIEW)
endif()

if(APPLEBUNDLE)
	set(EXE_NAME_PREFIX "Scribus")
else()
	set(EXE_NAME_PREFIX "scribus")
endif()
set(EXE_NAME "${EXE_NAME_PREFIX}${TAG_VERSION}" CACHE STRING "Scribus version")

if (NOT DEFINED CMAKE_GLOBAL_AUTOGEN_TARGET_NAME)
	set(SCRIBUS_AUTOGEN_INCLUDE_PATH "${CMAKE_CURRENT_BINARY_DIR}/${EXE_NAME}_autogen/include")
else()
	set(SCRIBUS_AUTOGEN_INCLUDE_PATH "${CMAKE_CURRENT_BINARY_DIR}/${EXE_NAME}_${CMAKE_GLOBAL_AUTOGEN_TARGET_NAME}/include")
endif()
message(STATUS "Autogen Include Path: ${SCRIBUS_AUTOGEN_INCLUDE_PATH}")

if(HAVE_OSG)
	add_executable(${EXE_NAME}
		${SCRIBUS_MAIN_CPP}
		${SCRIBUS_SOURCES}
		${SCRIBUS_API_SOURCES}
		${SCRIBUS_COLORMGMT_SOURCES}
		${SCRIBUS_DESAXE_SOURCES}
		${SCRIBUS_FONTS_SOURCES}
		${SCRIBUS_STYLES_SOURCES}
		${SCRIBUS_TEXT_SOURCES}
		${SCRIBUS_WIN32_ONLY_SOURCES}
		${GESTURE_FRAME_PREVIEW_SOURCES}
		${SCRIBUS_PRC_SOURCES}
	)
elseif(ANDROID)
	# ANDROID PORT 2026-12-11: on Android the program is a shared library that Qt's Java side loads.
	# qt_add_executable makes a MODULE library there, and plugins can't link to a MODULE library.
	# So all of Scribus goes in a SHARED library under the usual name (plugins link to it), and
	# main.cpp alone goes in the app library ${EXE_NAME}_app, which qt_add_executable makes and
	# which gets the apk target (androiddeployqt).
	add_library(${EXE_NAME} SHARED
		${SCRIBUS_SOURCES}
		${SCRIBUS_API_SOURCES}
		${SCRIBUS_COLORMGMT_SOURCES}
		${SCRIBUS_DESAXE_SOURCES}
		${SCRIBUS_FONTS_SOURCES}
		${SCRIBUS_STYLES_SOURCES}
		${SCRIBUS_TEXT_SOURCES}
		${SCRIBUS_WIN32_ONLY_SOURCES}
		${GESTURE_FRAME_PREVIEW_SOURCES}
	)
	# Qt policy QTP0002 NEW: QT_ANDROID_EXTRA_LIBS below holds $<TARGET_FILE:...> generator expressions.
	qt_policy(SET QTP0002 NEW)
	qt_add_executable(${EXE_NAME}_app ${SCRIBUS_MAIN_CPP})
	target_link_libraries(${EXE_NAME}_app PRIVATE ${EXE_NAME} Qt${QT_VERSION_MAJOR}::Widgets)
else()
	add_executable(${EXE_NAME}
		${SCRIBUS_MAIN_CPP}
		${SCRIBUS_SOURCES}
		${SCRIBUS_API_SOURCES}
		${SCRIBUS_COLORMGMT_SOURCES}
		${SCRIBUS_DESAXE_SOURCES}
		${SCRIBUS_FONTS_SOURCES}
		${SCRIBUS_STYLES_SOURCES}
		${SCRIBUS_TEXT_SOURCES}
		${SCRIBUS_WIN32_ONLY_SOURCES}
		${GESTURE_FRAME_PREVIEW_SOURCES}
	)
endif ()

if(HAVE_HYPHEN)
	include_directories(${HYPHEN_INCLUDE_DIR})
	target_link_libraries(${EXE_NAME} PRIVATE ${HYPHEN_LIBRARIES})
endif()

if(WANT_PCH)
	target_precompile_headers(${EXE_NAME} PRIVATE scribus_pch.h)
endif()

if(WIN32)
	set_target_properties(${EXE_NAME}
		PROPERTIES
		COMPILE_FLAGS -DCOMPILE_SCRIBUS_MAIN_APP
		ENABLE_EXPORTS TRUE
	)
	set(WIN32_ONLY_LIBS mscms.lib)
else()
	set(WIN32_ONLY_LIBS)
endif()

##


#Set up libraries to link with all found packages
include_directories(${cairo_INCLUDE_DIR})
target_link_libraries(${EXE_NAME} PRIVATE ${cairo_LIBRARIES})
link_directories(${PREFIX_cairo_LIB})
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_RPATH};${PREFIX_cairo_LIB}")

message("RPATH: ${CMAKE_INSTALL_RPATH}")

# RESTART 2026-12-26 (from android-port 9632f24): the start-up "Interface scale" choice changes Qt's scale factor before
# the main window exists (ui/scrimbleuiscale.cpp), which needs Qt's private GUI headers. From Qt 6.10 they are a component of their own.
find_package(Qt6 OPTIONAL_COMPONENTS GuiPrivate)
target_link_libraries(${EXE_NAME} PRIVATE Qt6::GuiPrivate)

target_link_libraries(${EXE_NAME}
	PUBLIC
	Qt6::Core
	Qt6::Core5Compat
	Qt6::Gui
	Qt6::Widgets
	Qt6::Network
	Qt6::Xml
	Qt6::PrintSupport
	Qt6::Svg
	)

if (HAVE_OSG)
	target_link_libraries(${EXE_NAME}
		PUBLIC
		Qt6::OpenGL
		Qt6::OpenGLWidgets
		)
endif()

target_link_libraries(${EXE_NAME}
	PUBLIC
	${LIBXML2_LIBRARIES}
	${ZLIB_LIBRARIES}
	PRIVATE
	${CUPS_LIBRARIES}
	${FREETYPE_LIBRARIES}
	${GMAGICK_LINK_LIBRARIES}
	${HARFBUZZ_LIBRARIES}
	${HARFBUZZ_SUBSET_LIBRARIES}
	${hunspell_LIBRARIES}
	${ICU_LIBRARIES}
	${JPEG_LIBRARIES}
	${LCMS2_LIBRARIES}
	${PNG_LIBRARIES}
	${TIFF_LIBRARIES}
	${WIN32_ONLY_LIBS}
)

if (TARGET Fontconfig::Fontconfig)
	target_link_libraries(${EXE_NAME} PRIVATE Fontconfig::Fontconfig)
endif()

if (NOT WIN32 AND NOT HAIKU)
	target_link_libraries(${EXE_NAME} PRIVATE ${CUPS_LIBRARIES})
endif ()

# required to resolve symbols from libdl when ld is called with --no-add-needed
# #9310 for the OpenBSD addition
if(UNIX AND NOT CMAKE_SYSTEM_NAME STREQUAL "OpenBSD" AND NOT CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" AND NOT HAIKU)
  target_link_libraries(${EXE_NAME} PUBLIC ${CMAKE_DL_LIBS})
endif()

# #9311 for the OpenBSD addition
if(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD" OR CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" OR CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
  target_link_libraries(${EXE_NAME} PRIVATE util execinfo)
endif()

if(HAIKU)
  target_link_libraries(${EXE_NAME} PRIVATE execinfo)
endif(HAIKU)

if(WIN32)
  target_link_libraries(${EXE_NAME} PRIVATE ${QT_QTMAIN_LIBRARY})
endif()

if(APPLE)
	target_link_libraries(${EXE_NAME}
		PUBLIC
		"-undefined dynamic_lookup"
		PRIVATE
		"-framework CoreFoundation"
		)
	target_link_options(${EXE_NAME}
		PUBLIC
		"-Wl,-no_fixup_chains"
	)
endif()

if (WANT_SVNVERSION)
	add_dependencies(${EXE_NAME} svnheader)
endif ()


target_link_libraries(${EXE_NAME} PRIVATE
	${SCRIBUS_WPG_LIB}
	${SCRIBUS_PGF_LIB}
	${SCRIBUS_ZIP_LIB}
	${SCRIBUS_RTF_LIB}
)

#if(WANT_QTADS)
target_link_libraries(${EXE_NAME} PUBLIC qtadvanceddocking-qt${QT_VERSION_MAJOR})
#endif()

if(WITH_TESTS)
	target_link_libraries(${EXE_NAME} PRIVATE
		${QT_QTTEST_LIBRARY}
		${SCRIBUS_TESTS_LIB}
	)
endif()

if(HAVE_PODOFO)
	target_link_libraries(${EXE_NAME} PRIVATE ${LIBPODOFO_LIBRARY})
endif()

if(HAVE_HEIF)
	target_link_libraries(${EXE_NAME} PRIVATE ${HEIF_LIBRARY})
endif()

if(HAVE_JXL)
	target_link_libraries(${EXE_NAME} PRIVATE ${JXL_LIBRARY} ${JXL_CMS_LIBRARY} ${JXL_THREADS_LIBRARY})
endif()

if(HAVE_OSG)
	target_link_libraries(${EXE_NAME} PRIVATE
		${OPENTHREADS_LIBRARY}
		${OSG_LIBRARY}
		${OSGGA_LIBRARY}
		${OSGUTIL_LIBRARY}
		${OSGDB_LIBRARY}
		${OSGVIEWER_LIBRARY}
		${OSGTEXT_LIBRARY}
		${SCRIBUS_PRC_LIB}
	)
endif()

if (HAVE_BOOST)
	target_link_libraries(${EXE_NAME} PRIVATE ${SCRIBUS_2GEOM_LIB})
endif()

# Now build plugins

# IF your plugin needs additional libraries, please link them privately
# in the CMakeLists.txt for your plugin.

add_custom_target(Plugins ALL)

target_sources(Plugins
  PRIVATE
	designer/uiwidgets.h designer/uiwidgets.cpp
	designer/formwidget_plugin.h designer/formwidget_plugin.cpp
	designer/sectioncontainer_extension.h designer/sectioncontainer_extension.cpp
	designer/sectioncontainer_extensionfactory.h designer/sectioncontainer_extensionfactory.cpp
	designer/sectioncontainer_plugin.h designer/sectioncontainer_plugin.cpp
)
add_subdirectory(plugins)

if(ANDROID)
	# ANDROID PORT 2026-12-11: find every plugin (MODULE library) under plugins/ so that androiddeployqt puts it in the APK,
	# and write their file names into scandroidplugins.h for the plugin manager (the APK's library folder also holds Qt's libraries).
	function(scribus_android_collect_modules dir out)
		get_property(dir_targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
		set(found)
		foreach(t ${dir_targets})
			get_target_property(t_type ${t} TYPE)
			if(t_type STREQUAL "MODULE_LIBRARY")
				list(APPEND found ${t})
			endif()
		endforeach()
		get_property(sub_dirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
		foreach(sd ${sub_dirs})
			scribus_android_collect_modules("${sd}" sub_found)
			list(APPEND found ${sub_found})
		endforeach()
		set(${out} ${found} PARENT_SCOPE)
	endfunction()
	scribus_android_collect_modules("${CMAKE_CURRENT_SOURCE_DIR}/plugins" SCRIBUS_ANDROID_PLUGIN_TARGETS)
	# RESTART 2026-12-26 (from android-port 24758b8, Dec 24): the text importers under plugins/gettext are not Scribus plugins (no <name>_getPlugin), so they
	# go in a list of their own, read by gtgettext.cpp. In the plugin manager's list they all failed to load at start.
	scribus_android_collect_modules("${CMAKE_CURRENT_SOURCE_DIR}/plugins/gettext" SCRIBUS_ANDROID_GETTEXT_TARGETS)
	list(REMOVE_ITEM SCRIBUS_ANDROID_PLUGIN_TARGETS ${SCRIBUS_ANDROID_GETTEXT_TARGETS})
	message(STATUS "Android plugins: ${SCRIBUS_ANDROID_PLUGIN_TARGETS}")
	message(STATUS "Android text importers: ${SCRIBUS_ANDROID_GETTEXT_TARGETS}")
	set(SCRIBUS_ANDROID_PLUGIN_FILES)
	set(SCRIBUS_ANDROID_PLUGIN_NAMES "")
	foreach(p ${SCRIBUS_ANDROID_PLUGIN_TARGETS})
		list(APPEND SCRIBUS_ANDROID_PLUGIN_FILES "$<TARGET_FILE:${p}>")
		string(APPEND SCRIBUS_ANDROID_PLUGIN_NAMES "$<TARGET_FILE_NAME:${p}>;")
	endforeach()
	set(SCRIBUS_ANDROID_GETTEXT_NAMES "")
	foreach(p ${SCRIBUS_ANDROID_GETTEXT_TARGETS})
		list(APPEND SCRIBUS_ANDROID_PLUGIN_FILES "$<TARGET_FILE:${p}>") # still packed in the APK's library folder
		string(APPEND SCRIBUS_ANDROID_GETTEXT_NAMES "$<TARGET_FILE_NAME:${p}>;")
	endforeach()
	file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/scandroidplugins.h"
		CONTENT "// Generated by scribus/CMakeLists.txt (ANDROID PORT). Plugin library file names, separated by ;\n#define SCRIBUS_ANDROID_PLUGINS \"${SCRIBUS_ANDROID_PLUGIN_NAMES}\"\n#define SCRIBUS_ANDROID_GETTEXT_PLUGINS \"${SCRIBUS_ANDROID_GETTEXT_NAMES}\"\n")
	set_property(TARGET ${EXE_NAME}_app APPEND PROPERTY QT_ANDROID_EXTRA_LIBS "$<TARGET_FILE:${EXE_NAME}>" ${SCRIBUS_ANDROID_PLUGIN_FILES})
	# Data files (icons, profiles, dictionaries, ...) are put under assets/scribus in this folder by the build workflow
	# (cmake --install, then copy), before the apk target runs.
	set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_BINARY_DIR}/android-package-source")
	# RESTART 2026-12-26: launcher icon (owner's red S on half black, half white). The icon files are in
	# android/package-source/res in the repo (android/icon/make_icons.py); the workflow copies them into the folder above.
	set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_APP_ICON "@mipmap/ic_launcher")
	# RESTART 2026-12-26 (from android-port 4233044): launcher name. Owner, Dec 26: "change all mentions of Scribus to Scrimble".
	# 2026-12-26: this did not change the launcher name in build 15 ("It still says Scribus_app."); the name is now written
	# in android/package-source/AndroidManifest.xml. Kept for Qt's own use.
	set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_APP_NAME "Scrimble")
	# RESTART 2026-12-26: the version Android shows in Settings > Apps > Scrimble, so each phone test names its build.
	# The version code is the workflow's build number and goes up with every build.
	# set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_VERSION_NAME "0.0.1-restart.5")   (restart 5, build 17)
	# set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_VERSION_NAME "0.0.1-restart.7")   (restart 7, build 20)
	# set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_VERSION_NAME "0.0.1-restart.8")   (restart 8, build 21, build 18 code)
	set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_VERSION_NAME "0.0.1-restart.9")
	if (NOT SCRIMBLE_VERSION_CODE)
		set(SCRIMBLE_VERSION_CODE 1) # the workflow passes its run number
	endif()
	set_property(TARGET ${EXE_NAME}_app PROPERTY QT_ANDROID_VERSION_CODE "${SCRIMBLE_VERSION_CODE}")
endif()

#do we want a lib suffix on osx? doubt it
if(APPLEBUNDLE)
	install(DIRECTORY DESTINATION MacOS)
	install(TARGETS ${EXE_NAME}
	RUNTIME DESTINATION MacOS
	LIBRARY DESTINATION lib
	)
#	add_custom_command(TARGET ${EXE_NAME} POST_BUILD
#	COMMAND ${CMAKE_COMMAND} ARGS -Dinput_file=${CMAKE_CURRENT_BINARY_DIR}/${EXE_NAME}.app/Contents/MacOS/${EXE_NAME} -P ${CMAKE_MODULE_PATH}/ScribusIngestOSXBundleLibraries.cmake
#	)
#message(STATUS "Installing apple bundle")

#	set(APPS "${APPLE_APP_DIR}")
#	set(DIRS ${QT_LIBRARY_DIRS})
#	install(CODE "
#		file(GLOB_RECURSE QTPLUGINS
#		  \"\${CMAKE_INSTALL_PREFIX}/${LIBDIR}/plugins/*${CMAKE_SHARED_LIBRARY_SUFFIX}\")
#		include(BundleUtilities)
#		fixup_bundle(\"${APPS}\" \"\${QTPLUGINS}\" \"${DIRS}\")
#		" COMPONENT Runtime)

else()
	if(WIN32)
		SET(RUNTIME_DEST ".")
	else()
		SET(RUNTIME_DEST "bin")
	endif()
	install(TARGETS ${EXE_NAME}
		RUNTIME DESTINATION ${RUNTIME_DEST}
		LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
	)
endif()

#Install our header files, selected from all existing dirs, excluding unwanted directories and svn files
if(WANT_HEADERINSTALL)
	message(STATUS "Source header files will be installed")
	install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/ DESTINATION ${INCLUDEDIR}
		FILES_MATCHING
		PATTERN "*.h"
		PATTERN "dicts" EXCLUDE
		PATTERN "doc" EXCLUDE
		PATTERN "dtd" EXCLUDE
		PATTERN "editorconfig" EXCLUDE
		PATTERN "icon*" EXCLUDE
		PATTERN "manpages" EXCLUDE
		PATTERN "old" EXCLUDE
		PATTERN ".svn" EXCLUDE
	)
else()
	message(STATUS "No source header files will be installed")
endif()

#Install our stylesheet
install(FILES
	scribus.css
	DESTINATION ${LIBDIR}
)
