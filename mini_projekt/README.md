# ŐRZŐ – RFID- és mozgásalapú riasztórendszer

**Mikroprocesszoros Rendszerek – miniprojekt**  
**Vezérlő:** STM32H753ZIT6U (NUCLEO-H753ZI) · **Fejlesztés:** STM32CubeMX / STM32CubeIDE, C, HAL

## A projekt célja

Az ŐRZŐ egy oktatási célú lopásgátló demonstráció. Az **RC522 RFID-olvasó** és a **4×4-es mátrixbillentyűzet** végzi az azonosítást, míg az **MPU-6050 gyorsulásmérő** az élesített tárgy elmozdítását érzékeli. A rendszer a Nucleo fedélzeti LED-jeivel és **USART3 soros naplózással** jelzi az állapotokat.

![A rendszer blokkvázlata és bekötése](docs/bekotes.svg)

## Hardveres bekötés

| Egység | Jel | STM32-kivezetés |
|---|---|---|
| RC522 | SPI1 SCK / MISO / MOSI | PA5 / PA6 / PB5 |
| RC522 | CS / RST | PD14 / PD13 |
| MPU-6050 | I²C1 SCL / SDA | PB8 / PB9 |
| Billentyűzet | R1, R2, R3, R4 | PF2, PF3, PF4, PF5 |
| Billentyűzet | C1, C2, C3, C4 | PG0, PG1, PG2, PG3 |
| ST-LINK virtuális COM | USART3 TX / RX | PD8 / PD9 |
| Fedélzeti vezérlés | B1 / zöld, sárga, piros LED | PC13 / PB0, PE1, PB14 |

Az RC522-t **csak 3,3 V-ról** tápláljuk; az érzékelők földje közös. A billentyűzet fizikai **1–8 lábsorrendje típusfüggő**, ezért a sorokat és oszlopokat folytonosságméréssel kell beazonosítani.

## Működés

Indítás után B1 nyomva tartásával és RFID-kártya felmutatásával történik a párosítás. A kártya ismételt olvasása PIN-kérést indít; a bemutató PIN **`2468#`**. A helyes PIN után **5 másodperc** múlva élesedik a rendszer, majd az MPU-6050 nyugalmi referenciát vesz fel. Jelentős elmozdításkor riasztás indul. A párosított kártyával és helyes PIN-nel a riasztás feloldható.

![Az ŐRZŐ egyszerűsített állapotgépe](docs/allapotgep.svg)

**Állapotok:** `PAIRING`, `DISARMED`, `PIN`, `EXIT_DELAY`, `ARMED`, `ALARM`, `LOCKOUT`. A PIN bevitelére 15 másodperc áll rendelkezésre; három hibás próbálkozás 30 másodperces zárolást okoz. A párosított kártya azonosítója csak a RAM-ban tárolódik.

## Fordítás és ellenőrzés

1. Nyisd meg az `Orzo_H753_CubeMX_Nativ.ioc` fájlt CubeMX-ben/CubeIDE-ben, és ellenőrizd a **SPI1, I²C1, USART3** konfigurációt. A célrendszer STM32H753ZIT6U, a SPI1 8 bites adatmérettel működjön.
2. Generálj natív STM32CubeIDE-projektet, és telepítsd az alkalmazásmodulokat a mellékelt `TELEPITES.py` segítségével. A `Core/Src/main.c` fájlban az `App_Init()` egyszer, az `App_Loop()` a `while (1)` ciklusban fusson. A forrásmásolatokat és a `tests` mappát ne fordítsd be kétszer.
3. A SysTick-alapú HAL időalaphoz a `SysTick_Handler()` hívja a `HAL_IncTick()` függvényt. Ezután építsd a projektet, és töltsd fel ST-LINK-en keresztül.
4. PuTTY: **115200 baud, 8N1, flow control nélkül**. Ellenőrizd az `RC522: OK` és `MPU6050: OK` üzeneteket, majd próbáld ki a kártyapárosítást, a PIN-bevitelt és a mozgásriasztást.

**Fő modulok:** `app.c` – vezérlés; `alarm_logic.c` – állapotgép; `hw.c` – HAL hardverréteg; `rc522.c`, `mpu6050.c`, `keypad.c` – eszközkezelés.

> **Megjegyzés:** Az alapértelmezett PIN és az RFID UID-alapú azonosítás oktatási demonstrációra szolgál, nem minősített vagyonvédelmi megoldás.
