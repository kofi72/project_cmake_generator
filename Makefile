main:
	cmake --build build
	./build/src/test
run:
	./build/src/gen_no_red ../init/src/main.cpp
