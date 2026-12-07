@echo off
rem Diagnostico local sem alterar o ambiente global.
call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -vcvars_ver=14.50
echo RESULTADO_VSDEVCMD=%ERRORLEVEL%
where cl.exe
where link.exe
cl.exe /Bv
exit /b %ERRORLEVEL%
