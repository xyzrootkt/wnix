CMAKE ?= cmake
CLANG_FORMAT ?= clang-format
BUILD_DIR ?= build
FORMAT_DIRS := tools/wnix kernel/include kernel/runtime tests templates examples
EXAMPLE_DIRS := $(patsubst %/CMakeLists.txt,%,$(wildcard examples/*/CMakeLists.txt))

.PHONY: all configure test examples docs docs-clean format format-check install help

all: configure
	$(CMAKE) --build "$(BUILD_DIR)"

configure:
	$(CMAKE) -S . -B "$(BUILD_DIR)" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

test: all
	ctest --test-dir "$(BUILD_DIR)" --output-on-failure

examples:
	@set -eu; \
	for example in $(EXAMPLE_DIRS); do \
		$(CMAKE) -S "$$example" -B "$$example/build"; \
		$(CMAKE) --build "$$example/build"; \
	done

format:
	find $(FORMAT_DIRS) \
		-type d \( -name build -o -name third_party \) -prune -o \
		-type f \( -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.h' -o -name '*.hpp' \) \
		-print0 | xargs -0 -r "$(CLANG_FORMAT)" -i

format-check:
	find $(FORMAT_DIRS) \
		-type d \( -name build -o -name third_party \) -prune -o \
		-type f \( -name '*.c' -o -name '*.cc' -o -name '*.cpp' -o -name '*.h' -o -name '*.hpp' \) \
		-print0 | xargs -0 -r "$(CLANG_FORMAT)" --dry-run --Werror

install: all
	$(CMAKE) --install "$(BUILD_DIR)"

docs:
	@set -eu; \
	if command -v doxygen >/dev/null 2>&1; then \
		doxygen docs/Doxyfile; \
		printf 'Built documentation: build/docs/html/index.html\n'; \
	else \
		printf 'doxygen is not installed\n' >&2; \
		exit 127; \
	fi

docs-clean:
	rm -rf -- build/docs

help:
	@printf '%s\n' \
		'make [all]       Configure and build the SDK, CLI, and tests' \
		'make test        Build and run the test suite' \
		'make examples    Build projects under examples/' \
		'make docs        Generate dynamic API documentation with Doxygen' \
		'make docs-clean  Remove generated documentation' \
		'make format      Format project C/C++ sources with clang-format' \
		'make format-check Check source formatting without changing files' \
		'make install     Build and install wnix' \
		'make configure   Configure the root CMake project'
