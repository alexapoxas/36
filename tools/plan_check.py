#!/usr/bin/env python3
"""Бот-проверяющий «Проекта 36»: сверяет то, что сделано, с планом проекта и решениями.

Источники плана:
  docs/project36.md        — спецификация (источник правды);
  docs/alpha-decisions.md  — решения по альфе 1.0.0;
  docs/decisions.md        — принятые решения, открытые вопросы, вопросы из работы;
  docs/contracts.md        — интерфейсы между модулями;
  CLAUDE.md                — жёсткие правила для данных и кода.

Что проверяет: документы, базы, правила кода (нет текста в коде, ключи lang, конфиг без
«мёртвых» ключей), экраны и режимы 1–6, LLM-заготовку (выключена, не подключена), тесты.
Каждый пункт получает статус: реализовано / заготовка / не реализовано / расхождение / ждёт решения.

Запуск:
  python3 tools/plan_check.py                     — отчёт в консоль
  python3 tools/plan_check.py --out report.md     — отчёт в файл
  python3 tools/plan_check.py --run-tests         — дополнительно собрать и запустить тесты (нужны cmake и компилятор)
  python3 tools/plan_check.py --strict            — код выхода 1, если есть расхождения

Правила проверок — функции check_* ниже; добавлять новые по образцу. Скрипт ничего не меняет в проекте.
"""
import argparse
import datetime
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

OK, STUB, MISSING, DIFF, OPEN = "ok", "stub", "missing", "diff", "open"
LABEL = {
    OK: "✅ реализовано",
    STUB: "🧩 заготовка",
    MISSING: "❌ не реализовано",
    DIFF: "⚠️ расхождение",
    OPEN: "❓ ждёт решения",
}
ORDER = [DIFF, MISSING, OPEN, STUB, OK]

CYR = re.compile(r"[А-Яа-яЁё]")


class Report:
    def __init__(self):
        self.items = []  # (section, ref, title, status, detail)

    def add(self, section, ref, title, status, detail=""):
        self.items.append((section, ref, title, status, detail))


R = Report()
ROOT = pathlib.Path(".")


# ------------------------------------------------------------------ helpers

def path(rel):
    return ROOT / rel


def exists(rel):
    return path(rel).exists()


def text(rel):
    try:
        return path(rel).read_text(encoding="utf-8")
    except (OSError, UnicodeDecodeError):
        return ""


def load_json(rel):
    try:
        return json.loads(text(rel))
    except json.JSONDecodeError:
        return None


def files(pattern):
    return sorted(p for p in ROOT.glob(pattern) if p.is_file())


def rel(p):
    return p.relative_to(ROOT).as_posix()


def strip_comments(src):
    """Убирает комментарии // и /* */ (C++ и QML), не трогая строки."""
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if c in "\"'":
            j = i + 1
            while j < n and src[j] != c:
                j += 2 if src[j] == "\\" else 1
            out.append(src[i:j + 1])
            i = j + 1
        elif src.startswith("//", i):
            j = src.find("\n", i)
            i = n if j < 0 else j
        elif src.startswith("/*", i):
            j = src.find("*/", i + 2)
            seg = src[i:(n if j < 0 else j + 2)]
            out.append("\n" * seg.count("\n"))
            i = n if j < 0 else j + 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


STRING_LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def short(items, limit=6):
    items = list(items)
    s = ", ".join(items[:limit])
    return s + (f" и ещё {len(items) - limit}" if len(items) > limit else "")


def config():
    return load_json("config/game_config.json") or {}


# ------------------------------------------------------------------ A. Документы

