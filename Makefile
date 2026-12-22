# pqphone-bench — build + run on-device benchmarks
SHELL := /bin/bash
CC ?= gcc
CFLAGS ?= -O2
DEPS := deps
DIL := $(DEPS)/dilithium
ED := $(DEPS)/ed25519
DIL_SRC := sign.c ntt.c poly.c polyvec.c reduce.c rounding.c packing.c fips202.c symmetric-shake.c randombytes.c
ED_SRC := src/add_scalar.c src/fe.c src/ge.c src/key_exchange.c src/keypair.c src/sc.c src/seed.c src/sha512.c src/sign.c src/verify.c

.PHONY: fetch build run-mldsa run-ed25519 run-sustain governor clean

fetch:
	mkdir -p $(DEPS)
	test -d $(DIL) || git clone --depth 1 https://github.com/pq-crystals/dilithium $(DIL)
	test -d $(ED) || git clone --depth 1 https://github.com/orlp/ed25519 $(ED)

build: fetch
	cp bench_dilithium.c bench_sustain.c $(DIL)/ref/
	cd $(DIL)/ref && $(CC) $(CFLAGS) -DDILITHIUM_MODE=2 -I. bench_dilithium.c $(DIL_SRC) -o bench_mldsa44
	cd $(DIL)/ref && $(CC) $(CFLAGS) -DDILITHIUM_MODE=2 -I. bench_sustain.c $(DIL_SRC) -o bench_sustain
	cp bench_ed25519.c $(ED)/
	cd $(ED) && $(CC) $(CFLAGS) -Isrc bench_ed25519.c $(ED_SRC) -o bench_ed25519

run-mldsa: build
	$(DIL)/ref/bench_mldsa44 6 2000 5000 300

run-ed25519: build
	$(ED)/bench_ed25519 6 20000

run-sustain: build
	$(DIL)/ref/bench_sustain 6 60 /sys/class/thermal/thermal_zone18/temp | tee results/sustain_big.txt

governor:
	for c in /sys/devices/system/cpu/cpu[0-9]; do echo performance > $$c/cpufreq/scaling_governor 2>/dev/null || true; done

clean:
	rm -rf $(DEPS)
