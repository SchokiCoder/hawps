# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2024 - 2026  Andy Frank Schoknecht

# dest dir, uncomment below to install system wide instead
BIN_DESTDIR:="$(HOME)/.local/bin"
#BIN_DESTDIR:="/usr/local/bin"



# @user: no touchy beyond this point

APP_VERSION !=git describe --abbrev=0 --tags

GIT_HEAD !=git rev-parse --short HEAD

PKG_CONFIG_SDL !=pkg-config --cflags --libs sdl3 sdl3-ttf

APP_NAME         :=hawps
APP_NAME_FORMAL  :=Half Assed Wannabe Physics Simulator
APP_LICENSE      :=MPL-2.0
APP_LICENSE_URL  :=https://mozilla.org/MPL/2.0
APP_REPOSITORY   :=https://github.com/SchokiCoder/hawps

CC              :=cc
C_FLAGS         :=-std=c99 -pedantic -Wall -Wextra -Wvla -Wno-unused-variable -Wimplicit-fallthrough -Wstrict-prototypes
C_FLAGS_DEBUG   :=$(C_FLAGS) -fsanitize=address,undefined -g
C_FLAGS_PROFILE :=$(C_FLAGS) -g -O3 -pg
C_FLAGS_RELEASE :=$(C_FLAGS) -O3
C_DEFINES       :=-D _DEFAULT_SOURCE -D APP_NAME='"$(APP_NAME)"' -D APP_NAME_FORMAL='"$(APP_NAME_FORMAL)"' -D APP_LICENSE='"$(APP_LICENSE)"' -D APP_LICENSE_URL='"$(APP_LICENSE_URL)"' -D APP_REPOSITORY='"$(APP_REPOSITORY)"' -D APP_VERSION='"$(APP_VERSION)"'

CLIENT_DESKTOP_CFLAGS       :=-I lib_core -I lib_extra
CLIENT_DESKTOP_FILE_DEPS    :=Makefile client_desktop/* client_desktop/int_to_string.h lib_core/* lib_extra/*
CLIENT_DESKTOP_SRC_FILES    :=client_desktop/main.c

DEFAULT_CLIENT :=sdl

GO_DEFINES :=-ldflags "-X 'main.AppName=$(APP_NAME)' -X 'main.AppNameFormal=$(APP_NAME_FORMAL)' -X 'main.AppLicense=$(APP_LICENSE)' -X 'main.AppLicenseUrl=$(APP_LICENSE_URL)' -X 'main.AppRepository=$(APP_REPOSITORY)' -X 'main.AppVersion=$(APP_VERSION)'"

SERVER_FILE_DEPS :=Makefile server/* lib_core/* lib_extra/*

.PHONY: \
	all build clean generate \
	install install_base install_sdl install_server install_terminal \
	prerun preprofile profile remove run test vet

all: \
	bin/sdl bin/sdl_release \
	bin/server bin/server_release \
	bin/terminal bin/terminal_release

build: all

clean:
	rm -f bin/*
	rm -f *.out

generate: client_desktop/int_to_string.h

install: install_$(DEFAULT_CLIENT) install_server

install_base: $(BIN_DESTDIR)

install_sdl: bin/sdl_release install_base
	cp $< $(BIN_DESTDIR)/$(APP_NAME)

install_server: bin/server_release install_base
	cp $< $(BIN_DESTDIR)/$(APP_NAME)_ds

install_terminal: bin/terminal_release install_base
	cp $< $(BIN_DESTDIR)/$(APP_NAME)

preprofile:
	rm -f profiling/*$(GIT_HEAD)*

profile: preprofile profiling/$(DEFAULT_CLIENT)_$(GIT_HEAD)
	./profiling/$(DEFAULT_CLIENT)_$(GIT_HEAD)
	mv gmon.out profiling/gmon_$(GIT_HEAD).out
	gprof profiling/$(DEFAULT_CLIENT)_$(GIT_HEAD) \
		profiling/gmon_$(GIT_HEAD).out > \
		profiling/$(DEFAULT_CLIENT)_$(GIT_HEAD).txt

remove:
	rm -f $(BIN_DESTDIR)/$(APP_NAME)
	rm -f $(BIN_DESTDIR)/$(APP_NAME)_ds

run: test bin/$(DEFAULT_CLIENT)
	cd bin && LSAN_OPTIONS=suppressions=../lsan.supp ./$(DEFAULT_CLIENT)

test: bin/lib_core_tests bin/lib_extra_tests
	./bin/lib_core_tests "temp.wld"
	rm -f "temp.wld"
	./bin/lib_extra_tests

vet:
	go vet ./client_ebiten

bin/ebiten: client_ebiten/*.go client_ebiten/ui/*.go core/*.go extra/*.go core/mat/mat_string.go extra/tool_string.go
	go build $(GO_DEFINES) -o $@ ./client_ebiten

bin/sdl: $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_DEBUG) $(C_DEFINES) -D BACKEND_SDL -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES) \
		$(PKG_CONFIG_SDL)

bin/sdl_release: $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_RELEASE) $(C_DEFINES) -D BACKEND_SDL -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES) \
		$(PKG_CONFIG_SDL)

bin/server: $(SERVER_FILE_DEPS)
	$(CC) $(C_FLAGS_DEBUG) $(C_DEFINES) -o $@ \
		-I lib_core -I lib_extra \
		server/main.c

bin/server_release: $(SERVER_FILE_DEPS)
	$(CC) $(C_FLAGS_RELEASE) $(C_DEFINES) -o $@ \
		-I lib_core -I lib_extra \
		server/main.c

bin/terminal: $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_DEBUG) $(C_DEFINES) -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES)

bin/terminal_release: $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_RELEASE) $(C_DEFINES) -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES)

bin/tk: client_tk/* lib_core/* lib_extra/*
	$(CC) $(C_FLAGS_DEBUG) -o $@ \
		$$(pkg-config --cflags tcl tk) \
		client_tk/*.c \
		$$(pkg-config --libs tcl tk)

bin/gen_int_to_string_table: client_desktop/gen/gen_int_to_string_table.c
	$(CC) $(C_FLAGS_RELEASE) $(C_DEFINES) -o $@ \
		$<

bin/lib_core_tests: lib_core/tests.c lib_core/*
	$(CC) $(C_FLAGS_DEBUG) $(C_DEFINES) -o $@ -I lib_core -lm \
		$<

bin/lib_extra_tests: lib_extra/tests.c lib_core/* lib_extra/*
	$(CC) $(C_FLAGS_DEBUG) $(C_DEFINES) -o $@ -I lib_core -I lib_extra \
		$<

$(BIN_DESTDIR):
	mkdir -p $@

client_desktop/int_to_string.h: bin/gen_int_to_string_table
	./$< $@

profiling/sdl_$(GIT_HEAD): $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_PROFILE) $(C_DEFINES) -D BACKEND_SDL -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES)

profiling/terminal_$(GIT_HEAD): $(CLIENT_DESKTOP_FILE_DEPS)
	$(CC) $(C_FLAGS_PROFILE) $(C_DEFINES) -o $@ \
		$(CLIENT_DESKTOP_CFLAGS) \
		$(CLIENT_DESKTOP_SRC_FILES)
