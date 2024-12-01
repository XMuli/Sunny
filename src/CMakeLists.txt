# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2024-2024 XMuli
# SPDX-GitHub: https://github.com/XMuli
# SPDX-Author: XMuli <xmulitech@gmail.com>

cmake_minimum_required(VERSION 3.5)

set(project_name Sunny)
set(project_version_major 2)
set(project_version_minor 4)
set(project_version_path 0)
set(project_version ${project_version_major}.${project_version_minor}.${project_version_path})
project(${project_name} VERSION ${project_version} LANGUAGES CXX)

add_definitions(-DXBUILD_TIME="2024.12.01")

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# add_compile_definitions(NO_SEND_USER_DATA)             # 便于调试，打印更多的信息，包含文件名，行数函数名 等信息到日志里面


set(qt_moduls Widgets Xml Svg Network)    # Network Multimedia WebSockets Xml Svg Network Charts 是区分大小写
set(qt_version_moduls)
foreach(it ${qt_moduls})
    list(APPEND qt_version_moduls Qt${QT_VERSION_MAJOR}::${it})
endforeach()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS ${qt_moduls} LinguistTools)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS ${qt_moduls} LinguistTools) # LinguistTools No link


set(basics_files
    basics/isingleton.h

    basics/communication.h
    basics/communication.cpp
    basics/configjson.h
    basics/configjson.cpp
    basics/xapphelper.h
    basics/xapphelper.cpp
    basics/systeminfo.h
    basics/systeminfo.cpp
    basics/xlog/xlog.h
    basics/xlog/xlog.cpp

    process/network/version_updater/versionupdater.h
    process/network/version_updater/versionupdater.cpp
    process/ocr/offline_ocr/paddleocr.h
    process/ocr/offline_ocr/paddleocr.cpp
    process/ocr/online_ocr/nettencent.h
    process/ocr/online_ocr/nettencent.cpp
    process/ocr/online_ocr/helper/helper.h
    process/ocr/online_ocr/helper/helper.cpp
    process/ocr/online_ocr/helper/authv3util.h
    process/ocr/online_ocr/helper/authv3util.cpp

    data_analytics/dbanalytics.h
    data_analytics/dbanalytics.cpp

    "${CMAKE_SOURCE_DIR}/tripartite/include/stackblur/imagefilter.h"
    "${CMAKE_SOURCE_DIR}/tripartite/include/stackblur/imagefilter.cpp"
)

set(xwidgets_files
    xwidgets/include/xtoolbutton.h
    xwidgets/include/xcolorbutton.h
    xwidgets/include/colorpicker.h
    xwidgets/include/licenseui.h
    xwidgets/include/horspacerline.h
    xwidgets/include/verspacerline.h
    xwidgets/include/groupdlg.h
    xwidgets/include/verlinewithspace.h
    xwidgets/include/xtextedit.h
    xwidgets/include/imageview.h
    xwidgets/include/shortcutlineedit.h
    xwidgets/include/switchbutton.h
    xwidgets/include/aboutinfo.h

    xwidgets/sources/xtoolbutton.cpp
    xwidgets/sources/xcolorbutton.cpp
    xwidgets/sources/colorpicker.cpp
    xwidgets/sources/licenseui.cpp
    xwidgets/sources/licenseui.ui
    xwidgets/sources/horspacerline.cpp
    xwidgets/sources/verspacerline.cpp
    xwidgets/sources/groupdlg.cpp
    xwidgets/sources/verlinewithspace.cpp
    xwidgets/sources/xtextedit.cpp
    xwidgets/sources/imageview.cpp
    xwidgets/sources/shortcutlineedit.cpp
    xwidgets/sources/switchbutton.cpp
    xwidgets/sources/aboutinfo.cpp
    xwidgets/sources/aboutinfo.ui
)

set(tripartite_files
    ../tripartite/include/qt_aes/qaesencryption.h
    ../tripartite/include/qt_aes/qaesencryption.cpp
    ../tripartite/include/easyloggingpp/easylogging++.h
    ../tripartite/include/easyloggingpp/easylogging++.cc
)

