# Top-level entry points. The app builds through scripts/dev-build.sh against
# the KDE snap SDK (DOCS/DECISIONS.md ADR-001).
#
#   make build     configure and build the app with tests, warnings as errors on new code
#   make test      build, then ctest
#   make lint      clang-format, clang-tidy (new code only, ADR-002), shellcheck, reuse (ADR-006)
#   make format    apply clang-format to new code
#   make screenshots  store screenshots into dist/screenshots/store/ (scripts/store-grabs.sh)

BUILD_DIR ?= build-sdk
# Every core for tests and clang-tidy; the build uses them already (dev-build.sh).
NPROC := $(shell nproc)

# Code held to the omnidict standards. Legacy src/ and the older modules are
# left as they are until they are cleaned up (ADR-002).
STRICT_DIRS := tests $(wildcard modules/OfflineTranslation modules/AppShell modules/GlobalShortcut)
CXX_SOURCES := $(shell find $(STRICT_DIRS) -name '*.cpp' -o -name '*.h')
# Other platforms' files are not in this build's compile database.
TIDY_SOURCES := $(filter-out %_win.cpp %_none.cpp,$(shell find $(STRICT_DIRS) -name '*.cpp'))

.PHONY: all build test lint format clean screenshots

all: test

build:
	GLATE_BUILD_DIR=$(abspath $(BUILD_DIR)) \
	GLATE_CMAKE_ARGS="-DGLATE_BUILD_TESTS=ON -DGLATE_WERROR=ON $(GLATE_CMAKE_ARGS)" \
	scripts/dev-build.sh

test: build
	GLATE_BUILD_DIR=$(abspath $(BUILD_DIR)) scripts/dev-run.sh --ctest -j$(NPROC)

lint: build
	clang-format --dry-run --Werror $(CXX_SOURCES)
	printf '%s\n' $(TIDY_SOURCES) | xargs -P$(NPROC) -n1 \
		clang-tidy -p $(BUILD_DIR) --quiet --warnings-as-errors='*'
	shellcheck -x scripts/*.sh
	uvx reuse lint

format:
	clang-format -i $(CXX_SOURCES)

clean:
	rm -rf $(BUILD_DIR) compile_commands.json

screenshots: build
	GLATE_BUILD_DIR=$(abspath $(BUILD_DIR)) scripts/store-grabs.sh
