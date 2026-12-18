# Проект 36 — контракты между модулями

**Автор:** architect. **Статус:** черновик, ждёт утверждения автором проекта.
**Опирается на:** `docs/project36.md` (спецификация), `docs/decisions.md`, `CLAUDE.md`, `data/schemas/*.json`, `config/game_config.json`.

Документ задаёт интерфейсы, а не реализацию. Сигнатуры ниже — эскизы на C++17, чтобы зафиксировать состав данных и операций; точные имена и способ передачи (ссылки, `std::expected`/свой `Result`) уточняет владелец модуля, не меняя смысла.

Пометки:
- **[ДОПУЩЕНИЕ A-nn]** — решение architect, которого нет в документах. Не требование; список в разделе 11 для утверждения автором.
- **[Q-nn]** — открытый вопрос из `docs/decisions.md`, раздел 3. Значение берётся только из конфига.
- **[W-nn]** — новый вопрос, записанный в `docs/decisions.md`, раздел 5.

---

## 1. Модули, папки и зависимости

| Модуль | Папка | Владелец | Зависит от |
|---|---|---|---|
| core | `src/core/` | core-dev | ни от чего (только стандартная библиотека и JSON-библиотека) |
| constructor | `src/constructor/` | constructor-engine | core (только `core/model`) |
| modes/learning | `src/modes/learning/` | learning-dev | core |
| modes/strategies | `src/modes/strategies/` | strategies-dev | core, constructor |
| modes/llm | `src/modes/llm/`, `prompts/` | llm-modes-dev | core, constructor |
| shell | `src/shell/` | learning-dev | core, все modes |
| app (точка входа) | `src/app/` | learning-dev **[ДОПУЩЕНИЕ A-01]** | shell, core |
| tests, tools | `tests/`, `tools/` | tester | всё (только чтение) |
| данные | `data/`, `lang/` | content-author | — |
| конфиг | `config/` | автор проекта (правка значений), content-author по поручению **[ДОПУЩЕНИЕ A-02]** | — |

Правила:
- Зависимости только вниз: shell → modes → constructor → core. Режимы не зависят друг от друга.
- core и constructor не знают о UI-фреймворке. Вся логика, которую проверяет tester, лежит в коде без UI.
- Подпапки core: `model/` (структуры данных), `content/` (загрузка баз), `lang/`, `config/`, `progress/`, `userdata/` (4.1–4.3), `ext/` (точки расширения), `log/`.
- Пространство имён: `p36::core`, `p36::constructor`, `p36::modes::...`, `p36::shell` **[ДОПУЩЕНИЕ A-03]**.

---

## 2. Базовые типы (core/model)

```cpp
using StratagemId = int;                 // 1..36, common.schema.json#stratagemId
using SituationId = std::string;         // "sit_*"
using StrategyId  = std::string;         // "str_*"
using UserConstructionId = std::string;  // "uc_*"  [ДОПУЩЕНИЕ A-04]
using LangKey     = std::string;         // "a.b.c", ключ в lang/*.json
using FeatureId   = std::string;         // ключ из config.token_costs, напр. "mode4_feedback"
```

Текст для пользователя в моделях официальных баз — только `LangKey`. Исключение: `hanzi`, `pinyin` (D-03, ПРЕДЛОЖЕНО). Пользовательский текст (4.1–4.3, ответы LLM) хранится строкой: он не локализуется.

---

## 3. Модели официальных баз (только чтение)

Поля повторяют схемы `data/schemas/`. Схема — источник правды; при расхождении правится этот раздел.