set(src_files
    main.cpp

    ui/capture/capture.h
    ui/capture/capture.cpp

    ui/capture/item/zgraphicsview.h
    ui/capture/item/zgraphicsview.cpp
    ui/capture/item/axesitem.h
    ui/capture/item/axesitem.cpp
    ui/capture/item/customgraphicsshapeitem.h
    ui/capture/item/customgraphicsshapeitem.cpp
    ui/capture/item/graphicstextitem.h
    ui/capture/item/graphicstextitem.cpp

    ui/capture/ocr/ocrui.h
    ui/capture/ocr/ocrui.cpp
    ui/capture/ocr/ocrui.ui

    ui/capture/pin/pinui.h
    ui/capture/pin/pinui.cpp
    ui/capture/pin/pinui.ui
    ui/capture/pin/pinwidget.h
    ui/capture/pin/pinwidget.cpp
    ui/capture/pin/pinwidget.ui

    ui/capture/tool_bar/topbar.ui
    ui/capture/tool_bar/bottombar.ui
    ui/capture/tool_bar/toolbar.h
    ui/capture/tool_bar/toolbar.cpp
    ui/capture/tool_bar/toolbar.ui

    ui/capture/colorlens/colorlens.h
    ui/capture/colorlens/colorlens.cpp
    ui/capture/colorlens/colorlens.ui

    ui/capture/helper/absbtnsctrl.h
    ui/capture/helper/absbtnsctrl.cpp
    ui/capture/helper/paintbarhelper.h
    ui/capture/helper/paintbarhelper.cpp
    ui/capture/helper/capturehelper.h
    ui/capture/helper/capturehelper.cpp
    ui/capture/helper/capture_log_dlg.ui

    ui/test/mydebugui.h
    ui/test/mydebugui.cpp
    ui/test/mydebugui.ui

    ui/tray/tray.h
    ui/tray/tray.cpp

    ui/setting/sub_page/sub_general.ui
    ui/setting/sub_page/sub_interface.ui
    ui/setting/sub_page/sub_image_recognition.ui
    ui/setting/sub_page/sub_output.ui
    ui/setting/sub_page/sub_shortcut.ui
    ui/setting/sub_page/sub_update.ui
    ui/setting/sub_page/sub_about.ui
    ui/setting/sub_recognition/sub_extract_text.ui
    ui/setting/sub_recognition/sub_image_translate.ui
    ui/setting/settingnavui.h
    ui/setting/settingnavui.cpp
    ui/setting/settingnavui.ui

    resources/resources.qrc
    resources/logo/resources.rc        # Exe 在大图模式和窗口标题栏都指定 logo 图片
)

#********************************************** 判断且定义 x64/x86 变量 (get kit architecture bit) ****************************
if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(arch_bit "86")
    set(is_x64bit false)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(arch_bit "64")
    set(is_x64bit true)
endif()

# 定义一些 qt bin 的基础变量
set(qt_binray_dir "${Qt5_DIR}/../../../bin")   # C:/Qt/5.15.2/msvc2019_64/lib/cmake/Qt5/../../../bin

if(UNIX)  # using apt install qt5-devtools*
    execute_process(COMMAND lsb_release -i OUTPUT_VARIABLE LSB_ID)
    if (LSB_ID MATCHES "Deepin" OR LSB_ID MATCHES "UOS")
        set(lupdate_path "/usr/lib/qt5/bin/lupdate")
        set(lrelease_path "/usr/lib/qt5/bin/lrelease")
        set(linux_distro "deepin_uos")
        message("This is a Deepin or UOS system.")
    elseif(LSB_ID MATCHES "Debian" OR LSB_ID MATCHES "Debian")
        set(linux_distro "debian")
        message("This is a Debian system.")
    else()
        set(lupdate_path "lupdate")
        set(lrelease_path "lrelease")
        set(linux_distro "other")
        message("This is other linux system.")
    endif()

else()
    set(lupdate_path "${qt_binray_dir}/lupdate")
    set(lrelease_path "${qt_binray_dir}/lrelease")

    if(WIN32)
        set(windeployqt "${qt_binray_dir}/windeployqt.exe")
    elseif(APPLE)
        set(windeployqt "${qt_binray_dir}/macdeployqt")
    elseif(UNIX)
        # custom deployqt
    endif()
endif()

#************************************************* 拷贝 .json 和资源文件 *******************************************************
# copy "resources" 文件夹下的指定文件夹
set(folders_to_copy "licenses" "logo" "cpack")
set(source_root "${CMAKE_CURRENT_SOURCE_DIR}/resources")
set(traget_root "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources")

