@echo off
rem Mo app May Ban Bong thanh cua so rieng (uu tien Chrome, sau do Edge)
setlocal
set "APP=%~dp0MayBanBong_App.html"
set "URL=file:///%APP:\=/%"
set "CHROME=%ProgramFiles%\Google\Chrome\Application\chrome.exe"
if not exist "%CHROME%" set "CHROME=%LocalAppData%\Google\Chrome\Application\chrome.exe"
set "EDGE=%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe"
if not exist "%EDGE%" set "EDGE=%ProgramFiles%\Microsoft\Edge\Application\msedge.exe"
if exist "%CHROME%" goto chrome
if exist "%EDGE%" goto edge
start "" "%APP%"
goto :eof
:chrome
start "" "%CHROME%" --app="%URL%" --window-size=1280,860
goto :eof
:edge
start "" "%EDGE%" --app="%URL%" --window-size=1280,860
goto :eof
