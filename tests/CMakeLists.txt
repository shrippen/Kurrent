set(QT_DEFAULT_MAJOR_VERSION 6)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Test Qml Concurrent)
find_package(KF6 REQUIRED COMPONENTS CalendarCore Config)
find_package(KPim6Akonadi REQUIRED)

set(CMAKE_AUTOMOC ON)

add_executable(kurrent-tasklogic-test
    tasklogic_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.h
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-tasklogic-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-tasklogic-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME kurrent-tasklogic COMMAND kurrent-tasklogic-test)

add_executable(kurrent-quickadd-test
    quickadd_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-quickadd-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-quickadd-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME kurrent-quickadd COMMAND kurrent-quickadd-test)

add_executable(kurrent-quickrepeat-test
    quickrepeat_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-quickrepeat-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-quickrepeat-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test KF6::CalendarCore KF6::I18n)
add_test(NAME kurrent-quickrepeat COMMAND kurrent-quickrepeat-test)

add_executable(kurrent-boardlogic-test
    boardlogic_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/boardlogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/boardlogic.h
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-boardlogic-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-boardlogic-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test KF6::CalendarCore KF6::I18n)
add_test(NAME kurrent-boardlogic COMMAND kurrent-boardlogic-test)

add_executable(kurrent-agendalogic-test
    agendalogic_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/agendalogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/agendalogic.h
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-agendalogic-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-agendalogic-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME kurrent-agendalogic COMMAND kurrent-agendalogic-test)

add_executable(kurrent-focusorder-test
    focusorder_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/focusorder.cpp
    ${CMAKE_SOURCE_DIR}/plugin/focusorder.h
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-focusorder-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-focusorder-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME kurrent-focusorder COMMAND kurrent-focusorder-test)

add_executable(kurrent-taskpalette-test
    taskpalette_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskpalette.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskpalette.h
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
)
target_include_directories(kurrent-taskpalette-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskpalette-test PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME kurrent-taskpalette COMMAND kurrent-taskpalette-test)

