@echo off
powershell -ExecutionPolicy Bypass -File "%~dp0run_sandbox.ps1" %*
exit /b %ERRORLEVEL%
