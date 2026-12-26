# The cxxcover tool, split into one small library per module plus the CLI.
#
#   cli ──► analysis ──► (model, added in Phase 2)
#     └───► report    (added in Phase 4)
#     └───► instrument (added in Phase 6)
#
# Each module is a STATIC library so it can later be tested on its own.

configure_file(
    ${CMAKE_SOURCE_DIR}/include/cxxcover/Version.h.in
    ${CMAKE_BINARY_DIR}/generated/cxxcover/Version.h
    @ONLY
)

# --- analysis: walks the Clang AST ------------------------------------------
add_library(cxxcover_analysis STATIC
    analysis/Analyzer.cpp
)
target_include_directories(cxxcover_analysis PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(cxxcover_analysis PUBLIC cxxcover::clang)

# --- report: reads coverage.dat and prints percentages ------------------------
add_library(cxxcover_report STATIC
    report/Report.cpp
)
target_include_directories(cxxcover_report PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(cxxcover_report PUBLIC cxxcover::clang)

# --- cli: argument parsing, produces build/cxxcover -------------------------
add_executable(cxxcover
    cli/main.cpp
)
target_include_directories(cxxcover PRIVATE ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(cxxcover PRIVATE cxxcover_analysis cxxcover_report)