```cpp
struct Difference { StratagemId stratagem_id; LangKey text_key; };

struct Stratagem {                       // база №1, stratagem.schema.json
  StratagemId id; std::string hanzi, pinyin;
  LangKey name_key, essence_key, mechanism_key;
  std::vector<Difference> differences;
  std::vector<SituationId> example_situation_ids;
  bool verified;
};

struct Confusable { StratagemId stratagem_id; LangKey explanation_key; };
struct RecognitionData {                 // режим 2
  StratagemId primary; std::vector<StratagemId> additional;
  LangKey explanation_key; std::vector<Confusable> confusable;
};
struct Task32Data {                      // режим 3.2
  LangKey task_key; Construction reference_solution;
  LangKey correct_explanation_key, incorrect_breakdown_key;
};
struct Briefing {                        // режим 5, все поля необязательны
  std::optional<LangKey> role_key, participants_key, objects_key,
                         resources_key, circumstances_key, constraints_key;
};
enum class SituationMode { Recognition /*"2"*/, Task32 /*"3.2"*/, Practice /*"4"*/, Analyst /*"5"*/ };

struct Situation {                       // база №2, situation.schema.json
  SituationId id; LangKey title_key, text_key;
  std::set<SituationMode> modes;
  std::optional<Briefing> briefing;
  std::optional<LangKey> goal_key, prepared_analysis_key;
  std::optional<RecognitionData> recognition;
  std::optional<Task32Data> task_3_2;
  std::vector<StratagemId> illustrates_stratagem_ids;
  std::vector<StrategyId>  illustrates_strategy_ids;
  bool verified;
};

struct Strategy {                        // база №3, strategy.schema.json
  StrategyId id; LangKey name_key, description_key;
  Construction construction;
  std::vector<SituationId> example_situation_ids;
  bool verified;
};
```

### 3.1. ContentRepository (core/content)

```cpp
class ContentRepository {                // загружается один раз при старте, дальше неизменяем
public:
  const std::vector<Stratagem>& stratagems() const;   // сортировка по id
  const Stratagem* stratagem(StratagemId) const;      // nullptr, если нет
  const Situation* situation(const SituationId&) const;
  const Strategy*  strategy(const StrategyId&) const;
  std::vector<const Situation*> situationsFor(SituationMode) const;
  std::vector<const Strategy*>  strategies() const;
};
```

- Мутирующих методов нет. Пользовательские данные сюда не попадают ни при каких условиях (раздел 12 спецификации, D-08).
- Ошибки данных (битая ссылка, неизвестный ключ, запись не по схеме) не роняют приложение: запись пропускается или ссылка игнорируется, событие пишется в лог (`core/log`). Полную проверку делает `tools/validate_data.py` до сборки.
- Поле `verified` загружается, но в 1.0.0 не влияет на показ **[ДОПУЩЕНИЕ A-05]**.

---

## 4. Конструкция (общая модель, core/model)

Дерево по `common.schema.json#construction`.

```cpp
enum class NodeType { Stratagem, Strategy, Sequence, Parallel };

struct Node {
  NodeType type;
  StratagemId stratagem_id = 0;      // только для Stratagem
  StrategyId  strategy_id;           // только для Strategy
  std::vector<Node> items;           // только для Sequence/Parallel, size() >= 2
};
using Construction = Node;
using NodePath = std::vector<std::size_t>;  // индексы от корня; {} — корень
```

Инварианты (проверяет `constructor::validate`):
1. `Sequence` и `Parallel` содержат не меньше двух элементов.
2. Лист `Strategy` ссылается на официальную стратегию из базы №3 (ссылки на личные конструкции 4.3 в дереве нет, см. 5.3).
3. Порядок `items` в `Sequence` значим. Значим ли он в `Parallel` — вопрос сверки (W-01), сама модель порядок хранит.

Сериализация в JSON — ровно по схеме (`{"type":"stratagem","id":36}` и т. д.). Один сериализатор на всё приложение лежит в `core/model` **[ДОПУЩЕНИЕ A-06]**.

---

## 5. Конструктор (src/constructor)

Общий модуль режимов 3.1, 3.2, 4 и 5 (D-06, ПРЕДЛОЖЕНО). Режимной логики не содержит.

### 5.1. Операции над деревом

Все операции — чистые функции: принимают дерево, возвращают новое дерево или ошибку. Исходное дерево не меняется.

