# IncludeHierarchyRGR

Програма на **C++20 (WinAPI, ООП)** для автоматичної побудови та візуалізації `#include`-ієрархій файлів сторонніх проєктів C++ (РГР, Варіант 6).

## Основні можливості
- Рекурсивне сканування директорій стороннього C++-проєкту (`.h`, `.hpp`, `.hxx`, `.c`, `.cpp`, `.cxx`).
- Парсинг директив `#include "..."` та `#include <...>` з ігноруванням однорядкових (`//`) і багаторядкових (`/* ... */`) коментарів.
- Побудова орієнтованого графа залежностей та зворотних зв’язків (`Included By`).
- Автоматичне виявлення циклічних залежностей (`[CYCLE]`) та обчислення максимальної глибини ієрархії за допомогою DFS.
- Інтерактивне дерево `TreeView` у WinAPI з фільтрацією системних заголовків та циклів.
- Експорт результатів у:
  - текстове дерево (`.txt`),
  - Graphviz (`.dot`),
  - інтерактивний HTML/SVG-звіт (`.html`).

## Архітектура (ООП-модулі)
- `include_model.h / .cpp` — `IncludeDirective`, `SourceFileNode`, `IncludeGraph`, `ProjectStats`
- `include_parser.h / .cpp` — `IncludeParser`
- `project_scanner.h / .cpp` — `ProjectScanner`
- `hierarchy_exporter.h / .cpp` — `IHierarchyExporter`, `TextTreeExporter`, `DotExporter`, `HtmlReportExporter`
- `tree_view.h / .cpp` — `HierarchyTreeView`
- `main_window.h / .cpp` — `MainWindow`
- `IncludeHierarchyRGR.cpp` — точка входу `wWinMain`

## Збірка
Відкрийте `IncludeHierarchyRGR.slnx` у **Visual Studio** (конфігурація `Debug` або `Release`, платформа `x64` або `Win32`) та натисніть **F5**.
