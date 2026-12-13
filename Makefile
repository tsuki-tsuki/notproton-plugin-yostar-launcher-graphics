CC = clang
CFLAGS = -O2 -Wall -Wextra -Werror -mmacosx-version-min=11.0
.PHONY: build test release clean
build: build/launcher-graphics.dylib
build/launcher-graphics.dylib: launcher_graphics.c routing.h
	@mkdir -p build
	$(CC) $(CFLAGS) -arch x86_64 -arch arm64 -dynamiclib launcher_graphics.c -o $@
	codesign --force --sign - $@
test:
	@mkdir -p build
	$(CC) $(CFLAGS) tests/policy.c -o build/policy-test
	./build/policy-test
release: build
	rm -rf build/package
	NOTPROTON_SUPPORT_DIR="$(CURDIR)/build/package" ./install.sh
	mkdir -p dist
	rm -f dist/notproton-plugin-yostar-launcher-dxmt.zip
	cd build/package && /usr/bin/zip -q -r ../../dist/notproton-plugin-yostar-launcher-dxmt.zip plugins
clean:
	rm -rf build dist
