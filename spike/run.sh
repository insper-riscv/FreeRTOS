#!/usr/bin/env bash
# Gera as bibliotecas de uma variante com o libs-build, compila os programas do
# FreeRTOS só com elas e roda no Spike. Roda na imagem ci-elf, da raiz do
# repositório.
#
#   spike/run.sh <march> <mabi> [fonte...]
#
#   fonte   programas C ou C++ (padrão: tests/two-tasks e os de spike/, menos o std-thread,
#           que pede THREADS=posix)
#
# Variáveis: LIBS_BUILD (padrão libs-build), LIBS_CACHE (pasta das bibliotecas
# geradas, padrão build/libs), OUT (padrão build/<march>), EXTRA_CFLAGS,
# THREADS (single ou posix, o modelo de threads da libstdc++) e SUPPORT (as
# partes de port/ a ligar; vazio mostra o que falha sem elas).
set -euo pipefail

march="${1:?usage: spike/run.sh <march> <mabi> [source...]}"
mabi="${2:?usage: spike/run.sh <march> <mabi> [source...]}"
shift 2
sources=("$@")
[[ "${#sources[@]}" -gt 0 ]] || sources=(tests/two-tasks/src.c
  spike/libc-threads/src.c spike/exceptions/src.cpp spike/shared-ptr/src.cpp)

prefix="${LIBS_PREFIX:-/opt/riscv-foundation/riscv32-elf}"
width="${march:2:2}"
libs="${LIBS_CACHE:-build/libs}/$march-$mabi"
[[ "${THREADS:-single}" = single ]] || libs="$libs-$THREADS"
out="${OUT:-build/$march}"
kernel=extern/FreeRTOS-Kernel
port=$kernel/portable/GCC/RISC-V
chip=RV32I_CLINT_no_extensions
[[ "$width" = 32 ]] || chip=RISCV_MTIME_CLINT_no_extensions
read -ra libs_build <<<"${LIBS_BUILD:-libs-build}"
read -ra extra <<<"${EXTRA_CFLAGS:-}"

# O relógio do FreeRTOS é baixo para haver preempção frequente. No Spike o
# mtime avança a cada trecho de instruções e também quando há trap, e com tick
# curto demais a interrupção do temporizador não deixa a tarefa andar.
# Depuração ligada: -g no núcleo, no porte e no programa, como nas bibliotecas.
flags=("-march=$march" "-mabi=$mabi" -g -O2 -isystem "$libs/include"
  -Iport/rv32 "-I$kernel/include" "-I$port"
  "-I$port/chip_specific_extensions/$chip"
  -DconfigMTIME_BASE_ADDRESS=0x0200BFF8UL
  -DconfigMTIMECMP_BASE_ADDRESS=0x02004000UL
  -DconfigCPU_CLOCK_HZ=1000000UL -DconfigUSE_RECURSIVE_MUTEXES=1
  "-DconfigTOTAL_HEAP_SIZE=(64*1024)"
  -include spike/assert.h "${extra[@]}")
[[ "$width" = 32 ]] || flags+=(-mcmodel=medany)
if [[ "${THREADS:-single}" = posix ]]; then
  # As referências fracas a pthread_* não puxam nada em uma ligação estática.
  flags+=(-isystem port/pthread/include -D_GLIBCXX_GTHREAD_USE_WEAK=0)
  export LIBS_PTHREAD_INCLUDE="$PWD/port/pthread/include"
fi

[[ -s "$libs/stamp.json" ]] \
  || "${libs_build[@]}" --march "$march" --mabi "$mabi" --width "$width" \
    --out "$libs" ${THREADS:+--threads "$THREADS"}

mkdir -p "$out/obj"
kernel_objects=()
for source in $kernel/{tasks,queue,list,timers}.c \
  $kernel/portable/MemMang/heap_4.c $port/port.c $port/portASM.S \
  spike/htif.c; do
  object="$out/obj/$(basename "${source%.*}").o"
  riscv32-unknown-elf-gcc "${flags[@]}" --specs=picolibc.specs -std=gnu23 \
    -c "$source" -o "$object"
  kernel_objects+=("$object")
done

# Objetos de port/libs, ligados direto (não em um .a) para valerem no lugar dos
# das bibliotecas. Com THREADS=posix a libstdc++ cuida das exceções e dos static
# locais, e entra o pthread sobre o FreeRTOS.
threads="${THREADS:-single}"
default_support="locks atomics unwind eh_globals guard"
[[ "$threads" = single ]] || default_support="locks atomics unwind pthread"
read -ra parts <<<"${SUPPORT-$default_support}"
c_support=()
cxx_support=()
for part in "${parts[@]}"; do
  case "$part" in
    locks | atomics)
      riscv32-unknown-elf-gcc "${flags[@]}" --specs=picolibc.specs \
        -std=gnu23 -c "port/libs/$part.c" -o "$out/obj/$part.o"
      c_support+=("$out/obj/$part.o")
      ;;
    pthread)
      riscv32-unknown-elf-gcc "${flags[@]}" --specs=picolibc.specs \
        -std=gnu23 -c port/pthread/pthread.c -o "$out/obj/pthread.o"
      c_support+=("$out/obj/pthread.o")
      ;;
    unwind | eh_globals | guard)
      riscv32-unknown-elf-g++ "${flags[@]}" --specs=picolibcpp.specs \
        -std=gnu++23 -c "port/libs/cxx_$part.cpp" -o "$out/obj/$part.o"
      cxx_support+=("$out/obj/$part.o")
      ;;
    *)
      echo "run.sh: unknown part $part" >&2
      exit 2
      ;;
  esac
done

status=0
for source in "${sources[@]}"; do
  name="$(basename "$(dirname "$source")")"
  link=(--specs=picolibc.specs --crt0=hosted)
  objects=("${c_support[@]}")
  cc=riscv32-unknown-elf-gcc std=-std=gnu23
  if [[ "$source" == *.cpp ]]; then
    objects+=("${cxx_support[@]}")
    cc=riscv32-unknown-elf-g++ std=-std=gnu++23
    link=(--specs=picolibcpp.specs --crt0=hosted
      "-T$prefix/riscv32-unknown-elf/lib/picolibcpp.ld")
  fi
  "$cc" "${flags[@]}" "$std" "${link[@]}" "-B$libs/" "-L$libs" \
    -Wl,--defsym=__flash=0x80000000 -Wl,--defsym=__flash_size=4M \
    -Wl,--defsym=__ram=0x80400000 -Wl,--defsym=__ram_size=4M \
    -Wl,--defsym=__stack_size=16K "-Wl,-Map=$out/$name.map" \
    "${objects[@]}" "$source" "${kernel_objects[@]}" -o "$out/$name.elf"
  # A libc tem de ser a gerada agora, nunca uma pré-compilada da imagem.
  grep -qF "$libs/libc.a" "$out/$name.map" || {
    echo "run.sh: $name did not use the generated libc" >&2
    exit 1
  }
  code=0
  timeout 120 spike "--isa=$march" -m0x80000000:0x800000 "$out/$name.elf" \
    || code=$?
  echo "$march/$mabi $name: exit $code"
  [[ "$code" = 0 ]] || status=1
done
exit "$status"
