import argparse
import PyPDF2
import re
import os

def find_incorrect_captions(pdf_path):
    """
    Находит некорректные подписи к иллюстративным элементам в PDF-файле.
    Некорректной считается подпись, название которой заканчивается на точку.
    
    Args:
        pdf_path (str): Путь к PDF-файлу.
        
    Returns:
        list: Список кортежей (номер_страницы, полная_подпись, название_подписи).
    """
    # Регулярное выражение для поиска подписей
    pattern = r'(Рис(?:унок|\.?)|Таблица|Табл\.?|Листинг|Лист\.?)\s*(\d+\.?\d*)\s*[-–—]\s*(.+?)([.]?)$'

    incorrect_captions = []

    with open(pdf_path, 'rb') as file:
        try:
            reader = PyPDF2.PdfReader(file)
        except PyPDF2.errors.PdfReadError:
            raise ValueError("Файл поврежден или не является PDF.")

        for page_num, page in enumerate(reader.pages, start=1):
            text = page.extract_text()

            # Разбиваем текст на строки
            lines = text.splitlines()

            for line in lines:
                # Игнорируем регистр
                match = re.search(pattern, line.strip(), re.IGNORECASE)
                if match:
                    full_caption = match.group(0)
                    title = match.group(3).strip()
                    ending_dot = match.group(4)

                    if ending_dot:
                        # Некорректная подпись — заканчивается на точку
                        incorrect_captions.append((page_num, full_caption, title))

    return incorrect_captions


def main():
    """
    Главная функция приложения.
    Обрабатывает аргументы командной строки, вызывает функцию поиска и выводит результаты.
    """
    parser = argparse.ArgumentParser(
        description="Поиск некорректных подписей к иллюстрациям в PDF (по ГОСТ: без точки в конце)."
    )
    parser.add_argument(
        '-f', '--file',
        help='Путь к PDF-файлу для анализа. Если не указан, будет запрошен ввод.',
        default=None
    )

    args = parser.parse_args()

    pdf_path = args.file

    if not pdf_path:
        pdf_path = input("Введите путь к PDF-файлу: ").strip().strip('"\'')
    
    # Проверяем, существует ли файл
    if not os.path.isfile(pdf_path):
        print(f"Ошибка: файл '{pdf_path}' не найден.")
        return

    # Проверяем, является ли файл PDF
    if not pdf_path.lower().endswith('.pdf'):
        print(f"Ошибка: файл '{pdf_path}' не является PDF.")
        return
    
    print(f"Обработка файла {pdf_path}...")

    try:
        results = find_incorrect_captions(pdf_path)
    except ValueError as e:
        print(f"Ошибка при чтении PDF: {e}")
        return
    except Exception as e:
        print(f"Неизвестная ошибка: {e}")
        return

    if results:
        print(f"\nНайдено некорректных подписей: {len(results)}\n")
        for page, caption, title in results:
            print(f"Стр. {page}: '{caption}' -> Название: '{title}'")
    else:
        print("\nНекорректных подписей не найдено.")


if __name__ == '__main__':
    main()