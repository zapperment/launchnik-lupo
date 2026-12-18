@echo off
rem Renders tools\Logo_Lupo.svg into GUI2D\Logo_Lupo_1frame.png (490 x 250,
rem transparent) with Edge in headless mode.
setlocal
set "HERE=%~dp0"
set "PAGE=%TEMP%\lupo-logo.html"
> "%PAGE%" echo ^<html^>^<body style="margin:0;background:transparent"^>^<img src="file:///%HERE:\=/%Logo_Lupo.svg" style="display:block;margin:0 auto" height="250"^>^</body^>^</html^>
"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe" --headless --disable-gpu --default-background-color=00000000 --window-size=490,250 --screenshot="%HERE%..\GUI2D\Logo_Lupo_1frame.png" "file:///%PAGE:\=/%"
