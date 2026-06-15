SHELL := /bin/bash
TGZ_VER := 0.$$(date '+%y%m%d.%H%M')+$$(git rev-parse --short HEAD)
CLEAN_VER := $$([[ -z $$(git status -s) ]] || echo '.dirty')
MAKEFILE_PATH := $(abspath $(lastword $(MAKEFILE_LIST)))
MAKEFILE_FOLDER_PATH := $(subst Makefile,,$(MAKEFILE_PATH))
JOBS := 4

COLOR_RED := \033[1;31m
COLOR_GREEN := \033[1;32m
COLOR_YELLOW := \033[1;33m
COLOR_RESET := \033[0m

include target_platform.mk

clean:
	@rm -r build

install_deps:
	@echo "###################################################"
	@echo "# Install Dependencies"
	@echo "###################################################"
	@echo ""
	@if [ -f $(MAKEFILE_FOLDER_PATH)/tgz_dependencies.txt ]; then \
	cat $(MAKEFILE_FOLDER_PATH)/tgz_dependencies.txt | while read line; \
	do \
		/bin/echo -e "installing dependency : $(COLOR_GREEN)$$line$(COLOR_RESET)"; \
		sudo apt install -y $$line; \
	done \
	else \
	/bin/echo -e "File tgz_dependencies.txt not found. \n$(COLOR_YELLOW)Skip installing dependencies.$(COLOR_RESET)"; \
	fi

tgz:
	@echo "###################################################"
	@echo "# Make tgz"
	@echo "###################################################"
	@echo ""
	@mkdir -p build
	@cd build; \
	cmake .. \
		-DCMAKE_TOOLCHAIN_FILE=../cmake/cross_toolchains/x86-toolchain-file.cmake \
		-DCMAKE_BUILD_TYPE="Debug" \
		-DCMAKE_INSTALL_PREFIX="/opt/senseauto/tmp/senseauto-sim" \
		-DCATKIN_BUILD_BINARY_PACKAGE="1" \
		-DMODULE_VERSION="$(TGZ_VER)$(CLEAN_VER)"; \
	make package --no-print-directory -j8

install:
	@echo "###################################################"
	@echo "# Install tgz package"
	@echo "###################################################"
	@echo ""
	sudo senseauto-pkm install --version build --local .

test:
	@echo "###################################################"
	@echo "# Test"
	@echo "###################################################"
	@echo ""
	@mkdir -p build
	@cd build; \
	make test

format:
	@find . -not -path '*/build/*' \( -name '*.cpp' -o -name '*.h' -o -name '*.cc' \) | xargs clang-format-4.0 -i


lint:
	@cpplint --exclude=./build/* \
		--exclude=./build/*/* \
		--exclude=./build/*/*/* \
		--exclude=./build/*/*/*/* \
		--exclude=./build/*/*/*/*/* \
		--exclude=./build/*/*/*/*/*/* \
		--exclude=./build/*/*/*/*/*/*/* \
		--exclude=./build/*/*/*/*/*/*/*/* \
		--exclude=./build/*/*/*/*/*/*/*/*/* \
		--exclude=./build/*/*/*/*/*/*/*/*/*/* \
		--extensions=c,cc,h,hpp,c++,h++,hh,cu,cpp,hxx,cxx,cuh \
		--recursive --filter=-build/c++11 \
		--root=$(pwd) \
		--counting=detailed \
		--linelength=80 \
		--output=junit \
		modules \
		tests
	@cppcheck -ibuild/ \
		--suppress=*:*.pb.* \
		--verbose \
		--xml-version=2 --xml \
		--quiet --enable=warning,style,performance,portability \
		--inline-suppr \
		modules \
		tests