```cpp
enum class EditError { InvalidPath, WouldBreakInvariant, NotAvailable, UnknownReference };
template<class T> using Result = /* T или EditError */;

// Пустой редактор = std::optional<Construction> без значения.
Result<Construction> insert(const std::optional<Construction>&, const NodePath& parent,
                            std::size_t index, const Node& element, NodeType linkIfLeaf);
Result<std::optional<Construction>> remove(const Construction&, const NodePath&);
Result<Construction> move(const Construction&, const NodePath& from,
                          const NodePath& toParent, std::size_t toIndex);
Result<Construction> group(const Construction&, const NodePath& parent,
                           std::size_t first, std::size_t count, NodeType blockType);
Result<Construction> ungroup(const Construction&, const NodePath& block);
Result<Construction> setBlockType(const Construction&, const NodePath& block, NodeType);
Result<Construction> expandStrategy(const Construction&, const NodePath& leaf,
                                    const ContentRepository&);  // лист Strategy → копия её дерева
ValidationReport validate(const Construction&, const ContentRepository&);
```

Покрывают п. 4.3.3 спецификации:
- начать с отдельных стратагем, добавить стратагему, стратегию или несколько стратегий — `insert`;
- вставка в любую позицию, включая середину — `insert` с `index`;
- смена порядка — `move`;
- последовательность / параллельность — `group`, `setBlockType`;
- параллельный блок переносится целиком — `move` по пути блока переносит поддерево без изменения;
- изменение официальной стратегии (например, параллельное → последовательное) — `expandStrategy` + правки: результат — новое дерево; запись базы №3 не трогается, потому что `ContentRepository` неизменяем.

Поведение при нарушении инварианта 1: если после `remove`/`move` в блоке остаётся один элемент, блок заменяется этим элементом **[ДОПУЩЕНИЕ A-07]** (альтернатива — запрет операции). `insert` в лист создаёт вокруг него блок типа `linkIfLeaf`.

### 5.2. Доступность элементов

```cpp
struct Availability {                 // строит core из прогресса
  std::set<StratagemId> stratagems;   // отмеченные «Изучено»
  std::set<StrategyId>  strategies;   // открытые
};
bool isAvailable(const Node& element, const Availability&);
```

Конструктор отказывает (`NotAvailable`) во вставке недоступного элемента. Режим может передать другой `Availability`, если спецификация для него «предусматривает иное» (п. 7.3). Стратегия внутри дерева в виде листа `Strategy` доступна, если открыта она сама; её состав отдельно не проверяется **[ДОПУЩЕНИЕ A-08]**.

### 5.3. Личные конструкции как элементы

Режим 4 разрешает использовать «собственные комбинации». В схеме нет узла-ссылки на конструкцию 4.3, поэтому личная конструкция вставляется **копией поддерева**, а не ссылкой **[ДОПУЩЕНИЕ A-09]**. Следствие: правка личной конструкции позже не меняет уже собранные решения.

### 5.4. Сверка с базой №3

```cpp
class MatchPolicy {                   // правило «что считать совпадением» — в одном месте
public:
  virtual ~MatchPolicy() = default;
  virtual bool equivalent(const Construction& a, const Construction& b,
                          const ContentRepository&) const = 0;
};
struct MatchResult { std::vector<StrategyId> matches; };   // пусто — «не описано», не «невозможно»

MatchResult findStrategies(const Construction&, const ContentRepository&, const MatchPolicy&);
bool matchesReference(const Construction& user, const Construction& reference,
                      const ContentRepository&, const MatchPolicy&);   // режим 3.2
```

- `findStrategies` сравнивает конструкцию только с записями базы №3. Перебор или генерация комбинаций запрещены.
- Правило эквивалентности открыто (W-01): значим ли порядок внутри `Parallel`; равна ли стратегия-лист её развёрнутому составу; схлопываются ли вложенные однотипные блоки (`Sequence` внутри `Sequence`); учитываются ли повторы. Каждый пункт — отдельный флаг политики. Значения флагов предлагается держать в конфиге, раздел `construction_match` (сейчас его нет, нужно добавить по решению автора). Временная политика по умолчанию: порядок в `Parallel` не значим, вложенные однотипные блоки схлопываются, стратегия-лист не разворачивается, повторы значимы **[ДОПУЩЕНИЕ A-10]**.
- Сообщение пользователю при пустом результате — нейтральное (ключ в `lang/`), без слов «невозможно» / «неверно».

---

## 6. Язык и конфиг (core/lang, core/config)

