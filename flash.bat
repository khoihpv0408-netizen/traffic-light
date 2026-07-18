@echo off
call "C:\Espressif\tools\Microsoft.v6.0.PowerShell_profile.ps1" 2>nul
powershell -ExecutionPolicy Bypass -Command ". 'C:\Espressif\tools\Microsoft.v6.0.PowerShell_profile.ps1'; Set-Location 'F:\projects\traffic_light'; idf.py -p COM5 build flash; pause"
