#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Insert the alarm app into a real STM32CubeMX-generated STM32CubeIDE project.

Usage (Windows): py -3 TELEPITES.py
Run from the same directory as the .ioc, after CubeMX Generate Code.
This does not overwrite CubeMX's main.c, HAL init, startup or linker settings.
"""
from pathlib import Path
import shutil
import sys

ROOT=Path(__file__).resolve().parent
CORE=ROOT/'Core'
APP=ROOT/'App_Forras'/'Core'
MAIN=CORE/'Src'/'main.c'


def insert_once(data,tag,insert):
    start=f'/* USER CODE BEGIN {tag} */'
    end=f'/* USER CODE END {tag} */'
    if start not in data or end not in data:
        raise ValueError(f'CubeMX USER CODE section is missing: {tag}')
    a=data.index(start)+len(start)
    b=data.index(end,a)
    section=data[a:b]
    if insert.strip() in section:
        return data
    return data[:b] + insert + data[b:]


def main():
    global CORE, MAIN
    target = ROOT
    if len(sys.argv) >= 2:
        target = Path(sys.argv[1].strip().strip('\"')).resolve()
    CORE = target/'Core'
    MAIN = CORE/'Src'/'main.c'
    if not MAIN.exists() and len(sys.argv) == 1:
        print('A projekt nem ebbe a mappaba lett generalva.')
        entered = input('Add meg a CubeMX-altal generalva letrehozott CubeIDE projekt mappajat (vagy ENTER a kilepeshez): ').strip().strip('\"')
        if entered:
            target = Path(entered).resolve()
            CORE = target/'Core'
            MAIN = CORE/'Src'/'main.c'
    if not MAIN.exists():
        print('[HIBA] A Core/Src/main.c hianyzik. Eloszor nyisd meg a .ioc fajlt CubeMX-ben,')
        print('       valaszd a Toolchain/IDE = STM32CubeIDE erteket, es kattints GENERATE CODE.')
        return 2
    if not (CORE/'Inc'/'main.h').exists():
        print('[HIBA] Nem teljes a CubeMX projekt (Core/Inc/main.h hianyzik).')
        return 3
    text=MAIN.read_text(encoding='utf-8')
    for tag in ('Includes','2','3'):
        if f'/* USER CODE BEGIN {tag} */' not in text:
            print(f'[HIBA] Nem szabvanyos CubeMX main.c: hianyzik a USER CODE {tag} resz.')
            return 4
    # Keep CubeMX as sole owner of SystemClock_Config, MX_x_Init, startup, HAL.
    text=insert_once(text,'Includes','\n#include "app.h"\n')
    text=insert_once(text,'2','\n  App_Init();\n')
    text=insert_once(text,'3','\n    App_Loop();\n')
    # The GPIO init and HAL peripheral handle definitions come from CubeMX.
    # Clone own code from App_Forras, not main.c, not previous peripherals.c.
    for typ in ('Inc','Src'):
        target=CORE/typ
        target.mkdir(parents=True,exist_ok=True)
        for f in (APP/typ).iterdir():
            if f.suffix not in ('.h','.c'):
                continue
            shutil.copy2(f,target/f.name)
    if MAIN.read_text(encoding='utf-8') != text:
        MAIN.write_text(text,encoding='utf-8')
    print('[OK] A riaszto moduljai a CubeMX altal generalasra kerult projektbe bemasolva.')
    print('[OK] A main.c USER CODE blokkjaiban: App_Init() es App_Loop().')
    print('[OK] Eredeti GPIO kapcsolatokat a .ioc tartalmazza (PF2-PF5 / PG0-PG3).')
    print('Kovetkezo: STM32CubeIDE -> Project -> Build Project (Ctrl+B).')
    return 0

if __name__=='__main__':
    sys.exit(main())