```cpp
class Localizer {
public:
  void setLanguage(const std::string& code);         // "ru_ru"; по умолчанию config.default_language
  std::string tr(const LangKey&) const;               // выбранный язык → ru_ru → сам ключ + запись в лог (D-02)
  bool isTodo(const LangKey&) const;                  // значение "TODO" — для отладки и валидатора
};
```

- Подстановка параметров (`%1`, `{n}`) в 1.0.0 не нужна; если понадобится — формат согласуется отдельно **[ДОПУЩЕНИЕ A-11]**.

```cpp
struct GameConfig {                   // типизированное отражение config/game_config.json
  std::string default_language;
  struct { int min_studied_stratagems; bool require_first_strategy_found_in_3_1; } unlock;   // Q-01
  struct { std::string recommended_direction; StratagemId first_stratagem; } study_order;
  struct { int mode4_warning_chars, mode4_hard_limit_chars; } text_limits;
  std::map<FeatureId, int> token_costs;                                                    // Q-04, Q-07
  struct { int scale_min, scale_max; std::map<std::string,double> mode4_weights, mode5_weights;
           bool plan_matches_strategy_affects_total; } scoring;                            // Q-05
  struct { std::string mode3_2_order; bool mode3_2_allow_repeats; } task_selection;         // Q-06
  struct { bool mode3_2_partially_correct, mode4_hints_before_submit;
           int mode4_attempts_per_task; std::string mode6; bool google_auth, sync; } v1_limits;
};
GameConfig loadConfig(const std::filesystem::path&);
```

- Поля `_note`, `_status` игнорируются.
- Нет ключа или неверный тип — ошибка при запуске с понятным сообщением. Значений по умолчанию в коде нет, иначе они станут «магическими числами» **[ДОПУЩЕНИЕ A-12]**.
- Новый параметр добавляется сначала в конфиг и в этот раздел, потом в код.

---

## 7. Прогресс и разблокировки (core/progress)

```cpp
enum class Verdict { Correct, PartiallyCorrect, Incorrect };

struct Progress {
  int schema_version;
  std::string profile_id;                          // "local" до появления авторизации, см. 9
  std::set<StratagemId> studied;                   // кнопка «Изучено», режим 1
  std::set<StrategyId>  opened_strategies;
  bool first_strategy_found_in_3_1 = false;
  std::map<SituationId, Verdict> mode2_last;       // только последний результат (п. 4.2)
  std::set<std::string> unlocked_sections;         // "practice", "game" — см. ниже
};

class ProgressService {
public:
  const Progress& get() const;
  void markStudied(StratagemId);
  void onStrategyFound(const StrategyId&, FoundIn where);   // FoundIn::Mode31 | Mode32 | ...
  void setMode2Result(const SituationId&, Verdict);
  Availability availability() const;
  struct Mode2Stats { int correct, partial, incorrect; };
  Mode2Stats mode2Stats() const;                  // считается по mode2_last
  bool isUnlocked(Section) const;                 // Section::Learning всегда true
};
```

- «Учебная позиция» режима 2 = ситуация (`SituationId`) **[ДОПУЩЕНИЕ A-13]**.
- Стратегия становится «открытой», когда пользователь нашёл её сверкой в 3.1 (простой выбор или сложный конструктор). Только находка в 3.1 ставит `first_strategy_found_in_3_1` **[ДОПУЩЕНИЕ A-14]**; что ещё открывает стратегию, не определено (W-03).
- Снять отметку «Изучено» нельзя: в спецификации такого действия нет **[ДОПУЩЕНИЕ A-15]** (W-04).
- Разблокировка «Практики» и «Игры» (п. 3.1, Q-01): проверяется после каждого `markStudied` и `onStrategyFound` по `config.unlock`. Открываются одновременно. Когда условие выполнено, секции записываются в `unlocked_sections` и дальше не закрываются, даже если порог в конфиге позже поднимут **[ДОПУЩЕНИЕ A-16]**.
- Рекомендуемый порядок 36 → 35 → … — подсказка из `config.study_order`, не ограничение.

---

## 8. Результаты проверки

### 8.1. Режим 2 (без LLM)

```cpp
struct RecognitionAnswer { StratagemId primary; std::vector<StratagemId> additional; };
struct RecognitionCheck {
  Verdict verdict;
  LangKey explanation_key;
  std::vector<Confusable> relevant_confusables;   // те, что пользователь выбрал ошибочно
};
RecognitionCheck checkRecognition(const RecognitionAnswer&, const RecognitionData&);
```

