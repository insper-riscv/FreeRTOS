# Compila o FreeRTOS, o pthread e os programas de várias tarefas e roda cada um
# no Spike, com as bibliotecas geradas pelo libs-build para o -march pedido.
# Roda na imagem ci-elf, da raiz do repositório. Veja docs/pt-br/spike.md.

comma := ,
MARCH ?= rv32imc_zicsr_zifencei_zilsd_zclsd
MABI ?= ilp32
# high: memória a partir de 0x80000000. low: tudo abaixo de 64 MiB, o que cabe
# num endereço de 26 bits.
LAYOUT ?= high
RUSTFLAGS_TARGET ?= -Ctarget-feature=+m$(if $(findstring imc,$(MARCH)),$(comma)+c)$(if $(findstring zilsd,$(MARCH)),$(comma)+zilsd)$(if $(findstring zclsd,$(MARCH)),$(comma)+zclsd)
# O toolchain que a imagem já tem, sem baixar o canal do rust-toolchain.toml.
RUSTUP_TOOLCHAIN ?= $(shell rustup default | cut -d" " -f1)
export RUSTUP_TOOLCHAIN

ifeq ($(LAYOUT),low)
INSTR_BASE := 0x00100000
DATA_BASE := 0x00800000
else ifeq ($(LAYOUT),high)
INSTR_BASE := 0x80000000
DATA_BASE := 0x80400000
else
$(error LAYOUT must be high or low)
endif
MEMORY_SIZE := 0x400000
# O CLINT do Spike tem endereço fixo.
CLINT_BASE := 0x02000000

BUILD := build/$(MARCH)-$(MABI)
OUT := $(BUILD)/$(LAYOUT)
LIBS := $(BUILD)/libs
KERNEL := extern/FreeRTOS-Kernel
PORT := $(KERNEL)/portable/GCC/RISC-V
CHIP := $(PORT)/chip_specific_extensions/RV32I_CLINT_no_extensions
PTHREAD := port/pthread
ATOMICS := build/generated/freertos_atomics.c

CC := riscv32-unknown-elf-gcc
CXX := riscv32-unknown-elf-g++

# O relógio do FreeRTOS é baixo para haver preempção frequente. No Spike o
# mtime avança a cada trecho de instruções, e com tick curto demais a
# interrupção do temporizador não deixa a tarefa andar. As referências fracas a
# pthread_* não puxam nada numa ligação estática.
FLAGS := -march=$(MARCH) -mabi=$(MABI) -g -O2 -Wall -Wextra -Werror \
	-isystem $(LIBS)/include -isystem $(PTHREAD)/include \
	-isystem port/rv32 -isystem $(KERNEL)/include -isystem $(PORT) \
	-isystem $(CHIP) -include spike/assert.h \
	-DconfigPLATFORM_CLINT_BASE=$(CLINT_BASE)UL \
	-DconfigCPU_CLOCK_HZ=1000000UL -DconfigUSE_RECURSIVE_MUTEXES=1 \
	'-DconfigTOTAL_HEAP_SIZE=(256*1024)' -D_GLIBCXX_GTHREAD_USE_WEAK=0
CFLAGS := $(FLAGS) -std=gnu23 --specs=picolibc.specs
CXXFLAGS := $(FLAGS) -std=gnu++23 --specs=picolibcpp.specs
SCRIPT = $(LIBS)/picolibc.ld
LDFLAGS = --crt0=hosted -B$(LIBS)/ -L$(LIBS) -T$(SCRIPT) \
	-Wl,--defsym=__flash=$(INSTR_BASE) -Wl,--defsym=__flash_size=$(MEMORY_SIZE) \
	-Wl,--defsym=__ram=$(DATA_BASE) -Wl,--defsym=__ram_size=$(MEMORY_SIZE) \
	-Wl,--defsym=__stack_size=16K

KERNEL_SOURCES := $(addprefix $(KERNEL)/,tasks.c queue.c list.c timers.c \
	portable/MemMang/heap_4.c portable/GCC/RISC-V/port.c)
COMMON_OBJECTS := $(patsubst %.c,$(OUT)/obj/%.o,$(notdir $(KERNEL_SOURCES))) \
	$(addprefix $(OUT)/obj/,portASM.o htif.o locks.o atomics.o)
PTHREAD_OBJECTS := $(addprefix $(OUT)/obj/,pthread.o sync.o clock.o)
CXX_OBJECTS := $(OUT)/obj/cxx_unwind.o

# Programas com main de POSIX, que roda como a primeira thread.
THREAD_PROGRAMS := pthread c11-threads cxx-threads rust-threads
PROGRAMS := two-tasks libc-threads $(THREAD_PROGRAMS)
ELFS := $(PROGRAMS:%=$(OUT)/%.elf)

.PHONY: test build clean $(PROGRAMS:%=run-%)

