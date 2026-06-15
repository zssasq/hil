tgz_xavier:
	@echo "###################################################"
	@echo "# Make xavier tgz"
	@echo "###################################################"
	@echo ""
	@sudo bash /usr/local/ADBuildTools/v0.0.1/toolchains/xavier/set_xavier_cross_compiling_env.bash
	@source /opt/jetson/opt/ros/melodic/setup.bash
	@mkdir -p build
	@cd build; \
	cmake .. \
		-DCMAKE_TOOLCHAIN_FILE=../cmake/cross_toolchains/xavier-toolchain-file.cmake \
		-DCMAKE_BUILD_TYPE="Release" \
		-DCMAKE_INSTALL_PREFIX="/opt/senseauto/tmp/senseauto-sensors" \
		-DCATKIN_BUILD_BINARY_PACKAGE="1" \
		-DMODULE_VERSION="$(TGZ_VER)$(CLEAN_VER)"; \
	make package --no-print-directory -j$(JOBS)
	@sudo rm -rf /home/sensetime/ws/jetson
	@sudo rm -rf /usr/local/cuda
	@sudo ln -s /usr/local/cuda-11.1 /usr/local/cuda

tgz_mdc:
	@echo "###################################################"
	@echo "# Make tgz mdc "
	@echo "###################################################"
	@mkdir -p build
	@cd build; \
	cmake .. \
		-DCMAKE_TOOLCHAIN_FILE=../cmake/cross_toolchains/mdc-toolchain-file.cmake \
		-DCMAKE_BUILD_TYPE="Release" \
		-DCMAKE_INSTALL_PREFIX="/opt/senseauto/tmp/senseauto-sensors" \
		-DCATKIN_BUILD_BINARY_PACKAGE="1" \
		-DMODULE_VERSION="$(TGZ_VER)$(CLEAN_VER)"; \
	make package --no-print-directory -j$(JOBS)

tgz_mdc_adc: tgz_mdc

tgz_j6e:
	@echo "###################################################"
	@echo "# Make tgz_j6e"
	@echo "###################################################"
	@echo ""
	@mkdir -p build
	@if [[ "$(TGZ_VER)" =~ "gac-j5-dev" ]]; then \
		cd build; \
		rm *.tar.gz; \
		cmake .. \
			-DCMAKE_PREFIX_PATH=/opt/senseauto_active/senseauto-3rdparty/3rdparty \
			-DCMAKE_TOOLCHAIN_FILE=../cmake/cross_toolchains/gac-j5-toolchain-file.cmake \
			-DCMAKE_BUILD_TYPE="Release" \
			-DBUILD_J6E=ON \
			-DCMAKE_INSTALL_PREFIX="/opt/senseauto/tmp/senseauto-sensors" \
			-DCATKIN_BUILD_BINARY_PACKAGE="1" \
			-DMODULE_VERSION="$(TGZ_VER)$(CLEAN_VER)"; \
		make package --no-print-directory -j8; \
	else \
		cd build; \
		rm *.tar.gz; \
		cmake .. \
			-DCMAKE_PREFIX_PATH=/opt/senseauto_active/senseauto-3rdparty/3rdparty \
			-DCMAKE_TOOLCHAIN_FILE=../cmake/cross_toolchains/gac-j5-toolchain-file.cmake \
			-DCMAKE_BUILD_TYPE="Release" \
			-DBUILD_J6E=ON \
			-DCMAKE_INSTALL_PREFIX="/opt/senseauto/tmp/senseauto-sensors" \
			-DCATKIN_BUILD_BINARY_PACKAGE="1" \
			-DMODULE_VERSION="$(TGZ_VER).gac-xh8.gac-j5-dev.${VERSIONS_MD5}.gac-tgz-j5$(CLEAN_VER)"; \
		make package --no-print-directory -j8; \
	fi
