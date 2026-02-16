CMAKE_MINIMUM_REQUIRED(VERSION 2.8)

ADD_SUBDIRECTORY(googletest)

SET(CMAKE_CXX_STANDARD 11)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)

ADD_EXECUTABLE(main
    src/CheckingAccount.cpp
    src/CheckingAccountProxy.cpp
    src/SavingAccount.cpp
    src/SavingAccountProxy.cpp
    src/accountList.cpp
    src/csvSave.cpp
    src/txtSave.cpp
    src/main.cpp
)

ADD_EXECUTABLE(test
    src/CheckingAccount.cpp
    src/CheckingAccountProxy.cpp
    src/SavingAccount.cpp
    src/SavingAccountProxy.cpp
    src/accountList.cpp
    src/csvSave.cpp
    src/txtSave.cpp
    src/LedgerService.cpp
    test.cpp
)

SET(LEDGER_SERVICE_SOURCES
    src/FileAccountRepository.cpp
    src/LedgerService.cpp
    src/service_main.cpp
)

FIND_PACKAGE(PostgreSQL)
IF(PostgreSQL_FOUND)
    LIST(APPEND LEDGER_SERVICE_SOURCES src/PostgresAccountRepository.cpp)
ENDIF()

ADD_EXECUTABLE(ledger_service ${LEDGER_SERVICE_SOURCES})

IF(PostgreSQL_FOUND)
    INCLUDE_DIRECTORIES(${PostgreSQL_INCLUDE_DIRS})
    TARGET_LINK_LIBRARIES(ledger_service ${PostgreSQL_LIBRARIES})
    ADD_DEFINITIONS(-DUSE_POSTGRES=1)
ENDIF()

TARGET_LINK_LIBRARIES(test gtest)
TARGET_COMPILE_DEFINITIONS(test PRIVATE gtest_disable_pthreads=ON)
