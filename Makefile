CC = clang
CFLAGS = -O2 -Wall -Wextra -Werror -mmacosx-version-min=11.0
.PHONY: build test clean
build: build/launcher-graphics.dylib
build/launcher-graphics.dylib: launcher_graphics.c routing.h
	@mkdir -p build
	$(CC) $(CFLAGS) -arch arm64 -dynamiclib launcher_graphics.c -o build/arm64.dylib
	$(CC) $(CFLAGS) -arch x86_64 -dynamiclib launcher_graphics.c -o build/x86_64.dylib
	lipo -create build/arm64.dylib build/x86_64.dylib -output $@
	codesign --force --sign - $@
test:
	@mkdir -p build
	$(CC) $(CFLAGS) tests/policy.c -o build/policy-test
	./build/policy-test
clean:
	rm -rf build
