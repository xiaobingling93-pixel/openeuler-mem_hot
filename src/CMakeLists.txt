project(mem_hot)
aux_source_directory(. SOURCE)

add_executable(${PROJECT_NAME} ${SOURCE})

target_link_libraries(${PROJECT_NAME} kperf)