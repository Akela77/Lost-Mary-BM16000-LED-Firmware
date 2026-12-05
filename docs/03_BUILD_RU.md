# Сборка и тестирование R14

Для записи готового HEX этот раздел не нужен. Р14 не использует Arduino IDE. Цель `PY32F002Bx5`, Cortex-M0+, Flash 24 КиБ, RAM 3 КиБ. Linker: `firmware/link.ld`.

## Linux / WSL (рекомендуемый воспроизводимый маршрут)

В Windows можно использовать [WSL](https://learn.microsoft.com/windows/wsl/install) с Ubuntu. В Linux/WSL установите LLVM, LLD и C-компилятор для тестов; например:

```sh
sudo apt update
sudo apt install clang lld llvm build-essential python3
clang --version
ld.lld --version
llvm-objcopy --version
```

В проверенной среде был Clang 17.0.0, LLD и llvm-objcopy. При иных версиях компилятора машинный код может отличаться. Работайте в пути без пробелов, поскольку оригинальный build.sh не экранирует все пути include. SDK уже находится внутри `firmware/SDK/Libraries`. При отсутствии — извлечь предоставленный `upstream/py32f0-template-main.zip` и указать `SDK_LIBRARIES` на его папку Libraries. Сборка использует реальные `py32f002b_hal_adc.c`, `py32f002b_hal.c`, `system_py32f002b.c`, CMSIS-заголовки; `author_adc.c` содержит адаптированный пример APP_AdcConfig. Не подменять драйвер самописным.

Из корня проекта:

```sh
python3 tools/verify.py
cp -a firmware firmware-build
cd firmware-build
sh build.sh
cc -O2 test.c -o /tmp/lm_test && /tmp/lm_test
cc -O2 test_battery.c -o /tmp/lm_battery && /tmp/lm_battery
sha256sum Lost_Mary_BM16000_R14_*.hex
cmp Lost_Mary_BM16000_R14_HAL.hex ../release/Lost_Mary_BM16000_R14_HAL.hex
cmp Lost_Mary_BM16000_R14_USB_HIGH.hex ../release/Lost_Mary_BM16000_R14_USB_HIGH.hex
```

Скрипт собирает обе полярности PB1, создаёт ELF, MAP, Intel HEX. Сборка в копии сохраняет эталонный снимок. В среде подготовки архива повторно собраны обе версии и сравниваются с исходными HEX. Разные toolchain могут дать другой HEX, не следует заменять зафиксированный релиз без аппаратных испытаний.

Тесты проверяют отрисовку, ограничения яркости, разнообразие и таблицы состояния переключателя; отдельный тест — шкалу напряжения, номинальное время и зарядную комету. Они не эмулируют железо, АЦП или фактический ток STOP. Инструкция запуска на Windows через WSL приведена как воспроизводимый маршрут, WSL на компьютере пользователя не тестировался.

## Файлы

- `main.c` — начальная инициализация, управление состояниями, передача кадров.
- `ws2812.S` — рабочий драйвер R1 в RAM, тайминги 24 МГц.
- `effects.h`, `switch.h`, `battery.h`, `lowpower.h` — эффекты, опрос, индикация, STOP.
- `author_adc.c`, `adc.h`, `py32f002b_hal_conf.h` — оригинальный HAL + адаптер автора, диагностика.
- `runtime.c`, `divmod.S`, `link.ld` — runtime и размещение кода/данных.
- `APP_AdcConfig_original.txt` — исходная функция автора для сравнения.
- `TEST_RESULTS.txt`, `SHA256SUMS.txt` — исходный отчёт R14 и контрольные суммы прежнего пакета.
