@echo off
rem Opens a prompt so the command-line program remains visible when double-clicked.
cd /d "%~dp0"
siestarch.exe help
echo.
echo Example: siestarch.exe compress input.txt output.sarc --threads 4
pause
