# SOES (Simple Open EtherCAT Slave) - fetch and add to build

include(FetchContent)
FetchContent_Declare(
    soes
    GIT_REPOSITORY https://github.com/OpenEtherCATsociety/SOES.git
    GIT_TAG        master
    GIT_SHALLOW    TRUE
)

FetchContent_Populate(soes)

set(SOES_SOURCE_DIR ${soes_SOURCE_DIR} CACHE INTERNAL "")
set(SOES_SRCS
    ${SOES_SOURCE_DIR}/soes/esc.c
    ${SOES_SOURCE_DIR}/soes/esc_coe.c
    ${SOES_SOURCE_DIR}/soes/esc_eep.c
    ${SOES_SOURCE_DIR}/soes/ecat_slv.c
)

# FoE/EoE excluded via USE_FOE=0, USE_EOE=0 in ecat_options.h
