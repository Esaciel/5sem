#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Простое консольное приложение для проверки PDF-документа на наличие
некорректных подписей к иллюстративным элементам (рисункам, таблицам, листингам).

Некорректная подпись — это подпись, в которой название заканчивается точкой.
По ГОСТ 7.32-2017 (и другим связанным стандартам) точка в конце названия
рисунка/таблицы/листинга ставиться не должна.

Приложение использует только библиотеку PyPDF2 для извлечения текста.
"""

import argparse
import sys
from pathlib import Path

import PyPDF2
import re


def find_invalid_captions(pdf_path: str | Path):
    """
    Извлекает текст из PDF-файла и ищет некорректные подписи к рисункам,
    таблицам и листингам (название заканчивается точкой).

    Параметры:
        pdf_path: путь к PDF-файлу

    Возвращает:
        list[tuple[int, str, str]]: список кортежей
        (номер_страницы, полная_подпись, название_с_точкой)
    """
    pdf_path = Path(pdf_path)

    # Регулярное выражение для поиска подписей
    pattern = re.compile(
        r'(?P<type>Рисунок|Таблица|Листинг)\s+'
        r'(?P<number>\d+(?:\.\d+)*)\s*'
        r'[–—-]\s*'                     # любой вид тире/дефиса
        r'(?P<title>.+?)'
        r'(?P<ending>\.\s*$|\.$|$)',    # точка в конце или нет
        re.IGNORECASE
    )

    invalid_captions = []

    try:
        with open(pdf_path, 'rb') as file:
            reader = PyPDF2.PdfReader(file)

            # Проверка на зашифрованный PDF
            if reader.is_encrypted:
                print("Ошибка: PDF-файл защищён паролем.", file=sys.stderr)
                return []

            num_pages = len(reader.pages)

            for page_num in range(num_pages):
                page = reader.pages[page_num]
                text = page.extract_text()

                if not text:
                    continue

                # Разбиваем на строки и ищем подписи в каждой
                for line in text.split('\n'):
                    line_stripped = line.strip()
                    if not line_stripped:
                        continue

                    match = pattern.search(line_stripped)
                    if match:
                        full_caption = match.group(0).strip()
                        title = match.group('title').strip()
                        ending = match.group('ending')

                        # Если в конце есть точка — подпись некорректна
                        if ending.strip().startswith('.'):
                            invalid_captions.append(
                                (page_num + 1, full_caption, title + '.')
                            )

    except FileNotFoundError:
        print(f"Ошибка: Файл не найден — {pdf_path}", file=sys.stderr)
        return []
    except PyPDF2.errors.PdfReadError:
        print(f"Ошибка: Файл повреждён или не является корректным PDF — {pdf_path}", file=sys.stderr)
        return []
    except PermissionError:
        print(f"Ошибка: Нет прав на чтение файла — {pdf_path}", file=sys.stderr)
        return []
    except Exception as e:
        print(f"Неизвестная ошибка при обработке файла: {e}", file=sys.stderr)
        return []

    return invalid_captions


def main():
    parser = argparse.ArgumentParser(
        description="Проверка PDF на некорректные подписи к рисункам, таблицам и листингам "
                    "(точка в конце названия — нарушение ГОСТ)."
    )
    parser.add_argument(
        "pdf_file",
        nargs="?",  # необязательный позиционный аргумент
        help="Путь к PDF-файлу для проверки"
    )

    args = parser.parse_args()

    # Если аргумент не передан — запросим через input()
    if args.pdf_file:
        pdf_path = args.pdf_file
    else:
        pdf_path = input("Введите путь к PDF-файлу: ").strip()

    if not pdf_path:
        print("Ошибка: Путь к файлу не указан.", file=sys.stderr)
        sys.exit(1)

    # Проверка расширения (необязательно, но полезно для раннего предупреждения)
    if not str(pdf_path).lower().endswith('.pdf'):
        print("Предупреждение: Файл не имеет расширения .pdf. Продолжаем...", file=sys.stderr)

    print(f"Обрабатывается файл: {pdf_path}")
    print("-" * 50)

    invalid = find_invalid_captions(pdf_path)

    if not invalid:
        print("Некорректных подписей не найдено (или файл не содержит текста).")
        return

    print(f"Найдено некорректных подписей: {len(invalid)}\n")

    for idx, (page, full_caption, title_with_dot) in enumerate(invalid, 1):
        print(f"{idx}. Страница {page}")
        print(f"   Подпись: {full_caption}")
        print(f"   Название с ошибкой: {title_with_dot}")
        print()

    print("Рекомендация: Удалите точку в конце названия подписи (по ГОСТ точка не ставится).")


if __name__ == "__main__":
    main()