# Compila con xsdk (sin el XDK de Microsoft) dentro de WSL Debian. Antes: sh xsdk/setup_wsl.sh
#   make -C xsdk prueba      -> xsdk/build/blue360_xsdk_prueba.xex
XSDK      ?= $(HOME)/xsdk
TOOLCHAIN ?= $(HOME)/xsdk-gcc/bin/powerpc-xsdk-elf-
CC        := $(TOOLCHAIN)gcc
OBJDUMP   := $(TOOLCHAIN)objdump
SIZE      := $(TOOLCHAIN)size
PYTHON    ?= python3
BUILD     := build

# Las mismas opciones que xsdk usa para sus plugins (xsdk/Makefile, PLUGIN_CFLAGS)
PLUGIN_CFLAGS := -mcpu=cell -fno-pic -std=gnu17 -O2 -g -Wall -Wextra -Werror -I$(XSDK)/include \
	-msoft-float -mno-altivec -fno-tree-loop-distribute-patterns

# Hueco libre en el kernel 17559 entre hud.xex y ximecore.xex: 0x91429000-0x91680000 (xsdk docs/GUIDE.md).
# xsdk usa 0x91580000+ para su modulo exFAT; la prueba va abajo del todo.
PRUEBA_BASE := 0x91430000
PRUEBA_END  := 0x91580000

prueba: $(BUILD)/blue360_xsdk_prueba.xex

$(BUILD)/prueba_plugin.o: prueba_plugin/prueba_plugin.c
	@mkdir -p $(@D)
	$(CC) $(PLUGIN_CFLAGS) -c $< -o $@

$(BUILD)/blue360_xsdk_prueba.elf: $(BUILD)/prueba_plugin.o $(XSDK)/build/libxsdk_plugin.a
	$(CC) -static -nostdlib -T $(XSDK)/src/xsdk_plugin.ld -Wl,--defsym=xsdk_plugin_base=$(PRUEBA_BASE) \
		-Wl,-Map,$(BUILD)/blue360_xsdk_prueba.map -o $@ $^ -lc -lgcc
	$(OBJDUMP) -d $@ | $(PYTHON) $(XSDK)/tools/check_plugin.py
	@end=$$($(SIZE) -A -d $@ | awk '$$1 ~ /^\./ && NF == 3 && $$2 + $$3 > end { end = $$2 + $$3 } END { print end }'); \
	if [ "$$end" -ge $$(($(PRUEBA_END))) ]; then printf 'la imagen llega a 0x%X, pasa de %s\n' "$$end" $(PRUEBA_END) >&2; \
		rm -f $@; exit 1; fi; printf 'imagen %s a 0x%X\n' $(PRUEBA_BASE) "$$end"

$(BUILD)/blue360_xsdk_prueba.xex: $(BUILD)/blue360_xsdk_prueba.elf
	$(PYTHON) $(XSDK)/tools/elf2xex.py --dll $(PRUEBA_BASE) $< $@
	@ls -l $@

# ---------------------------------------------------------------------------------------------------------------
# Plugin COMPLETO de Blue360 (bt360.xex) con xsdk: los mismos fuentes que build.bat, mas xsdk/port/.
#   make -C xsdk blue360      -> xsdk/build/bt360.xex
ROOT := ..
BLUE360_BASE := $(PRUEBA_BASE)
BLUE360_END  := $(PRUEBA_END)

BT_SRC  := $(ROOT)/third_party/btstack/src
SBC_SRC := $(ROOT)/third_party/btstack/3rd-party/bluedroid/encoder/srce
# Lista de build.bat (BTstack + SBC), sin tocar: $(ROOT)/build.bat es la referencia
BT_SOURCES := $(shell grep -oE '(%BT_SRC%|%SBC_SRC%)\\[A-Za-z0-9_\\-]+\.c' $(ROOT)/build.bat | \
	sed -e 's#%BT_SRC%#$(BT_SRC)#' -e 's#%SBC_SRC%#$(SBC_SRC)#' -e 's#\\#/#g')