Правило «частично правильно» в спецификации не задано (W-02). Функция живёт в `src/modes/learning/` и реализуется после решения; до решения — только сигнатура.

### 8.2. Режим 3.2

```cpp
struct Task32Check {
  Verdict verdict;                       // в 1.0.0 только Correct | Incorrect
  LangKey explanation_key;               // correct_explanation_key или incorrect_breakdown_key
  Construction reference_solution;       // для подробного разбора при Incorrect
};
```

- `verdict` = `matchesReference(...)` с той же `MatchPolicy`, что и сверка 3.1 (W-01).
- `PartiallyCorrect` есть в типе, но выдаётся только если `config.v1_limits.mode3_2_partially_correct == true`; в 1.0.0 это `false`.
- Результат 3.2 не сохраняется (п. 4.3.4). Выбор следующей задачи — по `config.task_selection` (Q-06).

### 8.3. Режимы 4 и 5 (LLM)

```cpp
struct CriterionScore {
  std::string criterion_id;   // ключ из config.scoring.mode4_weights / mode5_weights
  int score;                  // в шкале config.scoring.scale_min..scale_max
  std::string explanation;    // текст LLM
};
struct ScoredCheck {
  int total;                                        // взвешенное по config.scoring (Q-05)
  std::vector<CriterionScore> criteria;
  std::optional<CriterionScore> plan_matches_strategy;  // отдельно, в total не входит
  std::string feedback;                             // разбор наставника
  // режим 5: отзывы по трём частям раздельно
  std::optional<std::string> analysis_feedback, elements_feedback, plan_feedback;
};

struct Mode4Submission { SituationId situation; Construction solution; std::optional<std::string> text; };
struct Mode5Submission { SituationId situation; std::string analysis;
                         Construction elements; std::string plan; };
```

- Подсчёт `total` — одна функция в `src/modes/llm/` по весам из конфига; формула временная (Q-05).
- В режиме 5 все три части уходят в **один** запрос к `LlmProvider`; ответ разбирается в раздельные оценки (раздел 12 спецификации).
- Ответ LLM разбирается как структура (рекомендуемый формат — JSON по схеме в `prompts/`). Неверный формат или недоступность → `LlmError`, введённое пользователем не теряется.
- В режиме 4 нет поля «план», а спецификация требует оценивать «соответствие плана выбранной стратегии» (W-05). Пока поле `plan_matches_strategy` для режима 4 необязательно.
- Лимиты текста: режим 4 — из `config.text_limits`; для режима 5 лимитов нет в документах (W-06).

---

## 9. Локальные данные пользователя (core/userdata)

Хранятся отдельно от `data/`. Официальные базы приложение не меняет.

```cpp
struct AnalyticsRecord {             // 4.1
  std::string id; int mode;          // 4 или 5
  SituationId situation; std::string submitted_at;   // ISO 8601, UTC
  std::variant<Mode4Submission, Mode5Submission> submission;
  ScoredCheck result;
};
struct UserSituation {               // 4.2 — задел для режима 6, в 1.0.0 только модель и хранилище
  std::string id; std::string title, text;            // текст пользователя, не ключи
  std::optional<std::string> goal;
};
struct UserConstruction {            // 4.3
  UserConstructionId id; std::string name, description;
  Construction construction;
  std::optional<StrategyId> derived_from;   // если получена изменением официальной стратегии
  std::string created_at, updated_at;
};

class UserDataStore {                // интерфейс; реализация по умолчанию — JSON-файлы
public:
  virtual ~UserDataStore() = default;
  virtual Progress loadProgress() = 0;               virtual void saveProgress(const Progress&) = 0;
  virtual std::vector<AnalyticsRecord> analytics() = 0;   virtual void addAnalytics(const AnalyticsRecord&) = 0;
  virtual std::vector<UserSituation> userSituations() = 0; virtual void saveUserSituation(const UserSituation&) = 0;
  virtual std::vector<UserConstruction> constructions() = 0;
  virtual void saveConstruction(const UserConstruction&) = 0;
  virtual void deleteConstruction(const UserConstructionId&) = 0;
};
```

