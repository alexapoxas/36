#!/usr/bin/env python3
"""Проверка данных «Проекта 36» до сборки (docs/decisions.md, раздел 4, п. 2).

Проверяет:
  1. data/*.json по схемам из data/schemas/ (нужен пакет jsonschema; без него шаг пропускается с предупреждением);
  2. все ключи *_key и keyword_group_keys существуют в lang/ru_ru.json (значение "TODO" — предупреждение);
  3. ссылки между базами: номера стратагем, id ситуаций и стратегий, иконки и их файлы;
  4. двойные ссылки (стратагема ↔ ситуация, стратегия ↔ ситуация) не расходятся — предупреждение (W-C9).

Запуск: python3 tools/validate_data.py [корень репозитория]
Код выхода: 0 — ошибок нет (предупреждения допустимы), 1 — есть ошибки.
"""
import json
import pathlib
import sys

ROOT = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parent.parent)
errors, warnings = [], []


def load(rel):
    try:
        return json.loads((ROOT / rel).read_text(encoding="utf-8"))
    except Exception as e:  # noqa: BLE001
        errors.append(f"{rel}: не читается как JSON: {e}")
        return None


def check_schemas(files):
    try:
        import jsonschema
        from referencing import Registry, Resource
    except ImportError:
        warnings.append("jsonschema не установлен (pip install jsonschema) — проверка по схемам пропущена")
        return
    schemas = {p.name: json.loads(p.read_text(encoding="utf-8")) for p in (ROOT / "data/schemas").glob("*.json")}
    registry = Registry().with_resources((name, Resource.from_contents(s)) for name, s in schemas.items())
    for data_file, schema_name in files:
        data = load(data_file)
        if data is None or schema_name not in schemas:
            continue
        validator = jsonschema.Draft202012Validator(schemas[schema_name], registry=registry)
        for err in validator.iter_errors(data):
            path = "/".join(str(p) for p in err.absolute_path)
            errors.append(f"{data_file}: {path}: {err.message[:200]}")


def collect_keys(obj, out):
    if isinstance(obj, dict):
        for k, v in obj.items():
            if k.endswith("_key") and isinstance(v, str):
                out.add(v)
            elif k == "keyword_group_keys" and isinstance(v, list):
                out.update(x for x in v if isinstance(x, str))
            else:
                collect_keys(v, out)
    elif isinstance(obj, list):
        for v in obj:
            collect_keys(v, out)


def leaves(node, out):
    if not isinstance(node, dict):
        return
    if node.get("type") == "stratagem":
        out.append(("stratagem", node.get("id")))
    elif node.get("type") == "strategy":
        out.append(("strategy", node.get("id")))
    else:
        for child in node.get("items", []):
            leaves(child, out)


