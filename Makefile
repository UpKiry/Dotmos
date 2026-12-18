# Run from the checkout root. No target publishes, syncs, or changes the release.
PETUI ?= $(HOME)/.claw-pet/authoring/petui
export PETUI
PYTHON ?= python3
NODE ?= node
PKG := build/Dotmos.hachiapp
REPORT := build/reports
LEGACY_TAG ?= v1.0.2
.PHONY: help dirs doctor art-check art build verify test replay probe check migration screens compare

help:
	@echo 'make doctor | build | check | replay | migration | screens | compare | art'
	@echo 'Read AGENTS.md and docs/DEVELOPMENT.md before release.'

dirs:
	@mkdir -p build/frames build/screens $(REPORT) package/assets

doctor: dirs
	@"$(PETUI)" tool-info
	@"$(PETUI)" doctor
	@$(PYTHON) --version
	@$(NODE) --version
	@command -v unzip

art-check: dirs
	@$(PYTHON) tools/art.py build/art.h
	@cmp src/generated/art.h build/art.h || { echo 'Stale art or button mappings. Run make art and review the diff.'; exit 1; }

art:
	$(PYTHON) tools/art.py

build: art-check
	"$(PETUI)" build app.c package $(PKG)

verify: build
	"$(PETUI)" validate $(PKG)
	"$(PETUI)" verify-wasm $(PKG) --trace game.trace
	"$(PETUI)" profile-wasm $(PKG) --trace game.trace > $(REPORT)/budget.json
	"$(PETUI)" compatibility $(PKG) > $(REPORT)/compatibility.json
	"$(PETUI)" install-rehearsal $(PKG) > $(REPORT)/rehearsal.json

test: build
	$(NODE) tests/run.mjs $(PKG) > $(REPORT)/result.log
	$(NODE) tests/moon.mjs $(PKG) >> $(REPORT)/result.log
	@tail -1 $(REPORT)/result.log

# Works without Pet Manager. Tests only the tracked release.
replay: dirs
	$(NODE) tests/run.mjs Dotmos.hachiapp > $(REPORT)/release-replay.log
	@tail -1 $(REPORT)/release-replay.log

probe: dirs
	$(PYTHON) tests/profile.py > $(REPORT)/probe.log

check: doctor verify test probe
	@echo 'Offline checks passed. See build/reports/.'

migration: build
	git show "$(LEGACY_TAG):Dotmos.hachiapp" > build/legacy.hachiapp
	LEGACY=build/legacy.hachiapp $(NODE) tests/run.mjs $(PKG) > $(REPORT)/migration.log
	@tail -1 $(REPORT)/migration.log
	"$(PETUI)" install-rehearsal build/legacy.hachiapp --upgrade $(PKG) > $(REPORT)/upgrade.json

screens: test
	swift -module-cache-path build/swift-cache tools/render.swift home week hour detail astro settings unset invalid offline day dusk dawn night storm snow fog named aqi
	sips -z 48 64 build/screens/home.png --out build/screens/thumb.png

compare: build
	$(PYTHON) tools/compare.py Dotmos.hachiapp $(PKG)
