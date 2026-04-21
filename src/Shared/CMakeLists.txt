cmake_minimum_required(VERSION 3.10)
project(SharedLibrary)

add_library(Shared SHARED automat.cpp automat.h Interpret.h communicationManager.cpp parser.h parser.cpp Interpret.cpp
    AutomatonModel.h
    AutomatonModel.cpp
    communicationManager.h
    ConditionEvaluator.h
    ConditionEvaluator.cpp)

target_include_directories(Shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