# 遍历复制文件夹集合中的每个文件夹
foreach(it ${folders_to_copy})
    set(copy_source_dir "${source_root}/${it}")
    file(COPY ${copy_source_dir} DESTINATION ${traget_root})
endforeach()

if(APPLE)
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/resources/config/xconfig.json" DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${project_name}.app/Contents/MacOS")
else()
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/resources/config/xconfig.json" DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")  # windows and linux
    # file(COPY "${source_root}/debian" DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
endif()

if(UNIX)
   file(GLOB sh_files "${source_root}/linux/debian/*.sh")
   file(COPY ${sh_files} DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endif()
#************************************************* update .ts, and generate .qm *******************************************************
set(ts_dir "${CMAKE_CURRENT_SOURCE_DIR}/translations")
if(APPLE)
    set(qm_dir ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${project_name}.app/Contents/MacOS/translations)
else()
    set(qm_dir ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/translations)
endif()

file(MAKE_DIRECTORY "${ts_dir}" "${qm_dir}")
file(GLOB ts_files "${ts_dir}/*.ts")

set(ts_files_name "")    # 获取文件名部分（不包括路径）
foreach(it ${ts_files})
    get_filename_component(ts_filename ${it} NAME_WE)
    list(APPEND ts_files_name ${ts_filename})
endforeach()

# 编译时更新 .ts 和生成 .qm, # 命令参数问题：确保命令的参数传递方式正确。有时候在使用 execute_process 时，参数的传递需要一些特殊的格式，比如将参数放到列表中传递。
foreach(it ${ts_files_name})
    # execute_process(COMMAND "${lupdate_path}" -locations none -no-obsolete "${CMAKE_CURRENT_SOURCE_DIR}" -ts "${ts_dir}/${it}.ts")
    execute_process(COMMAND "${lrelease_path}" "${ts_dir}/${it}.ts" -qm "${qm_dir}/${it}.qm")
endforeach()

file(GLOB_RECURSE qm_files "${qm_dir}/*.qm")

message("-->ts_files_name: ${ts_files_name}")
message("-->ts_files: ${ts_files}")
message("-->qm_files: ${qm_files}")

#******************************************* 调用 WindowsRect DLL 共 ①~④ 步骤 **********************************************
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/windows_rect/include/)                           # ①设置头文件目录
link_directories(${trage_runtime_output_dir})                                                    # ②添加链接库路径
#***************************************************************************************************************************


add_executable(${project_name} ${src_files} ${tripartite_files} ${xwidgets_files} ${basics_files})


# 依据不同 build type, 生成实际 link 的 real dll 名
set(dependent_dll_name WindowsRect)  # xwidgets
set(dependent_dll_real_name)
foreach(it ${dependent_dll_name})
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(it ${it}${CMAKE_DEBUG_POSTFIX})
    endif()
    message("--> curr dll {it} name:" "${it}")
    list(APPEND dependent_dll_real_name "${it}")
endforeach()

message("--> CMAKE_DEBUG_POSTFIX:${CMAKE_DEBUG_POSTFIX}  dependent_dll_name:${dependent_dll_name} dependent_dll_real_name:${dependent_dll_real_name}")
message("---@2--> ${CMAKE_CURRENT_SOURCE_DIR}/../windows_rect/include")
message("---@3--> ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")

