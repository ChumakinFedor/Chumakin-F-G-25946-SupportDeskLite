# Автоматическое покрытие

Apple Clang 21, macOS arm64. Учитывается весь собственный исполняемый C++, в том числе заголовки и `main.cpp` (19/19 строк). Сторонние, тестовые и сгенерированные файлы исключены. Команды рассчитаны на zsh и выполняются из корня проекта. [Настройка Qt](../README.md#сборка-и-тесты)

| Компонент | Строки | Функции | Ветви |
|---|---:|---:|---:|
| Модель и стратегии | 74/74 | 15/15 | 58/58 |
| Backend | 130/132 | 14/14 | 34/36 |
| GUI и запуск | 236/243 | 21/21 | 48/54 |
| **Итого** | **440/449 (98,00%)** | **50/50 (100%)** | **140/148 (94,59%)** |

Пропуски и попытки воспроизведения

- [ticket_service.cpp:28–30](../core/ticket_service.cpp#L28), `next_row`: ошибки записи при `query_only` и чтения после `DROP TABLE` возникают на `exec` и `prepare`. Для пропуска нужен отдельный сбой драйвера при продвижении уже открытого результата.
- [main_window.cpp:140–145](../gui/main_window.cpp#L140), `selected_ticket`: выбор нескольких строк проверен. Строку без записи штатно получить нельзя, поскольку таблица заполняется из того же списка.
- [main_window.cpp:154](../gui/main_window.cpp#L154), `agent_label`: назначенные и неназначенные заявки проверены. Резервный вывод ID требует отсутствующего исполнителя, внешний ключ и операции Lite такое состояние не создают.
- [main_window.cpp:178–180, 190–192, 225](../gui/main_window.cpp#L178), `open_ticket`, `assign_ticket`, `change_status`: при пустом выборе после обновления кнопки выключены. Обход блокировки вызвал бы обработчик вне пользовательского сценария.
- [main_window.cpp:216–218](../gui/main_window.cpp#L216), `assign_ticket`: отсутствие кандидатов проверено и перехватывается до диалога. Этот отказ требует исчезновения кандидатов между показом диалога и запросом. Удаление и смена специализации вне объёма Lite.

## Как повторить замер

```sh
cmake -S . -B build/cov -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fprofile-instr-generate -fcoverage-mapping"
cmake --build build/cov
profiles=$(mktemp -d "$PWD/build/cov/profiles.XXXXXX")
LLVM_PROFILE_FILE="$profiles/%m-%p.profraw" ctest --test-dir build/cov --output-on-failure
xcrun llvm-profdata merge -sparse "$profiles"/*.profraw -o "$profiles/merged.profdata"
xcrun llvm-cov report build/cov/tests/lite_tests -object build/cov/tests/lite_startup_probe -object build/cov/tests/lite_gui_tests -instr-profile="$profiles/merged.profdata" model/*.{cpp,h} core/*.{cpp,h} gui/*.{cpp,h}
```
