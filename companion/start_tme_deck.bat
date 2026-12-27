@echo off
title TME DECK Companion Server
cd /d "%~dp0"
echo Starting TME DECK Companion Server on http://localhost:8765 ...
node server.js
pause