B360_SOURCES := $(wildcard $(ROOT)/src/*.c)
FP_SOURCES   := $(ROOT)/src/bt360_audio.c $(ROOT)/src/bt360_guide.c $(ROOT)/third_party/minimp3/minimp3_impl.c
PORT_SOURCES := port/xapi_compat.c port/plugin_entry.c

INCLUDES := -Iport/include -I$(ROOT)/src -I$(ROOT)/src/compat -I$(BT_SRC) -I$(BT_SRC)/classic -I$(BT_SRC)/ble \
	-I$(BT_SRC)/ble/gatt-service -I$(ROOT)/third_party/btstack/3rd-party/bluedroid/encoder/include \
	-I$(ROOT)/third_party/minimp3
# -fshort-wchar: L"..." en UTF-16 como el XDK. Sin -Werror: el codigo original se compilaba con MSVC.
B360_COMMON := -mcpu=cell -fno-pic -std=gnu99 -O2 -g -fshort-wchar -mno-altivec -fno-tree-loop-distribute-patterns \
	-fno-strict-aliasing -D_XBOX -DNDEBUG -DBLUE360_XSDK -include port/include/ppcintrinsics.h $(INCLUDES)
B360_SOFT := $(B360_COMMON) -msoft-float
B360_HARD := $(B360_COMMON) -mhard-float

SOFT_SOURCES := $(filter-out $(FP_SOURCES),$(B360_SOURCES) $(BT_SOURCES)) $(PORT_SOURCES)
obj = $(BUILD)/b360/$(subst /,_,$(subst $(ROOT)/,,$(1))).o
SOFT_OBJECTS := $(foreach f,$(SOFT_SOURCES),$(call obj,$(f)))
HARD_OBJECTS := $(foreach f,$(FP_SOURCES),$(call obj,$(f)))

# Imports que faltan en xsdk: stubs generados con su propio generador
IMPORT_TABLE   := port/imports_blue360.txt
IMPORT_NAMES   := $(shell $(PYTHON) $(XSDK)/tools/gen_imports.py --list $(IMPORT_TABLE) 2>/dev/null)
IMPORT_OBJECTS := $(IMPORT_NAMES:%=$(BUILD)/b360imp/%.o)

define soft_rule
$(call obj,$(1)): $(1)
	@mkdir -p $$(@D)
	$$(CC) $$(B360_SOFT) -c $$< -o $$@
endef
define hard_rule
$(call obj,$(1)): $(1)
	@mkdir -p $$(@D)
	$$(CC) $$(B360_HARD) -c $$< -o $$@
endef
$(foreach f,$(SOFT_SOURCES),$(eval $(call soft_rule,$(f))))
$(foreach f,$(FP_SOURCES),$(eval $(call hard_rule,$(f))))

$(BUILD)/b360imp/.stamp: $(IMPORT_TABLE)
	@mkdir -p $(@D)
	$(PYTHON) $(XSDK)/tools/gen_imports.py $< $(@D)
	@touch $@
$(BUILD)/b360imp/%.o: $(BUILD)/b360imp/.stamp
	$(CC) -mcpu=cell -Wa,-mregnames -c $(BUILD)/b360imp/$*.S -o $@

# Funciones a las que se permite coma flotante: las definidas en los objetos de FP_SOURCES
$(BUILD)/fp_functions.txt: $(HARD_OBJECTS)
	$(TOOLCHAIN)nm --defined-only $^ | awk 'NF == 3 { print $$3 }' | sort -u > $@

$(BUILD)/bt360.elf: $(SOFT_OBJECTS) $(HARD_OBJECTS) $(IMPORT_OBJECTS) $(XSDK)/build/libxsdk_plugin.a $(BUILD)/fp_functions.txt
	$(CC) -static -nostdlib -T $(XSDK)/src/xsdk_plugin.ld -Wl,--defsym=xsdk_plugin_base=$(BLUE360_BASE) \
		-Wl,--no-warn-mismatch -Wl,-Map,$(BUILD)/bt360.map -o $@ \
		$(SOFT_OBJECTS) $(HARD_OBJECTS) $(IMPORT_OBJECTS) $(XSDK)/build/libxsdk_plugin.a -lc -lgcc
	$(OBJDUMP) -d $@ | $(PYTHON) port/check_float.py $(BUILD)/fp_functions.txt
	@end=$$($(SIZE) -A -d $@ | awk '$$1 ~ /^\./ && NF == 3 && $$2 + $$3 > end { end = $$2 + $$3 } END { print end }'); \
	if [ "$$end" -ge $$(($(BLUE360_END))) ]; then printf 'bt360.elf llega a 0x%X, pasa de %s\n' "$$end" $(BLUE360_END) >&2; \
		rm -f $@; exit 1; fi; printf 'bt360.elf: imagen %s a 0x%X (limite %s)\n' $(BLUE360_BASE) "$$end" $(BLUE360_END)

$(BUILD)/bt360.xex: $(BUILD)/bt360.elf
	$(PYTHON) $(XSDK)/tools/elf2xex.py --dll $(BLUE360_BASE) $< $@
	@ls -l $@

blue360: $(BUILD)/bt360.xex

# Solo compilar (sin enlazar): sirve para probar el port con cualquier GCC PowerPC big-endian
objetos: $(SOFT_OBJECTS) $(HARD_OBJECTS) $(IMPORT_OBJECTS) $(BUILD)/fp_functions.txt
	@echo "objetos: $(words $(SOFT_OBJECTS)) sin coma flotante, $(words $(HARD_OBJECTS)) con coma flotante, $(words $(IMPORT_OBJECTS)) imports"

clean:
	rm -rf $(BUILD)

.PHONY: prueba blue360 objetos clean

print-%:
	@echo '$*=$($*)'