def check_docs():
    sec = "Документы и решения"
    for f in ["docs/project36.md", "docs/decisions.md", "docs/alpha-decisions.md", "docs/contracts.md", "CLAUDE.md"]:
        if not exists(f):
            R.add(sec, "CLAUDE.md", f"Есть {f}", MISSING, "файла нет")

    conflicts = []
    for p in files("**/*"):
        if p.suffix not in {".md", ".json", ".cpp", ".h", ".qml", ".txt", ".cmake", ".py"} or ".git" in p.parts:
            continue
        if "third_party" in p.parts:
            continue
        try:
            t = p.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        if re.search(r"^(<{7} |={7}$|>{7} )", t, re.M):
            conflicts.append(rel(p))
    R.add(sec, "—", "Нет следов неразрешённого слияния (<<<<<<< / >>>>>>>)",
          DIFF if conflicts else OK, ("найдены в: " + short(conflicts)) if conflicts else "")

    # Открытые вопросы спецификации (раздел 11 → decisions.md, раздел 3)
    dec = text("docs/decisions.md")
    open_q = re.findall(r"^\| (Q-\d+) \| ([^|]+)\| ОТКРЫТ", dec, re.M)
    for qid, title in open_q:
        R.add(sec, "spec 11", f"{qid}: {title.strip()}", OPEN, "используется временное значение из конфига")

    # Вопросы из работы без ответа
    w = re.findall(r"^- \*\*(W-[A-Z0-9]+)\*\* (.*)$", dec, re.M)
    seen, unresolved = set(), []
    for wid, body in w:
        if wid in seen:
            continue
        seen.add(wid)
        if "РЕШЕНО" not in body:
            unresolved.append(wid)
    R.add(sec, "decisions 5", f"Вопросы из работы без ответа автора: {len(unresolved)}",
          OPEN if unresolved else OK, short(unresolved, 40))

    # contracts.md против схем: поля, которые убрали из схемы, но оставили в контракте
    schema = load_json("data/schemas/strategy.schema.json") or {}
    node = schema.get("items", schema) if isinstance(schema.get("items"), dict) else schema
    props = set((node.get("properties") or {}).keys())
    contr = text("docs/contracts.md")
    m = re.search(r"struct Strategy \{(.*?)\};", contr, re.S)
    if m and props:
        stale = [f for f in ("description_key", "example_situation_ids") if f in m.group(1) and f not in props]
        R.add(sec, "W-10", "docs/contracts.md: структура Strategy совпадает со схемой",
              DIFF if stale else OK,
              f"в контракте остались поля, убранные из схемы: {', '.join(stale)} (нужна правка architect)" if stale else "")


# ------------------------------------------------------------------ B. Базы

def check_data():
    sec = "Базы данных"
    validator = path("tools/validate_data.py")
    if validator.exists():
        r = subprocess.run([sys.executable, "-I", str(validator), str(ROOT)], capture_output=True, text=True)
        last = (r.stdout.strip().splitlines() or [""])[-1]
        R.add(sec, "decisions 4.2", "Данные проходят tools/validate_data.py (схемы, ключи lang, ссылки)",
              OK if r.returncode == 0 else DIFF, last)
    else:
        R.add(sec, "decisions 4.2", "Есть tools/validate_data.py", MISSING)

    st = load_json("data/stratagems.json") or []
    si = load_json("data/situations.json") or []
    sr = load_json("data/strategies.json") or []

    ids = sorted(s.get("id") for s in st)
    R.add(sec, "alpha 1", f"Альфа-база: 3 стратагемы — сейчас {len(st)} ({short(map(str, ids))})",
          OK if len(st) == 3 else DIFF,
          "в alpha-decisions указаны 36, 35, 34; по W-C7 в альфе стратагемы 1–3" if ids != [34, 35, 36] else "")

    modes = {}
    for s in si:
        for m in s.get("modes", []):
            modes[m] = modes.get(m, 0) + 1
    mode_txt = ", ".join(f"режим {k}: {v}" for k, v in sorted(modes.items()))
    R.add(sec, "alpha 1", f"Альфа-база: 9–10 ситуаций — сейчас {len(si)}",
          OK if 9 <= len(si) <= 10 else DIFF, mode_txt + "; часть ситуаций — примеры карточек (W-C2)")
    R.add(sec, "alpha 1", f"Альфа-база: 5 стратегий — сейчас {len(sr)}",
          OK if len(sr) == 5 else DIFF, short(s.get("id", "?") for s in sr))

    no_img = [str(s.get("id")) for s in st if not s.get("image_id")]
    R.add(sec, "alpha 1", "У каждой стратагемы есть иллюстрация (image_id)",
          DIFF if no_img else OK, ("без картинки: " + short(no_img)) if no_img else "пока заглушки из data/images/placeholders")

    many_ex = [str(s.get("id")) for s in st if len(s.get("example_situation_ids", [])) > 3]
    R.add(sec, "alpha 3", "В карточке стратагемы не больше 3 примеров",
          DIFF if many_ex else OK, ("больше трёх: " + short(many_ex)) if many_ex else "")

    verified = sum(1 for d in (st, si, sr) for x in d if x.get("verified") is True)
    total = len(st) + len(si) + len(sr)
    R.add(sec, "D-09", f"Записи проверены человеком (verified: true): {verified} из {total}",
          OK if verified == total else OPEN, "ставит только автор проекта")

    def need(mode, field, what):
        bad = [s.get("id") for s in si if mode in s.get("modes", []) and not s.get(field)]
        R.add(sec, what[0], what[1], DIFF if bad else OK, ("нет поля у: " + short(bad)) if bad else "")

    need("2", "recognition", ("spec 4.2", "Ситуации режима 2 содержат верные стратагемы и объяснение"))
    need("3.2", "task_3_2", ("spec 4.3.4", "Задачи 3.2 содержат эталонное решение"))
    need("4", "practice_4", ("alpha 6, W-C5", "Ситуации режима 4 содержат эталон"))
    need("4", "prepared_analysis_key", ("spec 5.1", "Ситуации режима 4 содержат заранее подготовленный анализ"))
    need("5", "prepared_analysis_key", ("spec 6.1", "Ситуации режима 5 содержат подготовленный анализ для проверки"))
    need("5", "briefing", ("spec 6.1", "Ситуации режима 5 содержат вводные данные (роль, участники, ресурсы…)"))

    if st:
        import itertools
        n = len(st)
        combos = sum(len(list(itertools.combinations(range(n), k))) for k in range(2, n + 1))
        R.add(sec, "spec 12", "Базы не сгенерированы перебором комбинаций",
              DIFF if combos >= 10 and len(sr) >= combos else OK,
              f"стратегий {len(sr)}, возможных сочетаний стратагем без порядка {combos}")


