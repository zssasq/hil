#!/bin/bash


sshpass -p nvidia scp -o StrictHostKeyChecking=False /opt/senseauto_active/senseauto-maplesslm/dag/rscl_maplesslm_nop_sdmap.dag nvidia@172.16.30.42:/tmp

sshpass -p nvidia scp -o StrictHostKeyChecking=False -r /opt/senseauto_active/senseauto-maplesslm/components/swcfl_maplesslm/resource/config nvidia@172.16.30.42:/tmp/

sshpass -p nvidia ssh nvidia@172.16.30.42 -o StrictHostKeyChecking=False "sudo mv /opt/senseauto_active/senseauto-maplesslm/dag/rscl_maplesslm_nop_sdmap.dag /opt/senseauto_active/senseauto-maplesslm/dag/rscl_maplesslm_nop_sdmap.dag.bak; sudo mv /tmp/rscl_maplesslm_nop_sdmap.dag /opt/senseauto_active/senseauto-maplesslm/dag/rscl_maplesslm_nop_sdmap.dag; sudo mv /opt/senseauto_active/senseauto-maplesslm/components/swcfl_maplesslm/resource/config /opt/senseauto_active/senseauto-maplesslm/components/swcfl_maplesslm/resource/config_bak; sudo mv /tmp/config /opt/senseauto_active/senseauto-maplesslm/components/swcfl_maplesslm/resource/"