Формат хранения **[ДОПУЩЕНИЕ A-17]**:
```
<папка данных пользователя ОС>/project36/profiles/<profile_id>/
  progress.json  analytics.json  user_situations.json  user_constructions.json
```
- В каждом файле поле `schema_version` для будущих миграций.
- `profile_id = "local"`, пока нет `AuthProvider`. При будущем входе прогресс привязывается к идентификатору пользователя переименованием/копированием профиля, без смены формата (п. 8 спецификации).
- Запись атомарная (временный файл + переименование), чтобы сбой не портил прогресс.
- В 4.1 сохраняются результаты режимов 4 и 5 (каждая отправка) **[ДОПУЩЕНИЕ A-18]**; в спецификации сказано только «там, где предусмотрено режимом» (W-07). Результаты 3.2 не сохраняются; режим 2 хранит только последний результат в `Progress`.

---

## 10. Точки расширения (core/ext)

Реализации в 1.0.0 нет, кроме «пустых» (Null) вариантов, где они нужны для работы.

```cpp
struct LlmRequest { std::string prompt_id; std::string payload_json; };
struct LlmResponse { std::string content; };
enum class LlmError { Unavailable, Timeout, BadFormat, InsufficientTokens };
class LlmProvider {                  // Q-08: модель и требования к локальной LLM не выбраны
public:
  virtual ~LlmProvider() = default;
  virtual bool available() const = 0;
  virtual std::variant<LlmResponse, LlmError> complete(const LlmRequest&) = 0;  // блокирующий; вызывать не из UI-потока
};

struct UserIdentity { std::string user_id; std::string provider; };
class AuthProvider {                 // NullAuthProvider: всегда «не вошёл»
public:
  virtual ~AuthProvider() = default;
  virtual std::optional<UserIdentity> current() const = 0;
};

class SyncProvider {                 // NullSyncProvider: ничего не делает
public:
  virtual ~SyncProvider() = default;
  virtual void push(const std::string& profile_id) = 0;
  virtual void pull(const std::string& profile_id) = 0;
};

class TokenWallet {                  // Q-04, Q-07: стоимость из config.token_costs, сейчас всё 0
public:
  virtual ~TokenWallet() = default;
  virtual long balance() const = 0;
  virtual int  cost(const FeatureId&) const = 0;     // нет ключа → config.token_costs.default
  virtual bool canStart(const FeatureId&) const = 0;
  virtual void charge(const FeatureId&, bool allowNegative) = 0;  // режим 4: allowNegative = true (п. 5.1)
};
```

- Работа с карточками, базами и конструктором токены не тратит и `TokenWallet` не вызывает (п. 9).
- В 1.0.0 `TokenWallet` — простая реализация с балансом 0 и стоимостями из конфига (все 0), без начисления.
- Тексты запросов к LLM — в `prompts/` (по `prompt_id`), не в коде.

### 10.1. Режимы и заглушки

```cpp
enum class ModeStatus { Available, Locked, InDevelopment };
struct ModeDescriptor { std::string id; LangKey title_key; Section section; ModeStatus status; };
class ModeRegistry {                 // shell строит меню по реестру
public:
  void add(ModeDescriptor, std::function<std::unique_ptr<Screen>()> factory);
  std::vector<ModeDescriptor> forSection(Section) const;
};
```

- Режим 6 регистрируется со статусом `InDevelopment` (`config.v1_limits.mode6 == "stub"`), экран — плашка `ui.common.in_development`.
- Вторая кнопка «Практики» — тот же механизм (Q-02).
- Внутреннее меню «Игры» не определено (Q-03). Shell не придумывает его: до решения автора экран «Игры» не реализуется сверх пустого контейнера **[ДОПУЩЕНИЕ A-19]**.
- `Screen` — интерфейс экрана в shell; зависит от UI-фреймворка (раздел 12).

---

## 11. Сводка допущений architect (для утверждения)

