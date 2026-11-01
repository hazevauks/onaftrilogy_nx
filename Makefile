#---------------------------------------------------------------------------------
# ONAF Trilogy -- Nintendo Switch wrapper (32-bit / AArch32, GameMaker runner)
#
# Ships NO game code and NO game assets: each game's own APK (the player's
# copy, any name) is read at run time, and its libraries are unpacked from it
# on the first launch.
#
# The build is the android32 runtime's (runtime/runtime.mk: devkitARM +
# libnx32 + mesa32 from portlibs32/); ./build.sh runs it in the toolchain
# container. Output: onaftrilogy_nx.nsp, which the launcher NRO carries
# (launcher/).
#---------------------------------------------------------------------------------
TARGET               := onaftrilogy_nx
PORT_NPDM_PROGRAM_ID := 0x01000000000010F5
PORT_NPDM_VERSION    := 0.1.0
include runtime/runtime.mk

# The picker's covers, built in by .incbin (source/onaf_art.S)
$(BUILD)/onaf_art.o: art/onaf1.rgba art/onaf2.rgba art/onaf3.rgba
