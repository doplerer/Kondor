@echo off
rem Runs kondor.py with the Python that comes with Strata. Use: kondor.bat --model-path D:\models\FILE.gguf
set "PYTHONUTF8=1"
set "PY=%LOCALAPPDATA%\Strata\terminal\current\python\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" "%~dp0kondor.py" %*
