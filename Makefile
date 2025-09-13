main:
	cmake --build build -j 12
	./build/src/test
run:
	./build/src/gen_no_red ../init/src/main.cpp
configure:
	cmake -B build
