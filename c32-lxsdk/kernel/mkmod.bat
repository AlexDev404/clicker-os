@echo off
cd src\mods\%1
call mk.bat
cd \C32nasm\disk
call mk.bat
cd ..
