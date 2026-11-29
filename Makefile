all:
	@cmake build
	@cd build && make
	@mv ./build/build/Inference .
debug:
	@cmake build -DDEBUG_FLAG=TRUE
	@cd build && make
	@mv ./build/build/Inference .

first:
	@mkdir build
	@cmake . -B build
	@cd build && make
	@mv ./build/build/Inference .
clean:
	@rm -r build
	@rm -f Inference
	@rm -r CMakeFiles

