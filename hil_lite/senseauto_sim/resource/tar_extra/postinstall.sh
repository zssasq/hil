#!/bin/bash

. $1/tmp/senseauto-sim/release_helper.sh
cp -rf $1/tmp/* ${VERSION_TMP}
INSTALL_CUR_VERSION "senseauto-sim"

cp -rf $1/opt/senseauto/tmp/senseauto-sim/* ${INSTALL_DIR}
cp -rf $1/tmp/senseauto-sim/release.conf.json ${INSTALL_DIR}

echo "${ACTIVE_DIR}/lib/" > /etc/ld.so.conf.d/sim_hil.conf
ldconfig