add_executable(kurrent-sharedsettings-test
    sharedsettings_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedsettings.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedsettings.h
)
target_include_directories(kurrent-sharedsettings-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_compile_definitions(kurrent-sharedsettings-test PRIVATE
    KURRENT_MAIN_XML="${CMAKE_SOURCE_DIR}/plasmoid/io.github.shrippen.Kurrent/contents/config/main.xml")
target_link_libraries(kurrent-sharedsettings-test PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Test
    KF6::ConfigCore
)
add_test(NAME kurrent-sharedsettings COMMAND kurrent-sharedsettings-test)

add_executable(kurrent-models-test
    models_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklistmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklistmodel.h
    ${CMAKE_SOURCE_DIR}/plugin/collectionlistmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/collectionlistmodel.h
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
)
target_include_directories(kurrent-models-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-models-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Test
    KPim6::AkonadiCore
)
add_test(NAME kurrent-models COMMAND kurrent-models-test)

add_executable(kurrent-calendar-test
    calendar_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.h
)
target_include_directories(kurrent-calendar-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-calendar-test PRIVATE
    Qt6::Core
    Qt6::Test
    KF6::CalendarCore
)
add_test(NAME kurrent-calendar COMMAND kurrent-calendar-test)

add_executable(kurrent-taskmerge-test
    taskmerge_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskmerge.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
)
target_include_directories(kurrent-taskmerge-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskmerge-test PRIVATE Qt6::Core Qt6::Test KF6::CalendarCore KF6::I18n)
add_test(NAME kurrent-taskmerge COMMAND kurrent-taskmerge-test)

add_executable(kurrent-tui-screens-test
    tui_screens_test.cpp
    ${CMAKE_SOURCE_DIR}/tui/screens.cpp
    ${CMAKE_SOURCE_DIR}/tui/screens.h
)
target_include_directories(kurrent-tui-screens-test PRIVATE ${CMAKE_SOURCE_DIR}/tui)
target_link_libraries(kurrent-tui-screens-test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME kurrent-tui-screens COMMAND kurrent-tui-screens-test)

add_executable(kurrent-sharedtasks-test
    sharedtasks_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedtasks.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
)
target_include_directories(kurrent-sharedtasks-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-sharedtasks-test PRIVATE
    Qt6::Core
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(NAME kurrent-sharedtasks COMMAND kurrent-sharedtasks-test)

add_executable(kurrent-akonadiitems-test
    akonadiitems_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiitems.cpp
)
target_include_directories(kurrent-akonadiitems-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-akonadiitems-test PRIVATE
    Qt6::Core
    Qt6::Test
    KF6::CalendarCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-akonadiitems COMMAND kurrent-akonadiitems-test)

add_executable(kurrent-taskstore-test
    taskstore_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/memorytaskstore.cpp
    ${CMAKE_SOURCE_DIR}/plugin/memorytaskstore.h
    ${CMAKE_SOURCE_DIR}/plugin/taskstore.h
)
target_include_directories(kurrent-taskstore-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskstore-test PRIVATE
    Qt6::Core
    Qt6::Test
    KF6::CalendarCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-taskstore COMMAND kurrent-taskstore-test)
set_tests_properties(kurrent-taskstore PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(kurrent-digest-test
    digest_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/digest.cpp
    ${CMAKE_SOURCE_DIR}/plugin/digest.h
)
target_include_directories(kurrent-digest-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-digest-test PRIVATE Qt6::Core Qt6::Test)
add_test(NAME kurrent-digest COMMAND kurrent-digest-test)

# TaskController + MemoryTaskStore: compile sources into the test binary because
# kurrentplugin hides symbols (-fvisibility=hidden).
find_package(KF6 REQUIRED COMPONENTS I18n)
set(KURRENT_CONTROLLER_TEST_SOURCES
    ${CMAKE_SOURCE_DIR}/plugin/taskcontroller.cpp
    ${CMAKE_SOURCE_DIR}/plugin/boardlogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sessionhooks.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskagenda.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskentry.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskpalette.cpp
    ${CMAKE_SOURCE_DIR}/plugin/focusorder.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskreminders.cpp
    ${CMAKE_SOURCE_DIR}/plugin/digest.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskundo.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskmerge.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskwriter.cpp
    ${CMAKE_SOURCE_DIR}/plugin/settingsbridge.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedtasks.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiloader.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadibusy.cpp
    ${CMAKE_SOURCE_DIR}/plugin/agendalogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
    ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklistmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/collectionlistmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedsettings.cpp
    ${CMAKE_SOURCE_DIR}/plugin/kurrentdbus.cpp
    ${CMAKE_SOURCE_DIR}/plugin/memorytaskstore.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonaditaskstore.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiitems.cpp
    ${CMAKE_SOURCE_DIR}/plugin/kurrentlogging.cpp
    ${CMAKE_SOURCE_DIR}/plugin/demodata.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskstore.h
)
add_executable(kurrent-taskcontroller-store-test
    taskcontroller_store_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-store-test PRIVATE
    # Same catalog as kurrentcore (plugin/CMakeLists.txt).
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-store-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-store-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
# Expected TaskController::devBuild() for this configuration (#33).
if(KURRENT_DEV_BUILD)
    set(_kurrent_expect_dev 1)
    set(_kurrent_expect_dev_qml true)
else()
    set(_kurrent_expect_dev 0)
    set(_kurrent_expect_dev_qml false)
endif()
target_compile_definitions(kurrent-taskcontroller-store-test PRIVATE
    KURRENT_TEST_EXPECT_DEV_BUILD=${_kurrent_expect_dev})
add_test(NAME kurrent-taskcontroller-store COMMAND kurrent-taskcontroller-store-test)
add_test(NAME kurrent-devbuild-marker
    COMMAND ${CMAKE_COMMAND} -DMARKER=${CMAKE_BINARY_DIR}/DevBuildMarker.qml
            -DEXPECTED=${_kurrent_expect_dev_qml} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_devbuild_marker.cmake)
add_test(NAME kurrent-update-flag
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR} -DMARKER=${CMAKE_BINARY_DIR}/DevBuildMarker.qml
            -DEXPECTED=${KURRENT_UPDATE_CHECK_BOOL} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_update_flag.cmake)
set_tests_properties(kurrent-taskcontroller-store PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# The full editor's create through the memory store; its own file keeps the store test short.
add_executable(kurrent-taskcontroller-editor-test
    taskcontroller_editor_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-editor-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-editor-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-editor-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-taskcontroller-editor COMMAND kurrent-taskcontroller-editor-test)
set_tests_properties(kurrent-taskcontroller-editor PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The refetch paths of the write pipeline (conflict, revision 0, reload) through the memory store.
add_executable(kurrent-taskcontroller-conflict-test
    taskcontroller_conflict_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-conflict-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-conflict-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-conflict-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-taskcontroller-conflict COMMAND kurrent-taskcontroller-conflict-test)
set_tests_properties(kurrent-taskcontroller-conflict PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Which version of a task wins when one arrives from Akonadi (applyItem), without Akonadi.
add_executable(kurrent-akonadiloader-test
    akonadiloader_test.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiloader.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadibusy.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiitems.cpp
    ${CMAKE_SOURCE_DIR}/plugin/collectionlistmodel.cpp
    ${CMAKE_SOURCE_DIR}/plugin/kurrentlogging.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedtasks.cpp
    ${CMAKE_SOURCE_DIR}/plugin/sharedsettings.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
    ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
    ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
)
target_compile_definitions(kurrent-akonadiloader-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}")
target_include_directories(kurrent-akonadiloader-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-akonadiloader-test PRIVATE
    Qt6::Core
    Qt6::Qml
    Qt6::Test
    KF6::ConfigCore
    KF6::CalendarCore
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(NAME kurrent-akonadiloader COMMAND kurrent-akonadiloader-test)
set_tests_properties(kurrent-akonadiloader PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Several controllers in one process (widgets, config pages) and what they share.
add_executable(kurrent-taskcontroller-multi-test
    taskcontroller_multi_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-multi-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-multi-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-multi-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-taskcontroller-multi COMMAND kurrent-taskcontroller-multi-test)
set_tests_properties(kurrent-taskcontroller-multi PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The Focus layout: its setting, rows and chips.
add_executable(kurrent-taskcontroller-focus-test
    taskcontroller_focus_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-focus-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-focus-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-focus-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
add_test(NAME kurrent-taskcontroller-focus COMMAND kurrent-taskcontroller-focus-test)
set_tests_properties(kurrent-taskcontroller-focus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The morning summary through the reminders of two controllers.
add_executable(kurrent-taskcontroller-digest-test
    taskcontroller_digest_test.cpp
    ${KURRENT_CONTROLLER_TEST_SOURCES}
)
target_compile_definitions(kurrent-taskcontroller-digest-test PRIVATE
    TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_WITH_DEMO
    KURRENT_TEST_DEMO_WORLD="${CMAKE_SOURCE_DIR}/demo/world.json")
target_include_directories(kurrent-taskcontroller-digest-test PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
target_link_libraries(kurrent-taskcontroller-digest-test PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::DBus
    Qt6::Concurrent
    Qt6::Test
    KF6::CalendarCore
    KF6::I18n
    KF6::ConfigCore
    KPim6::AkonadiCore
)
find_package(KF6 QUIET COMPONENTS Notifications)
if(TARGET KF6::Notifications)
    target_link_libraries(kurrent-taskcontroller-digest-test PRIVATE KF6::Notifications)
    target_compile_definitions(kurrent-taskcontroller-digest-test PRIVATE KURRENT_HAS_NOTIFICATIONS=1)
endif()
add_test(NAME kurrent-taskcontroller-digest COMMAND kurrent-taskcontroller-digest-test)
set_tests_properties(kurrent-taskcontroller-digest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# kurrentcore as built: catches a library that loses TRANSLATION_DOMAIN.
add_executable(kurrent-core-i18n-test core_i18n_test.cpp)
target_compile_definitions(kurrent-core-i18n-test PRIVATE
    KURRENT_TEST_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
    KURRENT_TEST_LOCALE_DIR="${CMAKE_BINARY_DIR}/locale")
target_link_libraries(kurrent-core-i18n-test PRIVATE kurrentcore Qt6::Test KF6::I18n)
add_test(NAME kurrent-core-i18n COMMAND kurrent-core-i18n-test)
set_tests_properties(kurrent-core-i18n PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
if(TARGET kurrent-translations)
    add_dependencies(kurrent-core-i18n-test kurrent-translations)
endif()

# The KRunner plugin as built: catches a plugin without TRANSLATION_DOMAIN.
if(TARGET kurrentrunner)
    find_package(KF6 REQUIRED COMPONENTS Runner CoreAddons)
    add_executable(kurrent-krunner-i18n-test krunner_i18n_test.cpp)
    target_compile_definitions(kurrent-krunner-i18n-test PRIVATE
        KURRENT_RUNNER_FILE="$<TARGET_FILE:kurrentrunner>"
        KURRENT_TEST_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
        KURRENT_TEST_LOCALE_DIR="${CMAKE_BINARY_DIR}/locale")
    target_link_libraries(kurrent-krunner-i18n-test PRIVATE KF6::Runner KF6::CoreAddons KF6::I18n Qt6::Test)
    add_dependencies(kurrent-krunner-i18n-test kurrentrunner)
    if(TARGET kurrent-translations)
        add_dependencies(kurrent-krunner-i18n-test kurrent-translations)
    endif()
    add_test(NAME kurrent-krunner-i18n COMMAND kurrent-krunner-i18n-test)
    set_tests_properties(kurrent-krunner-i18n PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# Performance benchmark (tests/perf_bench.cpp); not run by ctest.
option(KURRENT_BUILD_BENCH "Build the task-list performance benchmark" OFF)
if(KURRENT_BUILD_BENCH)
    add_executable(kurrent-perf-bench
        perf_bench.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskcontroller.cpp
        ${CMAKE_SOURCE_DIR}/plugin/boardlogic.cpp
        ${CMAKE_SOURCE_DIR}/plugin/sessionhooks.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskagenda.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskentry.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskpalette.cpp
        ${CMAKE_SOURCE_DIR}/plugin/focusorder.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskreminders.cpp
        ${CMAKE_SOURCE_DIR}/plugin/digest.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskundo.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskmerge.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskwriter.cpp
        ${CMAKE_SOURCE_DIR}/plugin/settingsbridge.cpp
        ${CMAKE_SOURCE_DIR}/plugin/sharedtasks.cpp
        ${CMAKE_SOURCE_DIR}/plugin/akonadiloader.cpp
        ${CMAKE_SOURCE_DIR}/plugin/akonadibusy.cpp
        ${CMAKE_SOURCE_DIR}/plugin/agendalogic.cpp
        ${CMAKE_SOURCE_DIR}/plugin/tasklogic.cpp
        ${CMAKE_SOURCE_DIR}/plugin/quickadd.cpp
        ${CMAKE_SOURCE_DIR}/plugin/quickdates.cpp
        ${CMAKE_SOURCE_DIR}/plugin/quickmatch.cpp
        ${CMAKE_SOURCE_DIR}/plugin/quickrepeat.cpp
        ${CMAKE_SOURCE_DIR}/plugin/quicksuggest.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskcalendar.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskeditorfields.cpp
        ${CMAKE_SOURCE_DIR}/plugin/tasklistmodel.cpp
        ${CMAKE_SOURCE_DIR}/plugin/collectionlistmodel.cpp
        ${CMAKE_SOURCE_DIR}/plugin/sharedsettings.cpp
        ${CMAKE_SOURCE_DIR}/plugin/kurrentdbus.cpp
        ${CMAKE_SOURCE_DIR}/plugin/memorytaskstore.cpp
        ${CMAKE_SOURCE_DIR}/plugin/akonaditaskstore.cpp
    ${CMAKE_SOURCE_DIR}/plugin/akonadiitems.cpp
        ${CMAKE_SOURCE_DIR}/plugin/kurrentlogging.cpp
        ${CMAKE_SOURCE_DIR}/plugin/demodata.cpp
        ${CMAKE_SOURCE_DIR}/plugin/taskstore.h
    )
    target_include_directories(kurrent-perf-bench PRIVATE ${CMAKE_SOURCE_DIR}/plugin)
    target_link_libraries(kurrent-perf-bench PRIVATE
        Qt6::Core Qt6::Gui Qt6::Qml Qt6::DBus Qt6::Concurrent Qt6::Test
        KF6::CalendarCore KF6::I18n KF6::ConfigCore KPim6::AkonadiCore)
endif()

set(_kurrent_test_targets
    kurrent-akonadiitems-test
    kurrent-tasklogic-test
    kurrent-quickadd-test
    kurrent-quickrepeat-test
    kurrent-agendalogic-test
    kurrent-boardlogic-test
    kurrent-focusorder-test
    kurrent-taskpalette-test
    kurrent-sharedsettings-test
    kurrent-models-test
    kurrent-calendar-test
    kurrent-taskmerge-test
    kurrent-taskstore-test
    kurrent-sharedtasks-test
    kurrent-taskcontroller-store-test
    kurrent-taskcontroller-editor-test
    kurrent-taskcontroller-conflict-test
    kurrent-taskcontroller-multi-test
    kurrent-akonadiloader-test
    kurrent-core-i18n-test
    kurrent-tui-screens-test
    kurrent-digest-test
    kurrent-taskcontroller-digest-test
    kurrent-taskcontroller-focus-test
)

find_package(Qt6 COMPONENTS QuickTest Qml Quick)
if(TARGET Qt6::QuickTest AND TARGET Qt6::Qml AND TARGET Qt6::Quick)
    add_executable(kurrent-qml-test qmltest.cpp)
    target_link_libraries(kurrent-qml-test PRIVATE Qt6::QuickTest Qt6::Qml Qt6::Quick KF6::I18n)
    target_compile_definitions(kurrent-qml-test PRIVATE
        TRANSLATION_DOMAIN="${KURRENT_TRANSLATION_DOMAIN}"
        QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
    )
    add_test(NAME kurrent-qml COMMAND kurrent-qml-test)
    set_tests_properties(kurrent-qml PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
    list(APPEND _kurrent_test_targets kurrent-qml-test)
endif()

add_test(NAME kurrent-i18n-catalog
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/i18n_catalog_test.sh"
)
set_tests_properties(kurrent-i18n-catalog PROPERTIES
    SKIP_RETURN_CODE 77
)

add_test(NAME kurrent-check-targets
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/check_targets_test.sh"
)

add_test(NAME kurrent-id-move
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/id_move_test.sh"
)

add_test(NAME kurrent-plasma-restart
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/plasma_restart_test.sh"
)

add_test(NAME kurrent-plasmoidviewer
    COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/plasmoidviewer_smoke.sh"
)
set_tests_properties(kurrent-plasmoidviewer PROPERTIES
    SKIP_RETURN_CODE 77
)

if(TARGET kurrent-krunner-i18n-test)
    list(APPEND _kurrent_test_targets kurrent-krunner-i18n-test)
endif()

add_custom_target(kurrent-check ALL
    # -C only with a configuration: without CMAKE_BUILD_TYPE "-C" would get no value and fail.
    COMMAND ${CMAKE_CTEST_COMMAND} --force-new-ctest-process --output-on-failure
            "$<$<BOOL:$<CONFIG>>:-C;$<CONFIG>>" -E kurrent-plasmoidviewer
    COMMAND_EXPAND_LISTS
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DEPENDS ${_kurrent_test_targets}
    COMMENT "Running Kurrent unit tests"
)
