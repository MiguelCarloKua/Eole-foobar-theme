# Puts setup.ps1 into one file that can be double-clicked: python3 build.py
head = r'''@echo off
setlocal DisableDelayedExpansion
title Eole for foobar2000
set "EOLE_FILE=%~f0"
set "EOLE_HERE=%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$t = [IO.File]::ReadAllText($env:EOLE_FILE); & ([scriptblock]::Create($t.Substring($t.LastIndexOf('#:' + 'start'))))"
echo.
pause
exit /b
#:start
'''
body = open('setup.ps1', encoding='ascii').read()
assert '#:start' not in body
open('Eole-Setup.cmd', 'w', encoding='ascii', newline='').write((head + body).replace('\n', '\r\n'))
