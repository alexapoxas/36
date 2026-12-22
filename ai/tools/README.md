# Проверка наставника и подбор порогов

Модель не пишет текст. Она отвечает «да» или «нет» на короткие вопросы из `prompts/local_mentor.json`, а программа берёт уверенность: `ln(вероятность «да» / вероятность «нет»)`. Пороги этой уверенности лежат в `config/ai_config.json`, раздел `mentor`.

Пороги годятся только для той модели и тех вопросов, на которых подобраны. После замены модели, вопросов `ask_*` или размера сжатия их нужно подобрать заново.

```
cmake -S ai -B build-ai -DP36AI_BUILD_APP=OFF -DP36AI_BUILD_TESTS=ON
cmake --build build-ai --target mentor_eval
build-ai/mentor_eval ai/models/mentor.gguf ai/tools/cases/tune.json > tune.jsonl
build-ai/mentor_eval ai/models/mentor.gguf ai/tools/cases/check.json > check.jsonl
```

Одна строка ответа — один случай: `steps` (номер стратагемы и уверенность), `goal_v` (цель), `analysis_v` (анализ), `ms`, `tokens`.

- `cases/tune.json`: 24 плана, каждый для режимов 4 и 6. По ним подобраны `plan_step_min`, `plan_goal_min`, `plan_goal_min_free`.
- `cases/check.json`: 21 план и 10 анализов. Планы использованы только для контроля. По анализам подобраны `analysis_yes` и `analysis_no`.

Поле `expect` в планах — ожидаемый вывод («да», «частично», «нет»). Поле `lab` отмечает, какая стратагема в плане выполнена. Все случаи написал ИИ, человек их не проверял.
