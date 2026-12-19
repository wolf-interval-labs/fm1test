# make setup  fetch fm1-base (once)
# make test   build for this computer, press some keys, write sound and screenshots to out/
# make play   build the browser emulator and serve it at http://localhost:8000
# make clean  delete everything built

PYTHON ?= /usr/bin/python3
BASE_COMMIT = 3a1320992d02fc030cc195558d0dfad0368e1085   # the fm1-base version this was tested with

.PHONY: setup test play clean

setup:
	git submodule add https://github.com/charlesvestal/fm1-base base
	git -C base checkout -q $(BASE_COMMIT)
	git add base
	git submodule update --init --recursive

test: base/bsp/README.md
	$(PYTHON) base/tools/build.py app --host
	mkdir -p out
	app/build/host/saw_host app/tests/saw.txt out

play: base/bsp/README.md
	@command -v emcc >/dev/null || { echo "emcc not found: see 'Play it' in README.md"; exit 1; }
	$(PYTHON) base/tools/build.py app --web
	@echo "Open http://localhost:8000 (Ctrl+C here stops it)"
	$(PYTHON) -m http.server 8000 --bind 127.0.0.1 --directory app/build/emu

base/bsp/README.md:
	@test -f .gitmodules || { echo "Run 'make setup' first"; exit 1; }
	git submodule update --init --recursive

clean:
	rm -rf app/build out