# ------------------------------------------------------------------ C. Правила кода

def check_code_rules():
    sec = "Правила для кода"
    lang = load_json("lang/ru_ru.json") or {}

    # 1. Нет текста для пользователя в коде
    ui_hits, service = [], 0
    for p in files("src/**/*.qml") + files("src/**/*.cpp") + files("src/**/*.h"):
        src = strip_comments(p.read_text(encoding="utf-8"))
        for ln, line in enumerate(src.splitlines(), 1):
            for lit in STRING_LIT.findall(line):
                if not CYR.search(lit):
                    continue
                if re.search(r"qInfo|qWarning|qCritical|qDebug|ConfigError|\.warn\(|throw|log", line):
                    service += 1
                else:
                    ui_hits.append(f"{rel(p)}:{ln}")
    R.add(sec, "D-02, CLAUDE.md", "Нет текста для игрока в коде (только ключи lang)",
          DIFF if ui_hits else OK,
          ("строки с кириллицей: " + short(ui_hits)) if ui_hits else
          f"служебных сообщений в журнал и ошибок конфигурации на русском: {service} (не для игрока)")

    # 2. Ключи lang, которые вызывает QML, существуют
    used = set()
    for p in files("src/**/*.qml") + files("src/**/*.cpp"):
        t = p.read_text(encoding="utf-8")
        used.update(re.findall(r'App\.t[fn]?\(\s*"([^"]+)"', t))
        used.update(re.findall(r'\bt\(\s*"(ui\.[^"]+)"', t))
        used.update(re.findall(r'QStringLiteral\("(ui\.[a-z0-9_.]+)"\)', t))
    missing = sorted(k for k in used if k not in lang and not any(x.startswith(k + ".") for x in lang)
                     and not k.endswith("."))
    R.add(sec, "D-02", f"Все ключи lang из экранов есть в lang/ru_ru.json ({len(used)} ключей)",
          DIFF if missing else OK, ("нет ключей: " + short(missing)) if missing else "")

    todo = sorted(k for k, v in lang.items() if isinstance(v, str) and v.strip() == "TODO")
    R.add(sec, "decisions 4.2", f"Строки lang заполнены (TODO: {len(todo)})",
          OPEN if todo else OK, short(todo))

    # 3. Терминология
    bad_terms = []
    for p in [path("lang/ru_ru.json")] + files("prompts/*.json") + files("src/**/*.qml"):
        if p.exists() and re.search(r"тактическ\w*\s+схем", p.read_text(encoding="utf-8"), re.I):
            bad_terms.append(rel(p))
    R.add(sec, "CLAUDE.md, термины", "Нет «тактических схем» про комбинации стратагем",
          DIFF if bad_terms else OK, short(bad_terms))

    # 4. Конфиг: каждый ключ кто-то читает (иначе число в конфиге ничего не меняет)
    cfg = config()
    code = "\n".join(p.read_text(encoding="utf-8") for p in files("src/**/*.cpp") + files("src/**/*.h") + files("src/**/*.qml"))
    dead = []

    def walk(obj, prefix):
        for k, v in obj.items():
            if k.startswith("_"):
                continue
            name = f"{prefix}{k}"
            if isinstance(v, dict):
                if prefix.endswith("weights.") or k.endswith("_weights") or k == "token_costs":
                    if f'"{k}"' not in code:
                        dead.append(name)
                    continue
                walk(v, name + ".")
            elif f'"{k}"' not in code:
                dead.append(name)

    walk(cfg, "")
    R.add(sec, "D-04", "Каждый ключ config/game_config.json читается кодом",
          DIFF if dead else OK, ("не читаются: " + short(dead, 10)) if dead else "")

    # 5. Пользовательские конструкции хранятся отдельно (4.3)
    writes_base = [rel(p) for p in files("src/**/*.cpp")
                   if re.search(r"write\w*\([^)]*(strategies|situations|stratagems)\.json", p.read_text(encoding="utf-8"))]
    separate = "user_constructions.json" in code
    R.add(sec, "D-08, spec 12", "Личные конструкции хранятся отдельно и не попадают в общую базу",
          OK if separate and not writes_base else DIFF,
          ("запись в базу из: " + short(writes_base)) if writes_base else "профиль игрока: user_constructions.json")


