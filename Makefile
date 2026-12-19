PREFIX ?= /usr/local
DESTDIR ?=
VERSION ?= 1.0.0
DEB_BUILD_DIR := build/debroot
DEB := dist/nicemcu-diag_$(VERSION)_all.deb
.PHONY: all build test lint install package-deb panel clean

all: build

build: nicemcu-diag/nicemcu-diag
	mkdir -p build dist

test:
	sh tests/test_cli.sh

lint:
	sh -n nicemcu-diag/nicemcu-diag scripts/install_and_verify.sh tests/test_cli.sh

install:
	install -D -m 0755 nicemcu-diag/nicemcu-diag $(DESTDIR)$(PREFIX)/bin/nicemcu-diag

package-deb: build
	command -v dpkg-deb >/dev/null || (echo 'dpkg-deb is required' >&2; exit 3)
	rm -rf $(DEB_BUILD_DIR) dist
	mkdir -p $(DEB_BUILD_DIR)/DEBIAN $(DEB_BUILD_DIR)/usr/bin $(DEB_BUILD_DIR)/usr/share/doc/nicemcu-diag
	cp packaging/debian/control $(DEB_BUILD_DIR)/DEBIAN/control
	cp nicemcu-diag/nicemcu-diag $(DEB_BUILD_DIR)/usr/bin/nicemcu-diag
	cp README.md $(DEB_BUILD_DIR)/usr/share/doc/nicemcu-diag/README.md
	chmod 0755 $(DEB_BUILD_DIR)/usr/bin/nicemcu-diag
	mkdir -p dist
	dpkg-deb --build $(DEB_BUILD_DIR) $(DEB)

panel:
	python3 tools/nicemcu_diag_panel.py

clean:
	rm -rf build dist
