.PHONY: all rom test clean
all: rom

# On the Mac, build the SDK in Docker. Inside Docker, N64_INST is already set.
ifeq ($(N64_INST),)
.PHONY: sdk sdk-headers
sdk:
	@echo "Preparing the N64 SDK (cached after the first build)..."
	@docker build --quiet --platform linux/amd64 --tag pong64-sdk - < Dockerfile > /dev/null

# Give local editors the same headers as the compiler inside Docker.
sdk-headers: sdk
	@mkdir -p .rdk/include
	@docker run --rm --platform linux/amd64 --network none \
		--user "$$(id -u):$$(id -g)" --volume "$(CURDIR)/.rdk/include:/headers" \
		pong64-sdk cp -R /n64_toolchain/mips64-elf/include/. /headers/

rom: sdk
	@docker run --rm --platform linux/amd64 --network none \
		--user "$$(id -u):$$(id -g)" --volume "$(CURDIR):/project" pong64-sdk make rom
else
BUILD_DIR := build
SOURCE_DIR := src
N64_ROM_TITLE := "Pong64"
include $(N64_INST)/include/n64.mk

rom: pong64.z64
build/pong64.elf: build/main.o build/game.o
-include $(wildcard build/*.d)
endif

# Only the console entry point needs the SDK. Test the game rules locally.
test:
	@mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -pedantic -Isrc src/game.cpp tests/game_test.cpp -o build/game_test
	./build/game_test

clean:
	$(RM) -r build pong64.z64