# ------------------------------------------------------------------ D. Экраны и режимы

def qml(name):
    hits = files(f"src/**/{name}")
    return hits[0] if hits else None


def qml_has(name, *needles):
    p = qml(name)
    if not p:
        return False
    t = p.read_text(encoding="utf-8")
    return all(n in t for n in needles)


def check_screens():
    sec = "Экраны и режимы (альфа)"
    cfg = config()
    app = text("src/app/appcontroller.cpp") + text("src/app/appcontroller.h")

    R.add(sec, "alpha 2", "Стартовый экран: «Начать», «Информация», «Настройки», версия",
          OK if qml_has("StartScreen.qml", "ui.start.version") else MISSING)
    R.add(sec, "alpha 2", "После «Начать»: Обучение, Практика, Игра", OK if qml("MainMenu.qml") else MISSING)

    u = cfg.get("unlock", {})
    want = {"recognition_min_studied": 1, "strategies_min_studied": 2,
            "practice_min_opened_strategies": 1, "game_min_completed_practices": 1}
    diff = [f"{k}={u.get(k)} (по решению {v})" for k, v in want.items() if u.get(k) != v]
    R.add(sec, "alpha 2", "Пороги доступа разделов как в alpha-decisions", DIFF if diff else OK, short(diff))

    R.add(sec, "spec 4.1, alpha 3", "Режим 1 «Изучение»: сетка карточек, карточка с примерами, отметка «Изучено» снимается",
          OK if qml("StudyView.qml") and qml("StratagemCardPage.qml") and "setStudied" in app else MISSING)

    learn_llm = [rel(p) for p in files("src/modes/learning/**/*")
                 if re.search(r"llm|Llm|LLM", strip_comments(p.read_text(encoding="utf-8")))]
    R.add(sec, "spec 12", "Режим 2 «Распознавание» не использует LLM",
          DIFF if learn_llm else OK, short(learn_llm))
    R.add(sec, "spec 4.2", "Режим 2: экран и логика проверки (recognition.cpp)",
          OK if qml("RecognitionView.qml") and exists("src/modes/learning/recognition.cpp") else MISSING)

    R.add(sec, "spec 4.3", "Режим 3: вкладки 3.1 и 3.2, конструктор, карточка стратегии",
          OK if all(qml(n) for n in ["ExploreView.qml", "TasksView.qml", "ConstructorPage.qml", "StrategyCardPage.qml"]) else MISSING)
    R.add(sec, "alpha 5", "Повтор стратагемы в конструкции запрещён",
          OK if cfg.get("constructor", {}).get("allow_repeated_stratagems") is False else DIFF)
    R.add(sec, "alpha 5", "Сравнение догадки о стратегии по ключевым словам (упрощённо, до 1.0.1)",
          OK if exists("src/modes/strategies/guess.cpp") else MISSING)

    lim = cfg.get("version_1_0_0_limits", {})
    tl = cfg.get("text_limits", {})
    R.add(sec, "spec 5.1", "Режим 4: одна попытка, без подсказок до отправки",
          OK if lim.get("mode4_attempts_per_task") == 1 and lim.get("mode4_hints_before_submit") is False else DIFF)
    R.add(sec, "spec 5.1", "Режим 4: лимиты текста 10 000 (предупреждение) и 25 000 (предел)",
          OK if tl.get("mode4_warning_chars") == 10000 and tl.get("mode4_hard_limit_chars") == 25000 else DIFF)
    R.add(sec, "alpha 6", "Режим 4: проверка по эталону без LLM", OK if "practice_4" in app and "matchesReference" in app else MISSING)
    R.add(sec, "spec 5", "Практика: вторая кнопка — заглушка (Q-02)",
          OK if qml_has("PracticeScreen.qml", "ui.practice.second_button") else MISSING)

    R.add(sec, "spec 6.1", "Режим 5: вводные, аналитика, элементы, план на одном экране", OK if qml("AnalystPage.qml") else MISSING)
    one_call = re.search(r"submitAnalyst\([^)]*analysis[^)]*model[^)]*plan", app, re.S)
    R.add(sec, "spec 12", "Режим 5: три части отправляются вместе", OK if one_call else DIFF)
    R.add(sec, "alpha 6", "Режим 5: проверка результата — в бете (в альфе только сохранение)", STUB)
    R.add(sec, "spec 5.1, 6.1", "«Соответствие плана стратегии» не входит в общий балл",
          OK if cfg.get("scoring", {}).get("plan_matches_strategy_affects_total") is False else DIFF)

    R.add(sec, "spec 6.2, D-07", "Режим 6 — заглушка «Находится в разработке»",
          OK if qml("InDevelopmentScreen.qml") and lim.get("mode6") == "stub" else DIFF)
    R.add(sec, "alpha 2", "Режимы 5–6 на отдельном экране от режимов 1–4", OK if qml("GameScreen.qml") else MISSING)
    R.add(sec, "spec 10", "Вход через Google и синхронизация выключены",
          OK if lim.get("google_auth") is False and lim.get("sync") is False else DIFF)
    R.add(sec, "spec 12", "Ответные действия участников не моделируются",
          DIFF if re.search(r"opponent|counter_?move|game_theory", text("src/app/appcontroller.cpp"), re.I) else OK)


