@echo off
setlocal enabledelayedexpansion
set CL_CACHE=%~dp0ccl.cache.cmd

if exist %CL_CACHE% (
	call %CL_CACHE%
) else (
	set VSCMD_SKIP_SENDTELEMETRY=1
	call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
	echo set PATH=!PATH!> %CL_CACHE%
	echo set LIB=!LIB!>> %CL_CACHE%
	echo set INCLUDE=!INCLUDE!>> %CL_CACHE%
)

if not exist bin mkdir bin

set Libs=Ole32.lib
set opts=-MTd -nologo -Zi
set LinkFlags=-opt:ref
set code=%cd%
pushd bin
cl %opts% %code%\main.cpp  -Fewasapi_test.exe /link %Libs% 
popd
