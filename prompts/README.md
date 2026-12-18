# prompts/ — запросы к LLM (режимы 4 и 5)

Заготовка патча 0.0.35. **Выключена:** пока в `config/game_config.json` стоит `llm_check.enabled: false`, приложение эти файлы не читает и к LLM не обращается. Модуль `src/modes/llm/llm_check.*` в приложение не подключён (библиотека `p36_llm` собирается только для тестов).

## Формат файла

| Поле | Что это |
|---|---|
| `prompt_id` | id запроса; совпадает с именем файла и уходит в `LlmRequest.prompt_id` |
| `version` | версия текста; повышать при каждой правке |
| `mode` | 4 или 5 |
| `truncation_marker` | дописывается к полю, обрезанному по лимиту |
| `system` | инструкция модели, массив строк (склеивается через перевод строки) |
| `user` | шаблон сообщения, массив строк; `{{поле}}` — подстановка |

Поля подстановки:

- режим 4: `situation`, `goal`, `prepared_analysis`, `reference_solution`, `reference_explanation`, `user_solution`, `user_text`;
- режим 5: `situation`, `goal`, `briefing`, `prepared_analysis`, `user_analysis`, `user_elements`, `user_plan`;
- оба: `criteria` (id критериев из `config.scoring.mode*_weights`), `scale_min`, `scale_max`.

Неизвестное поле в шаблоне — ошибка `BadPrompt`, запрос не отправляется.

## Ответ модели

Только JSON. `criteria` — объект, где ключ — id критерия, значение — `{score, explanation}`. Обязательны все критерии из весов режима. `plan_matches_strategy` в режиме 5 обязателен, в режиме 4 может быть `null` (W-05). В режиме 5 обязательны отдельные отзывы `analysis_feedback`, `elements_feedback`, `plan_feedback`. Общий балл считает приложение по весам из конфига, а не модель; «соответствие плана стратегии» в него не входит.

## Экономия токенов

Лимиты — в `config.llm_check`: каждое поле игрока обрезается до `max_user_field_chars`, подготовленные поля — до `max_context_field_chars`; если весь запрос длиннее `max_request_chars`, он не отправляется. Ответ длиннее `max_response_chars` считается ошибкой формата. Потолок ответа модели — `max_output_tokens`. В режиме 5 три части уходят **одним** запросом.
