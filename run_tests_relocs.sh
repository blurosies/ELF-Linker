#!/bin/bash

# Проверка аргументов
if [ "$#" -ne 2 ]; then
    echo "Использование: $0 fileA.s fileB.s"
    exit 1
fi

A="$1"
B="$2"

# Убираем расширение .s → получаем имена .o
A_OBJ="${A%.s}.o"
B_OBJ="${B%.s}.o"

# Папка TESTS
DIR="./TESTS"

# Ассемблирование
arm-none-eabi-as -EB "$DIR/$A" -o "$DIR/$A_OBJ"
arm-none-eabi-as -EB "$DIR/$B" -o "$DIR/$B_OBJ"

# Линковка
arm-none-eabi-ld -EB -r -o "$DIR/fusion.o" "$DIR/$A_OBJ" "$DIR/$B_OBJ"
arm-none-eabi-ld -EB "$DIR/$A_OBJ" "$DIR/$B_OBJ" -o "$DIR/final.o"

# readelf: релокации
readelf -r "$DIR/$A_OBJ"
readelf -r "$DIR/$B_OBJ"
readelf -r "$DIR/fusion.o"

# readelf: дамп .text
readelf -x .text "$DIR/$A_OBJ"
readelf -x .text "$DIR/$B_OBJ"
readelf -x .text "$DIR/fusion.o"

./fusion_elf "$DIR/$A_OBJ" "$DIR/$B_OBJ"
readelf -x .text "$DIR/$A_OBJ"
readelf -x .text "$DIR/$B_OBJ"