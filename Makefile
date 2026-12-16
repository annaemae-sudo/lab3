GO ?= go
GOFMT ?= gofmt
PYTHON ?= python3
MIN_COVERAGE := 85
.DEFAULT_GOAL := all
.PHONY: all test test-cpp test-go test-cpp-local coverage coverage-cpp coverage-cpp-local coverage-go benchmark benchmark-cpp benchmark-go lint lint-cpp lint-cpp-local lint-go fmt-go demo-cpp demo-go build-cpp sanitize-cpp clean

# Основные цели, как в примере лабораторной:
all: test

test: test-cpp test-go
test-cpp:
	$(MAKE) -C CPP GTEST=1 test
test-go:
	mkdir -p reports/go
	cd GO && $(GO) test ./... -count=1 -v

coverage: coverage-cpp coverage-go
coverage-cpp:
	$(MAKE) -C CPP GTEST=1 coverage-gcovr
coverage-go:
	mkdir -p reports/go
	cd GO && $(GO) test ./tests -count=1 -coverpkg=./structures,./storage -coverprofile=../reports/go/coverage.out
	cd GO && $(GO) tool cover -html=../reports/go/coverage.out -o ../reports/go/index.html
	cd GO && $(GO) tool cover -func=../reports/go/coverage.out > ../reports/go/summary.txt
	cat reports/go/summary.txt
	$(PYTHON) scripts/check_go_coverage.py reports/go/coverage.out $(MIN_COVERAGE)

benchmark: benchmark-cpp benchmark-go
benchmark-cpp:
	$(MAKE) -C CPP benchmark
benchmark-go:
	mkdir -p reports/go
	cd GO && $(GO) test ./tests -run '^$$' -bench . -benchmem

lint: lint-cpp lint-go
lint-cpp:
	$(MAKE) -C CPP lint
	$(MAKE) -C CPP lint-cppcheck
lint-go:
	mkdir -p reports/go
	cd GO && $(GO) vet ./... > ../reports/go/lint.txt 2>&1
	@cd GO && unformatted="$$( $(GOFMT) -l . )" && if test -n "$$unformatted"; then printf '%s\n' "$$unformatted"; exit 1; fi
	echo "go vet and gofmt: clean" >> reports/go/lint.txt
	cat reports/go/lint.txt
fmt-go:
	cd GO && $(GO) fmt ./...

# Дополнительный локальный режим, если GoogleTest/gcovr/Cppcheck ещё не установлены.
test-cpp-local:
	$(MAKE) -C CPP GTEST=0 test
coverage-cpp-local:
	$(MAKE) -C CPP GTEST=0 coverage
lint-cpp-local:
	$(MAKE) -C CPP lint
sanitize-cpp:
	$(MAKE) -C CPP GTEST=0 sanitize

build-cpp:
	$(MAKE) -C CPP all
demo-cpp: build-cpp
	cd CPP && ./build/lr3 < examples/demo.txt
demo-go:
	cd GO && $(GO) run ./cmd/demo

clean:
	$(MAKE) -C CPP clean
