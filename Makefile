main:
	cmake --build build -j 12
	./build/src/test
run:
	./build/src/generate_cmake ../init/src/main.cpp
configure:
	cmake -B build