def main():
    stratagems = load("data/stratagems.json") or []
    situations = load("data/situations.json") or []
    strategies = load("data/strategies.json") or []
    icons = load("data/icons.json") or []
    lang = load("lang/ru_ru.json") or {}
    load("config/game_config.json")

    check_schemas([("data/stratagems.json", "stratagem.schema.json"),
                   ("data/situations.json", "situation.schema.json"),
                   ("data/strategies.json", "strategy.schema.json"),
                   ("data/icons.json", "icon.schema.json")])

    # Ключи lang
    keys = set()
    for base in (stratagems, situations, strategies, icons):
        collect_keys(base, keys)
    for k in sorted(keys):
        if k not in lang:
            errors.append(f"lang/ru_ru.json: нет ключа {k}")
        elif lang[k] == "TODO":
            warnings.append(f"lang/ru_ru.json: {k} = TODO")

    # Уникальность и ссылки
    st_ids = [s.get("id") for s in stratagems]
    sit_ids = [s.get("id") for s in situations]
    str_ids = [s.get("id") for s in strategies]
    icon_ids = [i.get("id") for i in icons]
    for name, ids in (("стратагемы", st_ids), ("ситуации", sit_ids), ("стратегии", str_ids), ("иконки", icon_ids)):
        dup = {x for x in ids if ids.count(x) > 1}
        if dup:
            errors.append(f"повторные id ({name}): {sorted(map(str, dup))}")
    st_set, sit_set, str_set, icon_set = set(st_ids), set(sit_ids), set(str_ids), set(icon_ids)

    def check_construction(where, node):
        found = []
        leaves(node, found)
        for kind, ref in found:
            if kind == "stratagem" and ref not in st_set:
                errors.append(f"{where}: стратагема {ref} отсутствует в базе")
            if kind == "strategy" and ref not in str_set:
                errors.append(f"{where}: стратегия {ref} отсутствует в базе")
        ids = [r for k, r in found if k == "stratagem"]
        if len(ids) != len(set(ids)):
            warnings.append(f"{where}: стратагема повторяется (в альфе конструктор повтор не допускает)")

    for s in stratagems:
        for d in s.get("differences", []):
            if d.get("stratagem_id") == s.get("id"):
                errors.append(f"стратагема {s.get('id')}: отличие от самой себя")
        for sid in s.get("example_situation_ids", []):
            if sid not in sit_set:
                errors.append(f"стратагема {s.get('id')}: пример {sid} отсутствует в базе ситуаций")
        if s.get("image_id") and s["image_id"] not in icon_set:
            errors.append(f"стратагема {s.get('id')}: image_id {s['image_id']} нет в data/icons.json")

    for s in strategies:
        check_construction(f"стратегия {s.get('id')}", s.get("construction"))
        for e in s.get("examples", []):
            if e.get("situation_id") and e["situation_id"] not in sit_set:
                errors.append(f"стратегия {s.get('id')}: пример ссылается на {e['situation_id']}, её нет")
        if s.get("icon_id") and s["icon_id"] not in icon_set:
            errors.append(f"стратегия {s.get('id')}: icon_id {s['icon_id']} нет в data/icons.json")

    for s in situations:
        sid = s.get("id")
        rec = s.get("recognition")
        if rec:
            for x in [rec.get("primary")] + rec.get("additional", []) + [c.get("stratagem_id") for c in rec.get("confusable", [])]:
                if x not in st_set:
                    warnings.append(f"ситуация {sid}: стратагема {x} пока отсутствует в базе")
        for block in ("task_3_2", "practice_4"):
            if s.get(block):
                check_construction(f"ситуация {sid} ({block})", s[block].get("reference_solution"))
        for x in s.get("illustrates_stratagem_ids", []):
            if x not in st_set:
                warnings.append(f"ситуация {sid}: illustrates_stratagem_ids {x} отсутствует в базе")
        for x in s.get("illustrates_strategy_ids", []):
            if x not in str_set:
                errors.append(f"ситуация {sid}: illustrates_strategy_ids {x} отсутствует в базе")
        if s.get("icon_id") and s["icon_id"] not in icon_set:
            errors.append(f"ситуация {sid}: icon_id {s['icon_id']} нет в data/icons.json")

    # Двойные ссылки (W-C9)
    sit_by_id = {s.get("id"): s for s in situations}
    for st in stratagems:
        for sid in st.get("example_situation_ids", []):
            sit = sit_by_id.get(sid)
            if sit and st.get("id") not in sit.get("illustrates_stratagem_ids", []):
                warnings.append(f"стратагема {st.get('id')} → {sid}, но обратной ссылки нет")
    for strat in strategies:
        for e in strat.get("examples", []):
            sit = sit_by_id.get(e.get("situation_id"))
            if sit and strat.get("id") not in sit.get("illustrates_strategy_ids", []):
                warnings.append(f"стратегия {strat.get('id')} → {e.get('situation_id')}, но обратной ссылки нет")

    # Файлы иконок
    for i in icons:
        if i.get("file") and not (ROOT / i["file"]).exists():
            errors.append(f"data/icons.json: файл {i['file']} не найден")

    for w in warnings:
        print("ПРЕДУПРЕЖДЕНИЕ:", w)
    for e in errors:
        print("ОШИБКА:", e)
    print(f"Итого: ошибок {len(errors)}, предупреждений {len(warnings)}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
