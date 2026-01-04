import re
import os
import sys
import argparse
import PyPDF2
from typing import List, Tuple

def find_incorrect_captions(pdf_path: str) -> List[Tuple[int, str, str]]:
    """
    Сканирует PDF-файл на наличие подписей к иллюстрациям (Рисунок, Таблица, Листинг),
    которые нарушают ГОСТ, заканчиваясь точкой.

    :param pdf_path: Путь к файлу PDF.
    :return: Список кортежей вида (номер_страницы, полная_строка, название_элемента).
    """
    
    # Регулярное выражение для поиска подписей.
    # Логика: Ищем начало строки -> Тип -> Номер -> Тире -> Текст -> (Точка?).
    # Если группа error_dot захвачена, значит подпись некорректна.
    regex_pattern = r"""
        ^\s*                                # Начало строки (с возможными отступами)
        (?P<type>Рисунок|Таблица|Листинг)   # Тип элемента (регистронезависимо)
        \s+                                 # Обязательные пробелы
        (?P<number>\d+(?:\.\d+)*)           # Номер (напр. 1, 1.2, 2.1.5)
        \s*                                 # Опциональные пробелы перед тире
        (?:-|–|—)                           # Разделитель: дефис, короткое или длинное тире
        \s+                                 # Обязательный пробел после тире
        (?P<title>.*?)                      # Название (ленивый захват)
        (?P<error_dot>\.)?                  # Группа ошибки: Точка в конце
        \s*                                 # Игнорируем пробелы в конце строки
        $                                   # Конец строки
    """
    
    # Компилируем паттерн:
    # re.VERBOSE - позволяет писать паттерн с комментариями и пробелами
    # re.IGNORECASE - неважно, "Рисунок" или "рисунок"
    # re.MULTILINE - ^ и $ работают для каждой строки внутри текста страницы
    pattern = re.compile(regex_pattern, re.VERBOSE | re.IGNORECASE | re.MULTILINE)
    
    incorrect_captions = []

    try:
        with open(pdf_path, 'rb') as f:
            reader = PyPDF2.PdfReader(f)
            
            # Проверка, не зашифрован ли файл
            if reader.is_encrypted:
                try:
                    reader.decrypt("")
                except:
                    print(f"Предупреждение: Файл зашифрован. Попытка чтения может не удаться.")

            # Итерация по страницам
            for i, page in enumerate(reader.pages):
                page_num = i + 1
                try:
                    text = page.extract_text()
                    if not text:
                        continue
                    
                    # Поиск совпадений в тексте страницы
                    for match in pattern.finditer(text):
                        # Нас интересуют только те случаи, где захвачена точка (error_dot)
                        if match.group('error_dot'):
                            full_match = match.group(0).strip()
                            title = match.group('title').strip()
                            incorrect_captions.append((page_num, full_match, title))
                            
                except Exception as e:
                    print(f"Ошибка при чтении текста страницы {page_num}: {e}")

    except PyPDF2.errors.PdfReadError:
        print("Ошибка: Файл поврежден или не является валидным PDF.")
        sys.exit(1)
    except Exception as e:
        print(f"Непредвиденная ошибка: {e}")
        sys.exit(1)

    return incorrect_captions

def main():
    """
    Точка входа в приложение. Обрабатывает аргументы и выводит результат.
    """
    # Настройка парсера аргументов командной строки
    parser = argparse.ArgumentParser(
        description="Поиск некорректных подписей (с точкой в конце) в PDF документах согласно ГОСТ."
    )
    parser.add_argument(
        "path", 
        nargs='?', 
        help="Путь к PDF файлу для проверки."
    )
    
    args = parser.parse_args()
    file_path = args.path

    # Если путь не передан аргументом, запрашиваем его у пользователя
    if not file_path:
        print("=== PDF Validator (ГОСТ Подписи) ===")
        file_path = input("Введите путь к PDF файлу: ").strip()
        # Удаляем кавычки, если пользователь скопировал путь как "C:\Path\..."
        file_path = file_path.strip('"').strip("'")

    # Валидация существования файла
    if not os.path.exists(file_path):
        print(f"\n[Ошибка] Файл не найден: {file_path}")
        sys.exit(1)
        
    if not os.path.isfile(file_path):
        print(f"\n[Ошибка] Указанный путь не является файлом.")
        sys.exit(1)
        
    if not file_path.lower().endswith('.pdf'):
        print(f"\n[Предупреждение] Файл не имеет расширения .pdf, но попытка чтения будет выполнена.")

    print(f"\nАнализ файла: {os.path.basename(file_path)}...")
    print("-" * 60)

    # Запуск анализа
    errors = find_incorrect_captions(file_path)

    # Вывод результатов
    if not errors:
        print("\n[УСПЕХ] Некорректных подписей не найдено.")
        print("Все подписи к рисункам, таблицам и листингам соответствуют правилу отсутствия точки в конце.")
    else:
        print(f"\n[НАЙДЕНО ОШИБОК] Обнаружено некорректных подписей: {len(errors)}")
        print("Список нарушений (точка в конце названия):")
        print("=" * 80)
        print(f"{'Стр.':<6} | {'Текст подписи'}")
        print("-" * 80)
        
        for page, full_text, _ in errors:
            # Замена переносов строк на пробелы для красивого вывода в консоль
            clean_text = full_text.replace('\n', ' ')
            # Обрезка слишком длинных строк
            if len(clean_text) > 70:
                clean_text = clean_text[:67] + "..."
            
            print(f"{page:<6} | {clean_text}")
        print("=" * 80)

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nПрограмма остановлена пользователем.")
        sys.exit(0)