@echo off
rem Builds the engine to WebAssembly for the web portal (web/src/engine/enroll.mjs).
rem Needs the Emscripten SDK; set EMSDK or install it in %USERPROFILE%\tools\emsdk.
if "%EMSDK%"=="" set "EMSDK=%USERPROFILE%\tools\emsdk"
call "%EMSDK%\emsdk_env.bat" >nul 2>&1
if not exist web\src\engine mkdir web\src\engine
"%EMSDK%\upstream\emscripten\emcc.exe" -sDEFAULT_TO_CXX -std=c++17 -O2 -fwasm-exceptions -Iengine/include ^
  engine/src/Simulator.cpp engine/src/Event.cpp engine/src/Trace.cpp engine/wasm/wasm_api.cpp ^
  -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web -sSINGLE_FILE -sALLOW_MEMORY_GROWTH -sFILESYSTEM=1 ^
  -sEXPORTED_FUNCTIONS=_sim_load,_sim_header,_sim_frame,_sim_has_next,_sim_now,_sim_step,_sim_submit,_sim_explain,_sim_output ^
  -sEXPORTED_RUNTIME_METHODS=ccall ^
  -o web/src/engine/enroll.mjs
if errorlevel 1 exit /b 1
rem Same engine for Node, used by tests/wasm_parity.mjs
"%EMSDK%"=="" set "EMSDK=%USERPROFILE%\tools\emsdk"
call "%EMSDK%\emsdk_env.bat" >nul 2>&1
if not exist web\src\engine mkdir web\src\engine
"%EMSDK%\upstream\emscripten\emcc.exe" -sDEFAULT_TO_CXX -std=c++17 -O2 -fwasm-exceptions -Iengine/include ^
  engine/src/Simulator.cpp engine/src/Event.cpp engine/src/Trace.cpp engine/wasm/wasm_api.cpp ^
  -sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=node -sSINGLE_FILE -sALLOW_MEMORY_GROWTH -sFILESYSTEM=1 ^
  -sEXPORTED_FUNCTIONS=_sim_load,_sim_header,_sim_frame,_sim_has_next,_sim_now,_sim_step,_sim_submit,_sim_explain,_sim_output ^
  -sEXPORTED_RUNTIME_METHODS=ccall ^
  -o build/enroll_node.mjs
if errorlevel 1 exit /b 1
echo Built web\src\engine\enroll.mjs and build\enroll_node.mjs
