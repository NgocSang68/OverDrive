@echo off
rem ============================================================================
rem OverDrive v45 (Version 2.0) - Auto Build Script for Symbian S60v3 FP2
rem Target: Nokia E72-1 (RM-530, ARM1176JZF-S r0p4 / ARMv6ZK)
rem Supports running from ANY drive (auto-stages onto SDK drive if needed!)
rem Pass --nopause as %1 to skip final pause in automated CLI builds.
rem ============================================================================
setlocal EnableExtensions

rem ===== TOOLCHAIN PATHS (adjust if different on your PC) =====
set "SDK=C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2"
set "GCC15=C:\gcc-15.2.0"
set "PERL=D:\Perl\bin"
set "FLAGS_GCC15=-O2 -funit-at-a-time -marm -march=armv6zk -mtune=arm1176jzf-s -std=gnu++98 -fpermissive -w"
rem ============================================================

set "NOPAUSE=0"
if /i "%~1"=="--nopause" set "NOPAUSE=1"

set "PLAT=gcce"
set "SDKDRIVE=%SDK:~0,2%"
set "EPOCROOT=%SDK:~2%\"
set "ORIG_ROOT=%~dp0"
set "ROOT=%ORIG_ROOT%"
set "STAGED=0"
set "STAGE_DIR=%SDKDRIVE%\e72oc_build_v45"
set "PATH_BASE=%PATH%"

rem Symbian bldmake/abld requires project directory on the SAME drive as SDK without spaces!
if /i not "%SDKDRIVE%"=="%ORIG_ROOT:~0,2%" set "STAGED=1"
echo "%ORIG_ROOT%" | find " " >nul && set "STAGED=1"

if "%STAGED%"=="1" (
    echo [INFO] Dong bo ma nguon sang %STAGE_DIR% ^(cung o dia voi SDK, khong dau cach^)...
    if exist "%STAGE_DIR%" rmdir /s /q "%STAGE_DIR%"
    mkdir "%STAGE_DIR%"
    for %%D in (data gfx group inc patch sis src) do (
        if exist "%ORIG_ROOT%%%D" xcopy /e /i /y /q "%ORIG_ROOT%%%D" "%STAGE_DIR%\%%D" >nul
    )
    set "ROOT=%STAGE_DIR%\"
)

%SDKDRIVE%
set "EXE_OUT=%SDK%\epoc32\release\%PLAT%\urel\E72Oc.exe"

echo.
echo ============================================
echo   OverDrive v45 Build ^(ARM1176JZF-S^)
echo ============================================
echo SDK:       %SDK%
echo ORIG_ROOT: %ORIG_ROOT%
echo WORK_ROOT: %ROOT%
echo EPOCROOT:  %EPOCROOT%
echo EXPECT:    %EXE_OUT%
echo.

set "PATH=%GCC15%\bin;%SDK%\epoc32\gcc\bin;%PERL%;%SDK%\epoc32\tools;%PATH_BASE%"
where perl >nul 2>&1
if errorlevel 1 (
    echo ERROR: Perl khong tim thay trong PATH. Kiem tra bien PERL.
    goto fail
)
where cpp >nul 2>&1
if errorlevel 1 (
    echo ERROR: GCCE cpp.exe khong tim thay. Kiem tra %SDK%\epoc32\gcc\bin.
    goto fail
)
if not exist "%GCC15%\bin\arm-none-symbianelf-gcc.exe" (
    echo ERROR: Khong thay GCC 15 tai %GCC15%
    goto fail
)
if not exist "%SDK%\epoc32\include\e32std.h" (
    echo ERROR: Khong thay SDK headers tai %SDK%\epoc32\include
    goto fail
)

powershell -NoProfile -Command "(Get-Content '%ROOT%group\E72Oc.mmp') -replace '^OPTION GCCE.*$', 'OPTION GCCE     %FLAGS_GCC15%' | Set-Content -Encoding ASCII '%ROOT%group\E72Oc.mmp'"

rem ---- 1. Build SVGT icon -> E72Oc_aif.mif ----
set "ICON_OK=0"
set "MIFOUT=%SDK%\epoc32\data\z\resource\apps\E72Oc_aif.mif"
copy /y "%ROOT%data\E72Oc_icon_no.inc" "%ROOT%data\E72Oc_icon.inc" >nul
if exist "%MIFOUT%" del /f /q "%MIFOUT%"
where mifconv >nul 2>&1
if not errorlevel 1 (
    call mifconv "%MIFOUT%" /c32 "%ROOT%gfx\E72Oc_icon.svg" > "%ROOT%build_icon.log" 2>&1
    if exist "%MIFOUT%" (
        set "ICON_OK=1"
        copy /y "%ROOT%data\E72Oc_icon_yes.inc" "%ROOT%data\E72Oc_icon.inc" >nul
    )
)
if "%ICON_OK%"=="1" (
    echo [OK] Da tao icon E72Oc_aif.mif thanh cong
) else (
    echo [CANH BAO] Khong tao duoc icon .mif - van tiep tuc build khong icon.
)

rem ---- 2. Compile E72Oc.exe ----
cd /d "%ROOT%group"
if errorlevel 1 goto fail

if exist bld.inf (
    call bldmake bldfiles >nul 2>&1
    call abld reallyclean %PLAT% urel >nul 2>&1
)

