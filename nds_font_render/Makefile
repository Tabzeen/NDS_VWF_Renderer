# SPDX-License-Identifier: CC0-1.0

export WONDERFUL_TOOLCHAIN	?= /opt/wonderful
export BLOCKSDS			?= $(WONDERFUL_TOOLCHAIN)/thirdparty/blocksds/core

# Application info
# ================

NAME		:= nds_font_render

GAME_TITLE	:= NDS VWF Renderer
GAME_SUBTITLE	:= Built with BlocksDS
GAME_AUTHOR	:=

# Set to 1 to generate compile_commands.json
COMPDB		:= 1

# Source code and asset paths
# ===========================

SOURCEDIRS	:= source
INCLUDEDIRS	:= include
BINDIRS		:= data
GFXDIRS		:= gfx
AUDIODIRS	:=
NITROFSDIR	:=

# Compiler flags
# ==============

CXXFLAGS	+= -std=gnu++17

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