# ------------------------------------------------------------------ E. LLM-заготовка

def check_llm():
    sec = "LLM-проверка (режимы 4–5)"
    cfg = config().get("llm_check")
    if cfg is None:
        R.add(sec, "0.0.35", "В конфиге есть раздел llm_check", MISSING)
        return
    R.add(sec, "0.0.35", "LLM-проверка выключена по умолчанию (llm_check.enabled = false)",
          OK if cfg.get("enabled") is False else DIFF, f"provider = {cfg.get('provider')}")
    app_cmake = text("src/app/app.cmake") + text("src/app/CMakeLists.txt")
    linked = "llm_check" in app_cmake or "p36_llm" in app_cmake
    R.add(sec, "0.0.35", "Заготовка не подключена к приложению (только тесты)", DIFF if linked else OK)
    net = [rel(p) for p in files("src/**/*") if p.suffix in {".cpp", ".h", ".qml"}
           and re.search(r"QNetworkAccessManager|QNetworkRequest|curl_easy|XMLHttpRequest", p.read_text(encoding="utf-8"))]
    R.add(sec, "0.0.35", "В приложении нет сетевых вызовов", DIFF if net else OK, short(net))
    R.add(sec, "contracts 8.3", "Модуль проверки: сборка запроса, разбор ответа, баллы",
          STUB if exists("src/modes/llm/llm_check.cpp") else MISSING, "src/modes/llm/llm_check.*")
    for pid in ("mode4_feedback", "mode5_check"):
        p = load_json(f"prompts/{pid}.json")
        ok = isinstance(p, dict) and p.get("prompt_id") == pid and p.get("system") and p.get("user")
        R.add(sec, "contracts 10", f"Шаблон запроса prompts/{pid}.json", STUB if ok else MISSING)
    sizes = [cfg.get(k) for k in ("max_request_chars", "max_user_field_chars", "max_context_field_chars",
                                  "max_response_chars", "max_output_tokens")]
    R.add(sec, "0.0.35", "Лимиты размера запроса и ответа заданы в конфиге",
          OK if all(isinstance(x, int) and x > 0 for x in sizes) else MISSING, "значения временные (W-L1)")
    p5 = load_json("prompts/mode5_check.json")
    if all(isinstance(x, int) for x in sizes[:3]) and isinstance(p5, dict):
        tpl = len("\n".join(p5.get("system", []))) + len("\n".join(p5.get("user", []))) + 200  # +200 на критерии и шкалу
        worst = 3 * sizes[1] + 4 * sizes[2] + tpl  # режим 5: 3 поля игрока и 4 подготовленных поля по максимуму
        R.add(sec, "0.0.35", "Худший запрос режима 5 укладывается в max_request_chars",
              OK if worst <= sizes[0] else DIFF, f"оценка {worst} из {sizes[0]} символов")
    R.add(sec, "spec 6.1, Q-08", "Локальная модель для режима 5 выбрана", OPEN, "Q-08 открыт")


