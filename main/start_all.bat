@echo off
cd /d "%~dp0"

start "AI North"  python AI_North.py
start "AI South"  python AI_South.py
start "AI East"   python AI_East.py
start "AI West"   python AI_West.py

timeout /t 2 /nobreak >nul

start "AI Sender" python AI_Sender.py --port COM5
    