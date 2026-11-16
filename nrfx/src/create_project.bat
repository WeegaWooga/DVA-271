@echo off

if "%1"=="" (
    echo Du maste ange ett projektnamn!
    echo Exempel: create_project.bat labb1
    exit /b
)

set name=%1

if exist %name% (
    echo Mappen %name% finns redan!
    exit /b
)

xcopy template_folder %name% /E /I /Q

echo Projekt %name% skapat!