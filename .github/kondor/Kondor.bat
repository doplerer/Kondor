@echo off
rem Kondor: double click to start. The first time it gets what is missing. Options: Kondor.bat --help
title Kondor
"%~dp0app\python\python.exe" -X utf8 -I -B "%~dp0app\kondor.py" %*
if errorlevel 1 pause
