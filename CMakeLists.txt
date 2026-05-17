cmake_minimum_required(VERSION 3.10)
project(gitw C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_EXTENSIONS ON)

add_compile_options(-Wall -Wextra -pedantic)

add_executable(gitw
	gitw.c
	gitw_main.c
	rules.c
	override.c
	log.c
	message.c
	suffix.c
	exceptions.c
)

install(TARGETS gitw DESTINATION bin)
