#!/bin/sh
set -eu
cd "$(dirname "$0")"
S=${SDK_LIBRARIES:-"$PWD/SDK/Libraries"}
CFLAGS="--target=arm-none-eabi -mcpu=cortex-m0plus -mthumb -Os -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -DPY32F002Bx5 -I. -Icompat -I$S/PY32F002B_HAL_Driver/Inc -I$S/CMSIS/Core/Include -I$S/CMSIS/Device/PY32F0xx/Include"
for pol in 0 1; do
  case $pol in 0) suffix=HAL;; 1) suffix=USB_HIGH;; esac
  d=build/$suffix; mkdir -p "$d"; rm -f "$d"/*.o
  for f in main.c author_adc.c runtime.c ws2812.S divmod.S "$S/CMSIS/Device/PY32F0xx/Source/system_py32f002b.c" "$S/PY32F002B_HAL_Driver/Src/py32f002b_hal_adc.c" "$S/PY32F002B_HAL_Driver/Src/py32f002b_hal.c"; do
    clang $CFLAGS -DUSB_ACTIVE_HIGH=$pol -c "$f" -o "$d/$(basename "$f").o"
  done
  n=Lost_Mary_BM16000_R14_$suffix
  ld.lld -T link.ld --gc-sections -Map="$n.map" "$d"/*.o -o "$n.elf"
  llvm-objcopy -O ihex "$n.elf" "$n.hex"
done