call bldmake bldfiles
if errorlevel 1 goto fail

if exist "%EXE_OUT%" del /f /q "%EXE_OUT%"

call abld build -v %PLAT% urel > "%ROOT%build_E72Oc.log" 2>&1
set "BUILD_ERR=%errorlevel%"

if not exist "%EXE_OUT%" (
    echo.
    echo BUILD FAILED: Khong tao duoc %EXE_OUT% ^(abld errorlevel %BUILD_ERR%^)
    echo 60 dong cuoi cua build_E72Oc.log:
    echo ----------------------------------------
    powershell -NoProfile -Command "Get-Content '%ROOT%build_E72Oc.log' -Tail 60"
    echo ----------------------------------------
    goto sync_fail
)

if %BUILD_ERR% NEQ 0 (
    echo [INFO] abld tra ve errorlevel %BUILD_ERR% nhung E72Oc.exe da duoc tao. Tiep tuc dong goi...
)

rem ---- 3. Package OverDrive.sis & OverDrive.sisx ----
cd /d "%ROOT%sis"
if errorlevel 1 goto sync_fail

if exist OverDrive.sis del /f /q OverDrive.sis
if exist OverDrive.sisx del /f /q OverDrive.sisx
if exist OverDrive_tmp.sisx del /f /q OverDrive_tmp.sisx
if exist E72Oc_build.pkg del /f /q E72Oc_build.pkg

powershell -NoProfile -Command "(Get-Content 'E72Oc_template.pkg') -replace '@SDK@', '%SDK%' -replace '@PLAT@', '%PLAT%' -replace '@VERBUILD@', '68' | Set-Content -Encoding ASCII 'E72Oc_build.pkg'"
if errorlevel 1 goto sync_fail
if "%ICON_OK%"=="1" echo "%SDK%\epoc32\data\z\resource\apps\E72Oc_aif.mif" -"!:\resource\apps\E72Oc_aif.mif">>E72Oc_build.pkg

makesis E72Oc_build.pkg OverDrive.sis
if errorlevel 1 goto sync_fail

if not exist my.key (
    makekeys -cert -password 12345678 -len 2048 -dname "CN=E72Oc CO=VN" my.key my.cer
    if errorlevel 1 goto sync_fail
)

signsis OverDrive.sis OverDrive_tmp.sisx my.cer my.key 12345678
if exist OverDrive_tmp.sisx copy /y OverDrive_tmp.sisx OverDrive.sisx >nul
if exist OverDrive_tmp.sisx del /f /q OverDrive_tmp.sisx >nul 2>&1

set "SZS=0"
set "SZ=0"
for %%F in (OverDrive.sis) do set "SZS=%%~zF"
for %%F in (OverDrive.sisx) do set "SZ=%%~zF"
echo Kich thuoc: OverDrive.sis = %SZS% byte, OverDrive.sisx = %SZ% byte
if %SZS% LSS 40000 goto smallfail

if "%STAGED%"=="1" (
    if not exist "%ORIG_ROOT%sis" mkdir "%ORIG_ROOT%sis"
    copy /y "%ROOT%sis\OverDrive.sis" "%ORIG_ROOT%sis\OverDrive.sis" >nul
    if exist "%ROOT%sis\OverDrive.sisx" copy /y "%ROOT%sis\OverDrive.sisx" "%ORIG_ROOT%sis\OverDrive.sisx" >nul
    if exist "%ROOT%sis\my.key" copy /y "%ROOT%sis\my.key" "%ORIG_ROOT%sis\my.key" >nul
    if exist "%ROOT%sis\my.cer" copy /y "%ROOT%sis\my.cer" "%ORIG_ROOT%sis\my.cer" >nul
    if exist "%ROOT%build_E72Oc.log" copy /y "%ROOT%build_E72Oc.log" "%ORIG_ROOT%build_E72Oc.log" >nul
    if exist "%ROOT%build_icon.log" copy /y "%ROOT%build_icon.log" "%ORIG_ROOT%build_icon.log" >nul
    copy /y "%ROOT%data\E72Oc_icon.inc" "%ORIG_ROOT%data\E72Oc_icon.inc" >nul
)

echo.
echo [OK] BUILD THANH CONG!
echo   - %ORIG_ROOT%sis\OverDrive.sis   ^(%SZS% byte^)
echo   - %ORIG_ROOT%sis\OverDrive.sisx  ^(%SZ% byte^)
goto end

:smallfail
echo.
echo LOI: OverDrive.sis chi %SZS% byte ^(qua nho^), makesis gap su co.
goto sync_fail

:sync_fail
if "%STAGED%"=="1" (
    if exist "%ROOT%build_E72Oc.log" copy /y "%ROOT%build_E72Oc.log" "%ORIG_ROOT%build_E72Oc.log" >nul
    if exist "%ROOT%build_icon.log" copy /y "%ROOT%build_icon.log" "%ORIG_ROOT%build_icon.log" >nul
)

:fail
echo.
echo ============================================
echo BUILD FAILED
echo ============================================
echo Xem log chi tiet tai: %ORIG_ROOT%build_E72Oc.log
if "%NOPAUSE%"=="0" pause
endlocal
exit /b 1

:end
if "%NOPAUSE%"=="0" pause
endlocal
exit /b 0
