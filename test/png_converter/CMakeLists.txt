add_executable(PngThumbnailTest PngThumbnailTest.cpp
  ${REPO_ROOT}/lib/PngToBmpConverter/PngToBmpConverter.cpp
  ${REPO_ROOT}/lib/GfxRenderer/BitmapHelpers.cpp
  ${REPO_ROOT}/lib/miniz/src/InflateStream.cpp ${REPO_ROOT}/lib/miniz/src/miniz_impl.c
  ${REPO_ROOT}/lib/Memory/BuildScratch.cpp)
target_include_directories(PngThumbnailTest PRIVATE stubs ${REPO_ROOT}/lib/miniz/src ../pxc_v2/stubs ../gif_support/stubs
  ${REPO_ROOT}/lib/PngToBmpConverter ${REPO_ROOT}/lib/GfxRenderer ${REPO_ROOT}/lib/Memory)
target_compile_definitions(PngThumbnailTest PRIVATE PNG_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
target_link_libraries(PngThumbnailTest PRIVATE crosspoint_test_common GTest::gtest_main)
gtest_discover_tests(PngThumbnailTest)