add_dependencies(${project_name} ${dependent_dll_name})                                         # ③添加依赖顺序，确保先构建依赖，此处是 工程名称，而非 dll 名称(没有后缀d)
target_link_directories(${project_name} PRIVATE ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
target_link_libraries(${project_name} PRIVATE ${qt_version_moduls} ${dependent_dll_real_name} QHotkey::QHotkey SingleApplication::SingleApplication)  # ④链接 dll 库； 同时需要 .lib 和 .dll 在同一个路径
# target_include_directories(${project_name} PRIVATE                                              # .cpp 文件可以直接使用 include "文件名.h"，去掉相对路径
    # ${CMAKE_CURRENT_SOURCE_DIR}/common/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/ui/include
    # ${CMAKE_CURRENT_SOURCE_DIR}/ui/commom/communication
    # ${CMAKE_CURRENT_SOURCE_DIR}/ui/paint_bar/toolbar_level
    # ${CMAKE_CURRENT_SOURCE_DIR}/../windows_rect/include
# )


# 按实际目录结构显示项目结构
set(src_root_path ${CMAKE_CURRENT_SOURCE_DIR})                                                 # default root path curr path （CMakeList.txt）
# file(GLOB_RECURSE source_lists LIST_DIRECTORIES false "${src_root_path}/*")
file(GLOB_RECURSE source_lists LIST_DIRECTORIES false "${src_root_path}/*.cpp" "${src_root_path}/*.h" "${src_root_path}/*.ui" "${src_root_path}/*.rc")
source_group(TREE ${src_root_path} FILES ${source_lists})
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/ui/include")                                    # 修复 Qt Design 使用提升自定义控件后， MinGW 找不到而编译失败; 且 MSVC 和 MinGW 使用提升时候，都不需要加上 相对路径
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/basics"
                    "${CMAKE_CURRENT_SOURCE_DIR}/process/ocr/online_ocr/helper")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/../windows_rect/include")
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/xwidgets/include")
include_directories("${CMAKE_SOURCE_DIR}/tripartite/QHotkey/QHotkey"
                    "${CMAKE_SOURCE_DIR}/tripartite/include/json"
                    "${CMAKE_SOURCE_DIR}/tripartite/include/qt_aes"
                    "${CMAKE_SOURCE_DIR}/tripartite/include/easyloggingpp"
                    "${CMAKE_SOURCE_DIR}/tripartite/include/toojpeg"
                    "${CMAKE_SOURCE_DIR}/tripartite/include/stackblur")

# Define some variables that can be used in *.cpp
target_compile_definitions(${project_name} PRIVATE XPROJECT_NAME="${project_name}")
target_compile_definitions(${project_name} PRIVATE XPROJECT_VERSION="${project_version}")
target_compile_definitions(${project_name} PRIVATE XARCH_BIT="${arch_bit}")
target_compile_definitions(${project_name} PRIVATE XLINUX_DISTRO="${linux_distro}")
target_compile_definitions(${project_name} PRIVATE XCOMPILER="${CMAKE_HOST_SYSTEM_PROCESSOR}")  # i386/i686/x86_64/unknown  Win: AMD64
target_compile_definitions(${project_name} PRIVATE XCOMPILER_ID="${CMAKE_CXX_COMPILER_ID}")     # Clang/GCC/MSVC or GNU
target_compile_definitions(${project_name} PRIVATE UNICODE _UNICODE)

target_compile_definitions(${project_name} PRIVATE ELPP_QT_LOGGING ELPP_UNICODE)  # ELPP_QT_LOGGING 是 easylogging++ 输出 qt 的宏, ELPP_UNICODE 使用宽字符
# add_compile_definitions(LOG_MORE_INFO_DEVELOP)         # 便于调试，打印更多的信息，包含文件名，行数函数名 等信息到日志里面
# add_compile_definitions(QT_MESSAGELOGCONTEXT)          # Release 日志也可以输出 文件名 和 路径


message("------------1. Qt install path, base build and generate macro------------")
message("Qt5_DIR:" ${Qt5_DIR})
message("qt_binray_dir:" ${qt_binray_dir})
message("windeployqt:" ${windeployqt})
message("lupdate_path:" ${lupdate_path})
message("lrelease_path:" ${lrelease_path})
message("[using qt_version_moduls] ${qt_version_moduls}" )
message("EXECUTABLE_OUTPUT_PATH:" ${EXECUTABLE_OUTPUT_PATH})
message("CMAKE_BINARY_DIR:" ${CMAKE_BINARY_DIR})
message("CMAKE_SOURCE_DIR: ${CMAKE_SOURCE_DIR}")
message("CMAKE_RUNTIME_OUTPUT_DIRECTORY: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message("CMAKE_RUNTIME_OUTPUT_DIRECTORY: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")         # exe 和 dll 运行的输出路径
message("CMAKE_LIBRARY_OUTPUT_DIRECTORY: ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")         # 动态链接库（DLL、SO 等）的输出目录(实际不生效)
message("CMAKE_ARCHIVE_OUTPUT_DIRECTORY: ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")         # 静态库的输出目录
message("------------2. project version. install path macro------------")
message("XPROJECT_NAME:${project_name}")
message("XPROJECT_VERSION:${project_version}")
message("XARCH_BIT:${arch_bit}")
message("XCOMPILER:${CMAKE_HOST_SYSTEM_PROCESSOR}")
message("XCOMPILER_ID:${CMAKE_CXX_COMPILER_ID}")
message("CMake Path:"
    "\nPROJECT_NAME:"  ${project_name}
    "\nCMAKE_INSTALL_PREFIX:"  ${CMAKE_INSTALL_PREFIX}
    "\nPROJECT_BINARY_DIR:"    ${PROJECT_BINARY_DIR}
    "\nCMAKE_INSTALL_BINDIR:"  ${CMAKE_INSTALL_BINDIR}
    "\nCMAKE_INSTALL_LIBDIR:"  ${CMAKE_INSTALL_LIBDIR}
    "\nCMAKE_INSTALL_INCLUDEDIR:"  ${CMAKE_INSTALL_INCLUDEDIR})
message("------------END------------")


if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.${project_name})
endif()

