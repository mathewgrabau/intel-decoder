@echo off
cd /D "%~dp0"
echo Looping through listing files in current folder...
for %%f in (listing*) do (
	rem get the file extension
    set "ext=%%~xf"
    call :check_and_process "%%f" "%%~xf"
)

:check_and_process
rem %1 = filename, %2 = extension
if /i "%~2"==".asm" (
    echo Skipping .asm file: %~1 
) else (
    echo Processing file: %~1
    ..\src\bin\x64\Debug\idecode.exe %~1 > %~1.out.asm
)
goto :eof