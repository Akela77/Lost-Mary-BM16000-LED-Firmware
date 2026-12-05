R14 HAL — собранная версия для PY32F002Bx5.
APP_AdcConfig из PUYA_WS2812-main: настройки и вызовы сохранены, обработчик ошибки заменён на возврат ошибки вместо зависания. HAL_ADC_* и SystemInit компилируются из оригинального SDK IOsetting, без модификации этих файлов. HAL_Init использует адаптер опросного SysTick, а после измерения восстанавливаются тактирование и сброс ADC. Драйвер WS2812, эффекты, батарейная шкала, ползунок и STOP побайтово совпадают с R13.
Сборка проверена с Clang/LLD: sh build.sh (потребуются clang, ld.lld, llvm-objcopy). SDK/Libraries содержит исходные HAL и CMSIS. SDK commit 009bdec7ed77c9b782a258c064c227e15ec19498.
Основной HEX — R14_HAL, PB1 active-low. Альтернатива — USB_HIGH.
Команда PowerShell из Downloads, ползунок ВКЛ:
py -3.13 -m pyocd load --pack .\Puya.PY32F0xx_DFP.1.2.6.pack -t PY32F002Bx5 -f 100000 -O connect_mode=halt -O auto_unlock=false .\Lost_Mary_BM16000_R14_HAL.hex
Диагностика: read32 0x20000400 128. Magic 52313441; word1 stage (1 config error, 2 start error, 3 poll error, 4 completed invalid, 5 valid); word2 raw; word3 mV; words12/13 HAL Start/Poll; words14/15 HAL State/ErrorCode; words16..19 CCR, CFGR1, CFGR2, SMPR.
Аппаратная проверка не выполнена, устранение насыщения ADC не гарантируется. VREFINT оценивает VDD, не обязательно напряжение аккумулятора при внешнем питании.
