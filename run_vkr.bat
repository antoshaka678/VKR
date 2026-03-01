@echo off
chcp 65001 >nul
title VKR Robot Manipulator

echo ============================================
echo    6-ОСЕВОЙ РОБОТ-МАНИПУЛЯТОР VKR
echo ============================================
echo.

cd /d "%~dp0"
.pio\build\native\program.exe

pause