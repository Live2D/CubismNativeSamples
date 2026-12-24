@echo off

setlocal
set VARIABLE_EXISTS=TRUE
if "%XTK_VERSION%" equ "" set VARIABLE_EXISTS=FALSE
if "%MSVC_VERSION%" equ "" set VARIABLE_EXISTS=FALSE
if "%VARIABLE_EXISTS%" equ "FALSE" (
  echo [CubismNativeSamples] Invalid batch call.
  exit /b 1
)
endlocal

setlocal

cd /d "%~dp0"

:: Skip if DirectXTK of the same version for this Visual Studio version already exists.
cd ..
if not exist DirectXTK_%MSVC_VERSION% goto :download
set INSTALLED_XTK_VERSION=
if exist DirectXTK_%MSVC_VERSION%\.xtk_version set /p INSTALLED_XTK_VERSION=<DirectXTK_%MSVC_VERSION%\.xtk_version
if "%INSTALLED_XTK_VERSION%" equ "%XTK_VERSION%" (
  echo DirectXTK_%MSVC_VERSION% ^(%XTK_VERSION%^) already exists. Skip downloading.
  goto :end
)

:: Remove DirectXTK of a different or unknown version.
echo Remove DirectXTK_%MSVC_VERSION% because it is not %XTK_VERSION%.
rmdir /s /q DirectXTK_%MSVC_VERSION%
if exist DirectXTK_%MSVC_VERSION% (
  echo [CubismNativeSamples] Failed to remove DirectXTK_%MSVC_VERSION%. Close the programs using it and try again.
  pause & exit /b 1
)

:download
:: Download and extract the archive.
echo - Setup DirectXTK for Visual Studio %MSVC_VERSION%
echo Downloading...
curl -fsSL -o xtk.zip ^
  "https://github.com/microsoft/DirectXTK/archive/%XTK_VERSION%.zip"
if %errorlevel% neq 0 pause & exit /b %errorlevel%
echo Extracting...
powershell "$progressPreference = 'silentlyContinue'; expand-archive -force xtk.zip ."
if %errorlevel% neq 0 pause & exit /b %errorlevel%
ren DirectXTK-%XTK_VERSION% DirectXTK_%MSVC_VERSION%
>DirectXTK_%MSVC_VERSION%\.xtk_version echo %XTK_VERSION%
del xtk.zip

:end
endlocal

exit /b 0
