@echo off
set GCC_PATH=gcc

if not exist C:\msys64\ucrt64\bin\gcc.exe goto compile
set GCC_PATH=C:\msys64\ucrt64\bin\gcc.exe
set PATH=C:\msys64\ucrt64\bin;%PATH%

:compile
echo Compilando gojo-compiler...
%GCC_PATH% src/main.c src/lexer/lexer.c src/parser/parser.c src/codegen/codegen.c -o gojo.exe -Wall -Wextra -std=c99
if %errorlevel% neq 0 (
    echo.
    echo [Erro] Falha na compilacao!
    echo Certifique-se de que o GCC MinGW esta instalado e no seu PATH do Windows.
    exit /b %errorlevel%
)
echo.
echo [Sucesso] gojo.exe criado com sucesso!
echo Para rodar um exemplo, digite:
echo .\gojo.exe examples\hello.html