set_target_properties(${project_name} PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# 获取 CPU 核心数量，开启 IDE 多核编译
include(ProcessorCount)
ProcessorCount(N)
message("-->Number of available processor cores: ${N}")

if(WIN32)
    if(MSVC)
        set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /MP")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP")
    elseif(MINGW)
        set(CMAKE_MAKE_PROGRAM "${CMAKE_MAKE_PROGRAM} -j${N}")
    endif()
elseif(UNIX)
    add_compile_options(-j${N})
endif()


if(MSVC)
    # 设置默认启动 project
    set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT ${project_name})
    # Fix: Visual Studio 2022 生成的目标文件的输出目录, 移除掉 Release/Debug 的多一层文件夹
    set_target_properties(${project_name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_DEBUG "${trage_runtime_output_dir}")
    set_target_properties(${project_name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELEASE "${trage_runtime_output_dir}")
    set_target_properties(${project_name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${trage_runtime_output_dir}")
    set_target_properties(${project_name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${trage_runtime_output_dir}")
    set_target_properties(${project_name} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY_DEBUG "${trage_archive_output_dir}")
    set_target_properties(${project_name} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${trage_archive_output_dir}")
    set_target_properties(${project_name} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY_MINSIZEREL "${trage_archive_output_dir}")
    set_target_properties(${project_name} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY_RELWITHDEBINFO "${trage_archive_output_dir}")

    # 开启 MSVC 终端上的中文不乱码
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /utf-8")
    add_compile_options(/source-charset:utf-8 /execution-charset:utf-8)
    # 开启 UNICODE 等常规
    target_compile_definitions(${project_name} PRIVATE
        WIN32_LEAN_AND_MEAN                                                                  # Header files containing only the common APIs
        _CRT_SECURE_NO_WARNINGS                                                              # Unsafe functions such as strcpy, scanf, etc. are allowed)
    )
endif()


#******************************************* 拷贝 ssl 和对应的 qt 依赖 *******************************************************
if(APPLE)
    #file(COPY "/usr/local/Cellar/openssl@3/3.1.1/lib/libcrypto.3.dylib" DESTINATION "${EXECUTABLE_OUTPUT_PATH}")
    #file(COPY "/usr/local/Cellar/openssl@3/3.1.1/lib/libssl.3.dylib" DESTINATION "${exe_output_dir}")
    # add_custom_command(TARGET ${project_name} POST_BUILD COMMAND "${windeployqt}" "${EXECUTABLE_OUTPUT_PATH}/${project_name}.app" "-verbose=1")
    add_custom_command(TARGET ${project_name} POST_BUILD COMMAND "${windeployqt}" "${EXECUTABLE_OUTPUT_PATH}/${project_name}.app" "-dmg")
elseif(UNIX)
elseif(WIN32)
    if(${is_x64bit})
        set(ssl_dir "C:/Qt/Tools/OpenSSL/Win_x64/")
        set(ssl_file "libssl-1_1-x64.dll" "libcrypto-1_1-x64.dll")
    else()
        set(ssl_dir "C:/Qt/Tools/OpenSSL/Win_x86/")
        set(ssl_file "libssl-1_1.dll" "libcrypto-1_1.dll")
    endif()

    foreach(it ${ssl_file})
        file(COPY "${ssl_dir}/bin/${it}" DESTINATION "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
        # message("--->it:" "${ssl_dir}/bin/${it}")
    endforeach()

    add_custom_command(TARGET ${project_name} POST_BUILD COMMAND "${windeployqt}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${project_name}.exe" --no-opengl-sw --no-translations)
endif()
#****************************************************** 稚拙 Ununtu 22.04 的 .deb *********************************************************************


include(GNUInstallDirs)
include (FeatureSummary)  # using  set_package_properties
message("CMAKE_INSTALL_DATADIR: ${CMAKE_INSTALL_DATADIR}")
#install(TARGETS ${project_name}
#    BUNDLE DESTINATION .
#    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
#    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#)


if (WIN32)
elseif (APPLE)
elseif (UNIX)

    set(CMAKE_INSTALL_PREFIX /usr)
    # Copying additional files into the .deb package
#    install(DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/debian/
#            DESTINATION "/DEBIAN"
#            FILES_MATCHING PATTERN "*"
#            )

    # [/usr/share] - install /usr/share/applications/tech.xmuli.sunny.desktop
    install (FILES ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/cpack/tech.xmuli.sunny.desktop
             DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications"
             )
    # - install /usr/share/icons/hicolor/scalable/apps/tech.xmuli.sunny.svg
    install (FILES ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/logo/logo.svg
             DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps"
             RENAME tech.xmuli.sunny.svg
             )

     # - install /usr/share/metainfo/tech.xmuli.sunny.metainfo.xml
     install (FILES ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/cpack/appstream/tech.xmuli.sunny.metainfo.xml
              DESTINATION "${CMAKE_INSTALL_DATADIR}/metainfo"
              )

    # [/usr/local] - xconfig.json log.conf, 再通过 postinst 脚本来修拷贝变更其位置
    install(FILES ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/xconfig.json DESTINATION "/usr/local/${project_name}/config/")

    # - install /usr/local/Sunny/translations/Sunny_*.qm
    install (DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/translations
             DESTINATION "/usr/local/${project_name}"
             FILES_MATCHING PATTERN "*.qm"
             )

    # - install /usr/local/Sunny/resources folder
    install (DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources
             DESTINATION "/usr/local/${project_name}"
             FILES_MATCHING PATTERN "*.*"
             )

    # [/usr/lib] - install /usr/lib/libWindowsRect.so
    # 在 openKylin 1.0.1 1.0.2 系统下有些不一样，其值是 /usr/lib64，运行失败找不到库，解决方案需要将其替换，一共三处 ${CMAKE_INSTALL_LIBDIR} → "/usr/lib"
    #
    install (FILES ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/libWindowsRect.so
             DESTINATION "/usr/lib"           # "/usr/lib" -> ${CMAKE_INSTALL_LIBDIR}  一共三处
             )
    # [/usr/bin] -------------------------
    # install /usr/bin/Sunny
    install (TARGETS ${project_name}
             RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
             LIBRARY DESTINATION "/usr/lib"
             ARCHIVE DESTINATION "/usr/lib" COMPONENT Devel
             )

    message("---------->:" ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/*.so)
    message("---------->RUNTIME:" ${RUNTIME})
    message("---------->LIBRARY:" ${LIBRARY})
    message("---------->ARCHIVE:" ${ARCHIVE})
    message("---------->CMAKE_INSTALL_BINDIR:" ${CMAKE_INSTALL_BINDIR})
    message("---------->CMAKE_INSTALL_LIBDIR:" ${CMAKE_INSTALL_LIBDIR})
    message("---------->qm:" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/translations")

    # CPACK: General Settings
    set(CPACK_GENERATOR "DEB")                                                 # 设置CPack生成DEB包
    set(CPACK_PACKAGE_NAME "${project_name}")
    set(CPACK_PACKAGE_VERSION "${project_version}")
    set(CPACK_PACKAGE_VENDOR "https://github.com/XMuli")
    set(CPACK_PACKAGE_CONTACT "https://sunny.xmuli.tech")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "XMuli <xmulitech@gmail.com>")         # 设置维护者信息
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Simple and beautiful screenshot software that supports Windows, macOS, and Linux. It also supports OCR and image translation features.")
    set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}_${CPACK_PACKAGE_VERSION}")

    # 指定 post-install 脚本文件;  ~/.config/Sunny 文件夹删除 → postinst-安装时删除;  postrm-卸载时删除
    # set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/debian/postinst;${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/debian/postrm")

    # 设置Debian软件包的依赖关系
    set(CPACK_DEBIAN_PACKAGE_SHILIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt5x11extras5, libqt5widgets5, libqt5xml5, libqt5svg5, libqt5network5")
#    set (CPACK_SYSTEM_NAME "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

    include(CPack)
endif()


if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(${project_name})
endif()
