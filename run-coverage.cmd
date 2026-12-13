@echo off
setlocal

set "OCP=C:\Program Files\OpenCppCoverage\OpenCppCoverage.exe"
if not exist "%OCP%" (
    echo OpenCppCoverage is not installed at "%OCP%".
    echo Install it from https://github.com/OpenCppCoverage/OpenCppCoverage/releases
    exit /b 1
)

if not exist "%~dp0Debug\ObjectInfoTests.exe" (
    echo Build the Debug configuration first.
    exit /b 1
)

"%OCP%" --sources "%~dp0src" --excluded_sources "*ObjectInfo.cpp" --export_type "html:%~dp0coverage_report" --export_type "cobertura:%~dp0coverage_report\coverage.xml" -- "%~dp0Debug\ObjectInfoTests.exe"
if errorlevel 1 exit /b 1
