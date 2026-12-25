cmake_minimum_required(VERSION 3.20)

project(EunomiaDB VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Database Engine
add_library(edb STATIC
 src/database.c

 # Core
 src/core/serialize.c
 src/core/value.c
 src/core/value_codec.c

 # Memory
 src/memory/pointer.c

 # Storage
 src/storage/storage.c
 src/storage/file_header.c

 # Pager
 src/pager/pager.c
 src/pager/page_type.c

 # Record
 src/record/record.c
 src/record/record_codec.c
 src/record/record_page.c
 src/record/record_store.c

 # Schema
 src/schema/schema.c
 src/schema/schema_codec.c
 src/schema/schema_page.c
 src/schema/schema_store.c
)

target_include_directories(edb PUBLIC
 ${PROJECT_SOURCE_DIR}/include
)

target_include_directories(edb PRIVATE
 ${PROJECT_SOURCE_DIR}/src
)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
 target_compile_options(edb PRIVATE
  -Wall
  -Wextra
  -Wpedantic
 )
elseif(MSVC)
 target_compile_options(edb PRIVATE /W4)
endif()

# CLI
add_executable(edb_cli
 cli/main.c
)

target_link_libraries(edb_cli PRIVATE edb)

# Tests
include(CTest)

if(BUILD_TESTING)
 # Database Test
add_executable(edb_test
    tests/test_database.c
)

target_include_directories(edb_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(edb_test PRIVATE edb)

add_test(
    NAME DatabaseTest
    COMMAND edb_test
)
 # Storage Test
 add_executable(edb_storage_test
  tests/test_storage.c
 )

 target_include_directories(edb_storage_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_storage_test PRIVATE edb)

 add_test(NAME StorageTest COMMAND edb_storage_test)

 # Pointer Test
 add_executable(edb_pointer_test
  tests/test_pointer.c
 )

 target_include_directories(edb_pointer_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_pointer_test PRIVATE edb)

 add_test(NAME PointerTest COMMAND edb_pointer_test)

 # Serialization Test
 add_executable(edb_serialize_test
  tests/test_serialize.c
 )

 target_include_directories(edb_serialize_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_serialize_test PRIVATE edb)

 add_test(NAME SerializeTest COMMAND edb_serialize_test)

 # File Header Test
 add_executable(edb_file_header_test
  tests/test_file_header.c
 )

 target_include_directories(edb_file_header_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_file_header_test PRIVATE edb)

 add_test(
  NAME FileHeaderTest
  COMMAND edb_file_header_test
 )

 # Pager Test
 add_executable(edb_pager_test
  tests/test_pager.c
 )

 target_include_directories(edb_pager_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_pager_test PRIVATE edb)

 add_test(
  NAME PagerTest
  COMMAND edb_pager_test
 )

 # Value Test
 add_executable(edb_value_test
  tests/test_value.c
 )

 target_include_directories(edb_value_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_value_test PRIVATE edb)

 add_test(
  NAME ValueTest
  COMMAND edb_value_test
 )

 # Value Codec Test
 add_executable(edb_value_codec_test
  tests/test_value_codec.c
 )

 target_include_directories(edb_value_codec_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_value_codec_test PRIVATE edb)

 add_test(
  NAME ValueCodecTest
  COMMAND edb_value_codec_test
 )

 # Record Test
 add_executable(edb_record_test
  tests/test_record.c
 )

 target_include_directories(edb_record_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_record_test PRIVATE edb)

 add_test(
  NAME RecordTest
  COMMAND edb_record_test
 )

 # Record Codec Test
 add_executable(edb_record_codec_test
  tests/test_record_codec.c
 )

 # Record Page Test
 add_executable(edb_record_page_test
  tests/test_record_page.c
 )

 target_include_directories(edb_record_page_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_record_page_test PRIVATE edb)

 add_test(
  NAME RecordPageTest
  COMMAND edb_record_page_test
 )

 target_include_directories(edb_record_codec_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_record_codec_test PRIVATE edb)

 add_test(
  NAME RecordCodecTest
  COMMAND edb_record_codec_test
 )

 # Record Store Test
 add_executable(edb_record_store_test
  tests/test_record_store.c
 )

 target_include_directories(edb_record_store_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_record_store_test PRIVATE edb)

 add_test(
  NAME RecordStoreTest
  COMMAND edb_record_store_test
 )

 # Schema Test
 add_executable(edb_schema_test
  tests/test_schema.c
 )

 target_include_directories(edb_schema_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_schema_test PRIVATE edb)

 add_test(
  NAME SchemaTest
  COMMAND edb_schema_test
 )

 # Schema Codec Test
 add_executable(edb_schema_codec_test
  tests/test_schema_codec.c
 )

 target_include_directories(edb_schema_codec_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_schema_codec_test PRIVATE edb)

 add_test(
  NAME SchemaCodecTest
  COMMAND edb_schema_codec_test
 )

# Page Type Test
add_executable(edb_page_type_test
    tests/test_page_type.c
)

target_include_directories(edb_page_type_test PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_link_libraries(edb_page_type_test PRIVATE edb)

add_test(
    NAME PageTypeTest
    COMMAND edb_page_type_test
)

 # Schema Page Test
 add_executable(edb_schema_page_test
  tests/test_schema_page.c
 )

 target_include_directories(edb_schema_page_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_schema_page_test PRIVATE edb)

 add_test(
  NAME SchemaPageTest
  COMMAND edb_schema_page_test
 )

 # Schema Store Test
 add_executable(edb_schema_store_test
  tests/test_schema_store.c
 )

 target_include_directories(edb_schema_store_test PRIVATE
  ${PROJECT_SOURCE_DIR}/src
 )

 target_link_libraries(edb_schema_store_test PRIVATE edb)

 add_test(
  NAME SchemaStoreTest
  COMMAND edb_schema_store_test
 )
endif()