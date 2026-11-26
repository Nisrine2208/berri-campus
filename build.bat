@echo off
rem ======================================================================
rem  build.bat - compile ENSAB Student avec g++ (MinGW-w64 / MSYS2)
rem
rem    build.bat          compile le site       -> build\ensab_student.exe
rem    build.bat run      compile puis lance le site
rem    build.bat tests    compile puis lance les tests unitaires
rem    build.bat bench    compile puis lance les mesures -> results\bench.csv
rem    build.bat debug    compile une version pour le debogueur (gdb)
rem ======================================================================
setlocal
cd /d "%~dp0"
if not exist build mkdir build
if not exist results mkdir results

where g++ >nul 2>nul
if errorlevel 1 (
    echo.
    echo [ERREUR] g++ est introuvable.
    echo Installe MSYS2 et ajoute C:\msys64\ucrt64\bin au PATH : voir LISEZMOI.md, etape 1.
    echo Puis ferme et rouvre VS Code.
    exit /b 1
)

rem --- SQLite est en C : compile une seule fois, cela prend 1 a 2 minutes ---
if not exist build\sqlite3.o (
    echo Compilation de SQLite, une seule fois : patiente 1 a 2 minutes...
    gcc -c -O2 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION third_party\sqlite3.c -o build\sqlite3.o
    if errorlevel 1 exit /b 1
)

set FLAGS=-std=c++17 -Wall -Wextra -Wpedantic -Isrc -Ithird_party
set CORE=src\Document.cpp src\Tokenizer.cpp src\InvertedIndex.cpp src\NaiveSearch.cpp src\Database.cpp src\Repository.cpp src\DataGenerator.cpp src\Html.cpp src\HttpServer.cpp src\SearchEngine.cpp
set SITE=src\Site.cpp src\Style.cpp src\main.cpp

if /i "%1"=="tests" goto tests
if /i "%1"=="bench" goto bench
if /i "%1"=="debug" goto debug

echo Compilation du site...
g++ %FLAGS% -O2 %CORE% %SITE% build\sqlite3.o -o build\ensab_student.exe -lws2_32 -static
if errorlevel 1 exit /b 1
echo OK : build\ensab_student.exe
if /i "%1"=="run" build\ensab_student.exe
exit /b 0

:tests
echo Compilation des tests...
g++ %FLAGS% -O2 %CORE% tests\test_main.cpp build\sqlite3.o -o build\tests.exe -lws2_32 -static
if errorlevel 1 exit /b 1
build\tests.exe
exit /b %errorlevel%

:bench
echo Compilation des mesures...
g++ %FLAGS% -O2 %CORE% bench\bench.cpp build\sqlite3.o -o build\bench.exe -lws2_32 -static
if errorlevel 1 exit /b 1
echo Mesures en cours, quelques minutes...
build\bench.exe build\bench.db > results\bench.csv
if errorlevel 1 exit /b 1
echo OK : resultats dans results\bench.csv
exit /b 0

:debug
echo Compilation de la version debug...
g++ %FLAGS% -g -O0 %CORE% %SITE% build\sqlite3.o -o build\ensab_student_debug.exe -lws2_32 -static
if errorlevel 1 exit /b 1
echo OK : build\ensab_student_debug.exe
exit /b 0
