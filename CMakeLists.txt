cmake_minimum_required(VERSION 3.20)

project(sensor_storage VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(sensor_storage
    src/TreeStorage.cpp
    src/MapStorage.cpp
    src/HashStorage.cpp
    src/HybridStorage.cpp
    src/StorageFactory.cpp
    src/StorageEngine.cpp
    src/InstrumentedStorage.cpp
    src/InstrumentedPmrResource.cpp
)

target_include_directories(sensor_storage PUBLIC include)
target_compile_features(sensor_storage PUBLIC cxx_std_20)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sensor_storage PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(sensor_app
    src/main.cpp
)

add_executable(sensor_benchmarks
    benchmarks/benchmark_main.cpp
)

target_link_libraries(sensor_app PRIVATE sensor_storage)
target_link_libraries(sensor_benchmarks PRIVATE sensor_storage)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sensor_app PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(sensor_benchmarks PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(sensor_tests
    tests/test_main.cpp
    tests/test_sensordata.cpp
    tests/test_sensorrecord.cpp
    tests/test_supervision.cpp
    tests/test_mapstorage.cpp
    tests/test_hashstorage.cpp
    tests/test_storagefactory.cpp
    tests/test_storage_contract.cpp
    tests/test_hybridstorage.cpp
    tests/test_storage_engine.cpp
    tests/test_memory_audits.cpp
    tests/test_memory_cases.cpp
)

target_link_libraries(sensor_tests PRIVATE sensor_storage)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(sensor_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(SENSOR_BUILD_AUDIT_DEMOS "Build isolated incorrect audit demos (not run by CTest)" OFF)
if(SENSOR_BUILD_AUDIT_DEMOS)
    find_package(Threads REQUIRED)

    add_executable(sensor_audit_demos
        tests/audit_demos.cpp
    )
    target_include_directories(sensor_audit_demos PRIVATE include)
    target_link_libraries(sensor_audit_demos PRIVATE Threads::Threads)

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_definitions(sensor_audit_demos PRIVATE _GLIBCXX_DEBUG)
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(sensor_audit_demos PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

enable_testing()

set(SENSOR_TEST_CASES
    SensorData_AcceptsValidData
    SensorData_AcceptsMinimumValues
    SensorData_AcceptsMaximumValues
    SensorData_RejectsBelowMinimum
    SensorData_RejectsAboveMaximum
    SensorData_RejectsNaN
    SensorData_RejectsInfinity
    SensorRecord_CreatesCompleteSensor
    SensorRecord_ValidatesMeasurementWithAdvancedRules
    SensorRecord_AcceptsEmptyMetadataButRequiresValidMeasurement
    Supervision_EngineAddsRejectsDuplicateAndFindsById
    Supervision_UpdateKeepsIdAndChangesOtherFields
    Supervision_RemoveMissingRecordsIsReported
    Supervision_TreeStrategySupportsFullCrudContract
    Supervision_HashStrategySupportsFullCrudContract
    Supervision_HybridStrategySupportsFullCrudContract
    Supervision_AllStrategiesHaveSameOrderedTraversal
    Supervision_FactoryCreatesEveryEngineStrategy
    Supervision_DecoratorInstrumentsCrudOperations
    Supervision_HybridIndexesStayCoherentAfterCrud
    MapStorage_StartsEmpty
    MapStorage_PutValidData
    MapStorage_GetExisting
    MapStorage_GetMissing
    MapStorage_Contains
    MapStorage_EraseExisting
    MapStorage_EraseMissing
    MapStorage_ReplaceExisting
    MapStorage_SizeTracksOperations
    MapStorage_ClearRemovesAll
    MapStorage_ClearOnEmptyIsSafe
    MapStorage_KeysAscending
    MapStorage_RangeValid
    MapStorage_RangeInclusiveBounds
    MapStorage_RangeInverted
    MapStorage_RangeNoMatch
    MapStorage_RejectsInvalidWithoutInsertion
    MapStorage_RejectsInvalidWithoutOverwrite
    HashStorage_StartsEmpty
    HashStorage_PutValidData
    HashStorage_GetExisting
    HashStorage_GetMissing
    HashStorage_Contains
    HashStorage_EraseExisting
    HashStorage_EraseMissing
    HashStorage_ReplaceExisting
    HashStorage_SizeTracksOperations
    HashStorage_ClearRemovesAll
    HashStorage_ClearOnEmptyIsSafe
    HashStorage_KeysAscending
    HashStorage_RangeValid
    HashStorage_RangeInclusiveBounds
    HashStorage_RangeInverted
    HashStorage_RangeNoMatch
    HashStorage_RejectsInvalidWithoutInsertion
    HashStorage_RejectsInvalidWithoutOverwrite
    StorageFactory_CreatesTreeStorage
    StorageFactory_CreatesHashStorage
    StorageFactory_ReturnsIndependentInstances
    StorageContract_TreeStorageMatchesCommonContract
    StorageContract_HashStorageMatchesCommonContract
    StorageContract_TreeAndHashProduceSameObservableResults
    StorageContract_HybridStorageMatchesCommonContract
    HybridStorage_StartsEmpty
    HybridStorage_PutGetAndOrderedKeys
    HybridStorage_ReplaceKeepsSingleObject
    HybridStorage_EraseAndClear
    HybridStorage_RejectsInvalidWithoutInsertion
    HybridStorage_RollbackOnInjectedException
    StorageFactory_CreatesHybridStorage
    StorageEngine_DefaultUsesWorkingStorage
    StorageEngine_CanUseInstrumentedDecorator
    Audit_C1_MapEraseIteratorSafePattern
    Audit_C2_UnorderedMapRehashInvalidation
    Audit_C3_ObserverPointerLifetime
    Audit_C4_SharedPtrCycle
    Audit_C5_PmrResourceLifetime
    Audit_C6_ExceptionBetweenIndexesCoveredByHybridTest
    Audit_C7_DeepRecursiveDestructionAvoided
    Audit_C8_DataRacePreventedWithMutex
    Memory_C1_MapEraseIteratorSafePattern
    Memory_C2_UnorderedMapRehashInvalidation
    Memory_C3_ObserverPointerLifetime
    Memory_C6_ExceptionBetweenIndexesRollback
    Pmr_InstrumentedResourceCountsAllocations
    Pmr_UnsynchronizedPoolResourceComparison
    Pmr_ResourceOutlivesContainer
)

foreach(test_case IN LISTS SENSOR_TEST_CASES)
    add_test(NAME ${test_case} COMMAND sensor_tests ${test_case})
endforeach()
