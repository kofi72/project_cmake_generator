main:
	cmake --build build -j 12
	./build/src/test
run:
	./build/src/generate_cmake ../init/src/main.cpp ../init/src/bin/shell.cpp ../init/src/bin/diskman.cpp ../init/src/bin/list.cpp
dryrun:
	./build/src/generate_cmake --dry-run ../init/src/main.cpp ../init/src/bin/shell.cpp ../init/src/bin/diskman.cpp ../init/src/bin/list.cpp
forcerun:
	./build/src/generate_cmake --force ../init/src/main.cpp ../init/src/bin/shell.cpp ../init/src/bin/diskman.cpp ../init/src/bin/list.cpp
clean:
	rm ../init/src/CMakeLists.txt ../init/src/shared/CMakeLists.txt ../init/src/bin/CMakeLists.txt
configure:
	cmake -B build
