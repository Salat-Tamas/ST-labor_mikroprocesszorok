# ŐRZŐ – Natív STM32CubeMX / STM32CubeIDE projekt

**Cél:** STM32H753ZIT6U, NUCLEO-H753ZI. Ez a csomag **nem Eclipse/Makefile projektsablon**. A valódi STM32CubeIDE projektet a CubeMX **GENERATE CODE** funkciója állítja elő az `.ioc` fájlból. Ez az a helyes módszer a CubeIDE 1.19.0 verzióhoz.

## A projekt elkészítése (Windows 11 + STM32CubeIDE 1.19.0)

1. Csomagold ki a teljes mappát (ne a korábban importált, hibás projektbe).
2. **Ajánlott CubeIDE 1.19.0 útvonal:** **File → Import → General → Import an Existing STM32CubeMX Configuration File (.ioc)**. Tallózd be az `Orzo_H753_CubeMX_Nativ.ioc` fájlt. (A megfelelő importáló az ST UM2609 kézikönyvében is szerepel.) Alternatíva: nyisd meg a `.ioc`-ot a STM32CubeMX konfigurációs szerkesztőben.
3. Válaszd a **Project Manager** fület: **Toolchain/IDE: STM32CubeIDE**. Project Name: `Orzo_H753_CubeMX_Nativ`. Válassz telepített STM32Cube FW_H7 csomagot (ha kérdezi, telepítsd). **Generate Code**.
4. A mappában ekkor létrejön a **CubeMX által generált** `.project`, `.cproject`, `Core/Src/main.c`, `Drivers`, startup és linker fájl. Ellenőrizd, hogy a `Core/Src/main.c` megtalálható.
5. Futtasd a `TELEPITES.bat` állományt a kicsomagolt csomagból. Ha a CubeIDE importálója a projektet másik mappába tette, az installer elkéri a **CubeIDE projekt gyökérmappájának** útvonalát (azt, amelyikben `Core/Src/main.c` van). Ez a saját C-forrásokat a generált `Core` mappába másolja, és csak a `main.c` szabványos `USER CODE` részeibe illeszti az `App_Init()` / `App_Loop()` hívásokat. Az eredeti CubeMX által generált periféria-beállításokat NEM írja felül.
6. Ha az első importálási lépésben már CubeIDE-projektet hoztál létre, ezt a lépést hagyd ki; egyébként STM32CubeIDE: **File → Import → General → Existing Projects into Workspace**, és válaszd a CubeMX által generált projektmappát. **Project → Build Project** (`Ctrl+B`). A *C/C++ Build* részben CubeIDE saját **MCU GCC Compiler / MCU GCC Linker** beállításait fogod látni, nem külső Makefile Builder-t.
7. A Debug konzolon az UART3 ST-LINK virtuális COM-porton 115200 baud-nál írja a naplót. A valódi eszközön való működést tesztelni kell.

**Fontos:** Ha a CubeMX a `Generate Code` során újragenerál, akkor a telepítővel a kód újra visszailleszthető. A kód a `USER CODE` szakaszokban rendszerint automatikusan megmarad.

## Eredeti GPIO-kiosztás (változatlan)

| Eszköz | GPIO | Funkció |
|---|---|---|
| RC522 | PA5, PA6, PB5 | SPI1 SCK, MISO, MOSI |
| RC522 | PD14, PD13 | CS, RST |
| MPU-6050 | PB8, PB9 | I2C1 SCL, SDA |
| 4×4 billentyűzet | PF2, PF3, PF4, PF5 | 4 sor (kimenet) |
| 4×4 billentyűzet | PG0, PG1, PG2, PG3 | 4 oszlop (felhúzott bemenet) |
| ST-LINK VCP | PD8, PD9 | USART3 TX, RX |
| Beépített LED | PB0, PE1, PB14 | Zöld, sárga, piros |
| B1 gomb | PC13 | Párosítás |
| 5641AS | PE8–PE15, PF6–PF9 | **Jelenleg kikapcsolt, nem használt** |

A HC-SR04 és az L298N nem része ennek a riasztónak.

## 5641AS kijelző biztonsága

A 5641AS egy **passzív, áramkorlátozást igénylő LED-kijelző**. A korábbi kérésnek megfelelően a programban `#define APP_USE_5641AS 0`. A kijelző GPIO-ira az IOC nem állít be kimeneteket, így **nem próbálja** ellenállások és megfelelő katódmeghajtók nélkül működtetni. Ha már be van kötve, ne tápláld meg közvetlenül GPIO-val; az éles bekötéshez áramkorlátozó elemek szükségesek.

## Program működése

1. Indításkor `ST_PAIRING`: B1 gombot lenyomva tartva mutasd fel az első RC522 kártyát. Az UID a RAM-ba kerül, újraindításkor elvész.
2. Újabb RFID-olvasással indul a PIN-azonosítás. Alap PIN: `2468#`.
3. Helyes PIN után 5 másodperces élesítési késleltetés, majd MPU-6050 mozgásfigyelés.
4. Riasztáskor a piros LD3 LED villog; a helyes kártya és PIN feloldja.

## Miért más ez, mint a korábbi ZIP?

A korábbi projektben kézzel írt `.project`, `.cproject`, `Makefile`, periféria-inicializálás és startup szerepelt. Emiatt hiányzott a CubeIDE megszokott natív buildkonfigurációja és a `make` programot próbálta meghívni. Ebben a változatban a `main.c`, linker, HAL/CMSIS, startup és IDE buildbeállítás **CubeMX által generált**, a saját alkalmazás C-modulokban található.

### Ellenőrzések és korlátok

- Az alkalmazás állapotgépének host-gcc egységtesztjei külön futtathatók.
- Ezen a gépen nincs futtatható STM32CubeMX / teljes STM32CubeH7 SDK / CubeIDE: így a projektgenerálás és az ARM célhardver-fordítás nem lett végrehajtva. Az `.ioc`-ot a te STM32CubeMX verzióddal kell megnyitni és a beállításokat ellenőrizni (különösen I2C timing és HAL clock).
- A tényleges kártya, I²C érzékelő, GPIO és UART validálása csak a hardveren végezhető el.