| № | Допущение | Где |
|---|---|---|
| A-01 | Точка входа `src/app/` у learning-dev (владелец shell) | 1 |
| A-02 | Значения в `config/` меняет автор; content-author — по поручению | 1 |
| A-03 | Пространства имён `p36::...` | 1 |
| A-04 | Идентификаторы личных конструкций `uc_*` | 2 |
| A-05 | `verified` в 1.0.0 не влияет на показ записей | 3.1 |
| A-06 | Один JSON-сериализатор конструкции в `core/model` | 4 |
| A-07 | Блок из одного элемента после удаления/переноса заменяется этим элементом | 5.1 |
| A-08 | Доступность стратегии-листа проверяется по ней самой, без её состава | 5.2 |
| A-09 | Личная конструкция вставляется в решение копией, а не ссылкой | 5.3 |
| A-10 | Временная политика сверки (порядок в Parallel не важен, вложенные однотипные блоки схлопываются, стратегия не разворачивается, повторы важны) | 5.4 |
| A-11 | Подстановка параметров в строки `lang` в 1.0.0 не нужна | 6 |
| A-12 | Нет ключа в конфиге — ошибка при запуске, без значений по умолчанию в коде | 6 |
| A-13 | Учебная позиция режима 2 = ситуация | 7 |
| A-14 | Стратегия открывается находкой в 3.1 | 7 |
| A-15 | Отметку «Изучено» снять нельзя | 7 |
| A-16 | Открытые «Практика» и «Игра» больше не закрываются | 7 |
| A-17 | Хранение личных данных: JSON-файлы в папке профиля `local` | 9 |
| A-18 | В 4.1 сохраняется каждая отправка режимов 4 и 5 | 9 |
| A-19 | Экран «Игры» — пустой контейнер до решения Q-03 | 10.1 |

---

## 12. Сборка, тесты, UI — варианты (решение за автором)

### Система сборки

| Вариант | Плюсы | Минусы |
|---|---|---|
| **CMake** (+ vcpkg или Conan для зависимостей) | стандарт де-факто; поддержка во всех IDE; Qt, GoogleTest, Catch2 подключаются официально | громоздкий синтаксис |
| **Meson** | короткие и читаемые файлы, быстрый | меньше готовых пакетов и примеров; Qt-интеграция слабее |
| **Bazel** | воспроизводимые сборки, большие монорепо | избыточен для проекта такого размера, высокий порог входа |

### Фреймворк тестов

| Вариант | Плюсы | Минусы |
|---|---|---|
| **GoogleTest** | самый распространённый, моки (gMock), хорошая интеграция с CTest | многословнее, отдельная сборка библиотеки |
| **Catch2 v3** | короткий синтаксис, удобные «золотые» примеры через секции и генераторы | чуть медленнее компиляция |
| **doctest** | очень быстрая компиляция, один заголовок | меньше возможностей и сообщество |

### Также нужно решить (не входило в задачу, но влияет на shell)

- **UI-фреймворк:** Qt 6 (Widgets или QML), Dear ImGui, wxWidgets или другое. Зависит от целевых платформ (W-08).
- **JSON-библиотека для core:** nlohmann/json (проще) или RapidJSON / simdjson (быстрее). Для объёма баз проекта скорость не критична.
- **Валидатор данных:** `tools/validate_data.py` на Python (`jsonschema`) — уже предусмотрен порядком работ, на выбор C++-стека не влияет.

---

## 13. Кто что использует (кратко)

| Интерфейс | Реализует | Использует |
|---|---|---|
| `ContentRepository` | core-dev | все режимы, constructor (только чтение) |
| `Localizer`, `GameConfig` | core-dev | все |
| `ProgressService`, `Availability` | core-dev | shell (разблокировки), режимы 1–3, constructor (через `Availability`) |
| `UserDataStore` | core-dev | режим 3 (4.3), режимы 4–5 (4.1, 4.3) |
| операции конструктора, `MatchPolicy` | constructor-engine | режимы 3.1, 3.2, 4, 5 |
| `checkRecognition` | learning-dev | режим 2 |
| `ScoredCheck`, подсчёт `total` | llm-modes-dev | режимы 4, 5 |
| `LlmProvider`, `AuthProvider`, `SyncProvider`, `TokenWallet` | core-dev (интерфейсы + Null-варианты) | режимы 4–5, shell |
| `ModeRegistry` | learning-dev (shell) | shell, все режимы |
