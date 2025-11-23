#!/bin/bash

# build.sh — сборка утилиты заполнения справочников БД

set -e  # завершить при первой ошибке

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$SCRIPT_DIR/src"
INCLUDE_DIR="$SCRIPT_DIR/include"
BIN_DIR="$SCRIPT_DIR/bin"
SOURCE_FILE="$SRC_DIR/fill_dicts.cpp"
OUTPUT_FILE="$BIN_DIR/fill_dicts"

# --- Проверка src/ ---
if [ ! -d "$SRC_DIR" ]; then
    echo "❌ Ошибка: директория src/ не найдена в $SCRIPT_DIR"
    exit 1
fi

if [ ! -f "$SOURCE_FILE" ]; then
    echo "❌ Ошибка: не найден исходный файл $SOURCE_FILE"
    exit 1
fi

# --- Проверка include/ (если существует) ---
INCLUDE_FLAGS=""
if [ -d "$INCLUDE_DIR" ]; then
    # Ищем хотя бы один .h или .hpp файл
    if ls "$INCLUDE_DIR"/*.h > /dev/null 2>&1 || ls "$INCLUDE_DIR"/*.hpp > /dev/null 2>&1; then
        INCLUDE_FLAGS="-I$INCLUDE_DIR"
        echo "📁 Найдена директория include/ с заголовочными файлами, добавлен флаг -I"
    else
        echo "⚠️  Директория include/ существует, но не содержит .h или .hpp файлов — флаг -I не добавлен"
    fi
else
    echo "📁 Директория include/ отсутствует — компиляция без пользовательских заголовков"
fi

# --- Создание bin/ ---
mkdir -p "$BIN_DIR"

# --- Компиляция ---
echo "Компиляция $SOURCE_FILE..."

g++ -std=c++17 \
    $INCLUDE_FLAGS \
    -o "$OUTPUT_FILE" \
    "$SOURCE_FILE" \
    -lodbc

echo "✅ Сборка завершена. Исполняемый файл: $OUTPUT_FILE"
echo "Запуск (пример):"
echo "  ODBCINI=\"./.odbc.ini\" ./bin/fill_dicts"