# ------------------------------------------------------------------ F. Тесты

def check_tests(run):
    sec = "Тесты"
    tests = files("tests/test_*.cpp")
    R.add(sec, "decisions 4", f"Есть тесты логики ({len(tests)} файлов)", OK if tests else MISSING,
          short(p.name for p in tests))
    if not run:
        return
    if not shutil.which("cmake"):
        R.add(sec, "—", "Запуск тестов", OPEN, "cmake не найден")
        return
    with tempfile.TemporaryDirectory() as build:
        steps = [["cmake", "-S", str(ROOT), "-B", build, "-DP36_BUILD_APP=OFF"],
                 ["cmake", "--build", build, "-j4"]]
        for cmd in steps:
            r = subprocess.run(cmd, capture_output=True, text=True)
            if r.returncode != 0:
                R.add(sec, "—", "Тесты собираются", DIFF, (r.stderr or r.stdout).strip().splitlines()[-1][:200])
                return
        exe = next(pathlib.Path(build).rglob("p36_tests*"), None)
        r = subprocess.run([str(exe)], capture_output=True, text=True)
        summary = [ln for ln in r.stdout.splitlines() if "test cases" in ln]
        R.add(sec, "—", "Тесты проходят", OK if r.returncode == 0 else DIFF,
              summary[0].replace("[doctest] ", "") if summary else "")


# ------------------------------------------------------------------ отчёт

def render():
    cmake = text("CMakeLists.txt")
    ver = re.search(r"project\(\w+ VERSION ([\d.]+)", cmake)
    counts = {s: sum(1 for i in R.items if i[3] == s) for s in ORDER}
    out = [f"# Отчёт бота-проверяющего — Проект 36, версия {ver.group(1) if ver else '?'}", "",
           f"Дата: {datetime.date.today().isoformat()}. Сверка с `docs/project36.md`, `docs/alpha-decisions.md`, "
           "`docs/decisions.md`, `docs/contracts.md`, `CLAUDE.md`.", "",
           "**Итого:** " + ", ".join(f"{LABEL[s]} — {counts[s]}" for s in ORDER), ""]

    attention = [i for i in R.items if i[3] in (DIFF, MISSING)]
    if attention:
        out += ["## Требует внимания", ""]
        out += [f"- {LABEL[s]} · **{t}** ({ref}){': ' + d if d else ''}" for _, ref, t, s, d in attention]
        out.append("")

    sections = []
    for i in R.items:
        if i[0] not in sections:
            sections.append(i[0])
    for sec in sections:
        out += [f"## {sec}", "", "| Пункт плана | Статус | Где в плане | Подробности |", "|---|---|---|---|"]
        for s_, ref, t, s, d in R.items:
            if s_ == sec:
                out.append(f"| {t} | {LABEL[s]} | {ref} | {d.replace('|', '/')} |")
        out.append("")
    out += ["Обозначения в «Где в плане»: spec — `docs/project36.md`, alpha — `docs/alpha-decisions.md`, "
            "D-/Q-/W- — `docs/decisions.md`, contracts — `docs/contracts.md`.", ""]
    return "\n".join(out)


def main():
    global ROOT
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("root", nargs="?", default=str(pathlib.Path(__file__).resolve().parent.parent))
    ap.add_argument("--out")
    ap.add_argument("--run-tests", action="store_true")
    ap.add_argument("--strict", action="store_true")
    a = ap.parse_args()
    ROOT = pathlib.Path(a.root).resolve()

    check_docs()
    check_data()
    check_code_rules()
    check_screens()
    check_llm()
    check_tests(a.run_tests)

    report = render()
    if a.out:
        pathlib.Path(a.out).write_text(report, encoding="utf-8")
        print(f"Отчёт записан: {a.out}")
    else:
        print(report)
    return 1 if a.strict and any(i[3] == DIFF for i in R.items) else 0


if __name__ == "__main__":
    sys.exit(main())
