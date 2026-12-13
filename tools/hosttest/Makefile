# Pruebas en el PC sin XDK (gcc o clang). Desde la raiz: make -C tools/hosttest
ROOT    := ../..
CC      ?= cc
OUT     := $(ROOT)/build/hosttest
SAN     := -fsanitize=address,undefined -fno-sanitize-recover=all
CFLAGS  := -std=c89 -pedantic -Wall -Wextra -Wdeclaration-after-statement -Wno-overlength-strings -O1 -g
BEARSSL := $(wildcard $(ROOT)/third_party/bearssl/src/*/*.c)

all: manifest signature

$(OUT):
	mkdir -p $(OUT)

manifest: | $(OUT)
	$(CC) $(CFLAGS) $(SAN) -I$(ROOT)/manager test_update_manifest.c $(ROOT)/manager/update_manifest.c -o $(OUT)/test_update_manifest
	$(OUT)/test_update_manifest

# Firma con una clave de usar y tirar (nunca la de verdad) y la verifica con BearSSL como la consola
signature: | $(OUT)
	cd $(ROOT) && BLUE360_RELEASE_KEY=$(abspath $(OUT))/clave_prueba.pem python3 tools/hosttest/sign_selftest.py $(abspath $(OUT))
	$(CC) -O1 -w -I$(ROOT)/third_party/bearssl/inc -I$(ROOT)/third_party/bearssl/src -I$(OUT) \
	    test_signature.c $(BEARSSL) -o $(OUT)/test_signature
	$(OUT)/test_signature $(OUT)/update2.txt $(OUT)/update2.sig
	$(OUT)/test_signature $(OUT)/update.txt $(OUT)/update.sig

clean:
	rm -rf $(OUT)

.PHONY: all manifest signature clean