test: $(PROGRAMS:%=run-%)

build: $(ELFS)

$(PROGRAMS:%=run-%): run-%: $(OUT)/%.elf
	timeout 300 spike --isa=$(MARCH) \
		-m$(INSTR_BASE):$(MEMORY_SIZE),$(DATA_BASE):$(MEMORY_SIZE) $<

# A libc e a libstdc++ com o modelo de threads posix.
$(LIBS)/stamp.json: $(wildcard $(PTHREAD)/include/*.h)
	rm -rf $(LIBS)
	LIBS_PTHREAD_INCLUDE=$(CURDIR)/$(PTHREAD)/include libs-build \
		--march $(MARCH) --mabi $(MABI) --width 32 --out $(CURDIR)/$(LIBS) --threads posix

$(ATOMICS): spike/platform.yaml
	riscv-tools --root . generate-memory-map --platform $<

vpath %.c $(KERNEL) $(KERNEL)/portable/MemMang $(PORT) $(PTHREAD) port/libs spike

$(OUT)/obj:
	mkdir -p $@

$(OUT)/obj/%.o: %.c $(LIBS)/stamp.json | $(OUT)/obj
	$(CC) $(CFLAGS) -MMD -c $< -o $@

# Código de terceiros, sem os avisos como erro.
$(patsubst %.c,$(OUT)/obj/%.o,$(notdir $(KERNEL_SOURCES))): CFLAGS += -Wno-error

# Uma exceção de C++ atravessa o pthread_once.
$(OUT)/obj/pthread.o: CFLAGS += -fexceptions

$(OUT)/obj/portASM.o: $(PORT)/portASM.S $(LIBS)/stamp.json | $(OUT)/obj
	$(CC) $(CFLAGS) -c $< -o $@

# O arquivo gerado declara as funções embutidas com uint32_t, e o GCC avisa.
$(OUT)/obj/atomics.o: CFLAGS += -Wno-error
$(OUT)/obj/atomics.o: $(ATOMICS) $(LIBS)/stamp.json | $(OUT)/obj
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT)/obj/cxx_unwind.o: port/libs/cxx_unwind.cpp $(LIBS)/stamp.json | $(OUT)/obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

# A libc tem de ser a gerada agora, nunca uma pré-compilada da imagem.
define link
	$(1) $(2) $(LDFLAGS) -Wl,-Map=$(@:.elf=.map) $(filter %.o %.c %.cpp %.a,$^) -o $@
	grep -qF $(LIBS)/libc.a $(@:.elf=.map)
endef

$(OUT)/two-tasks.elf: tests/two-tasks/src.c $(COMMON_OBJECTS)
	$(call link,$(CC),$(CFLAGS))

$(OUT)/libc-threads.elf: spike/libc-threads/src.c $(COMMON_OBJECTS)
	$(call link,$(CC),$(CFLAGS))

$(OUT)/pthread.elf: spike/pthread/src.c $(COMMON_OBJECTS) $(PTHREAD_OBJECTS) \
		$(OUT)/obj/main.o
	$(call link,$(CC),$(CFLAGS) -Wl$(comma)--wrap=main)

$(OUT)/c11-threads.elf: spike/c11-threads/src.c $(COMMON_OBJECTS) \
		$(PTHREAD_OBJECTS) $(OUT)/obj/threads.o $(OUT)/obj/main.o
	$(call link,$(CC),$(CFLAGS) -Wl$(comma)--wrap=main)

# O cxx_unwind.o vem antes dos objetos com construtores globais.
$(OUT)/cxx-threads.elf: SCRIPT = $(LIBS)/picolibcpp.ld
$(OUT)/cxx-threads.elf: $(CXX_OBJECTS) spike/cxx-threads/src.cpp \
		$(COMMON_OBJECTS) $(PTHREAD_OBJECTS) $(OUT)/obj/main.o
	$(call link,$(CXX),$(CXXFLAGS) -Wl$(comma)--wrap=main)

RUST_LIB := $(OUT)/cargo/riscv32i-unknown-none-elf/release/librust_threads.a

.PHONY: rust-lib
rust-lib:
	RUSTFLAGS="$(RUSTFLAGS_TARGET)" cargo build -p rust-threads \
		--release --locked --target riscv32i-unknown-none-elf \
		--target-dir $(OUT)/cargo

$(RUST_LIB): rust-lib

$(OUT)/rust-threads.elf: $(COMMON_OBJECTS) $(PTHREAD_OBJECTS) \
		$(OUT)/obj/main.o $(RUST_LIB)
	$(call link,$(CC),$(CFLAGS) -Wl$(comma)--wrap=main -Wl$(comma)-u$(comma)main)

comma := ,

clean:
	rm -rf build

-include $(wildcard $(OUT)/obj/*.d)
