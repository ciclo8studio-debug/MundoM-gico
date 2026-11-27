@echo off
python "%~dp0panel_estudio.py" --init
start "" "%~dp0..\estudio_vivo\panel.html"
