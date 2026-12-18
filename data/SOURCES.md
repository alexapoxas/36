# Источники контента альфы 0.0.1

Все записи баз созданы с `"verified": false`. Тексты, которые прислал автор проекта (Fil), перенесены без изменений: карточки стратагем 1–3 с примерами, три последовательные ситуации (доставка еды, отделы и бюджет, стартап). Остальное написано по источникам ниже и ждёт проверки человеком.

## Толкование стратагем 1–3

- [Thirty-Six Stratagems — Wikipedia](https://en.wikipedia.org/wiki/Thirty-Six_Stratagems): классические формулировки и исторические сюжеты (переправа под видом привычных учений для №1; «осадить Вэй, чтобы спасти Чжао» для №2; подброшенный список советников для №3).
- [36 stratagems, group 1 — ChangingMinds](https://www.changingminds.org/disciplines/warfare/36_strategems/36_stratagems_group_1.htm): краткие толкования первой группы стратагем.
- [Battle of Guiling — Wikipedia](https://en.wikipedia.org/wiki/Battle_of_Guiling): история №2.
- [Besieging Wei to Rescue Zhao — The Strategy Bridge](https://thestrategybridge.org/the-bridge/2020/8/24/besieging-wei-to-rescue-zhao-combining-the-indirect-approach-with-the-centre-of-gravity): №2 как непрямой удар.
- Х. фон Зенгер, «36 стратагем для менеджеров»: деловое прочтение стратагем.
- [Outwit your Competition with these 36 Business Stratagems — Readingraphics](https://readingraphics.com/?p=4620): деловые примеры.

## Что написано по этим источникам

- Ситуации режима 2: `sit_r1_*`, `sit_r2_*`, `sit_r3_*` (по одной стратагеме) и `sit_rp_*` (параллельные пары). Сюжеты «Ежегодные манёвры», «Ответ на переманивание» и «Подброшенный список» пересказывают классические истории из источников выше современным языком. Остальные сюжеты придуманы как иллюстрации и не описывают реальные события.
- Объяснения к трём примерам автора (`situation.alpha_*.explanation`).
- Стратегии `str_2_3`, `str_3_1`, `str_1_2_3`: построены по образцу `str_1_2` и ситуациям автора. Порядок в `str_3_1` (сначала №3, затем №1) — допущение, автор его не подтвердил.
- Разборы к задачам 3.2 (`sit_task_*`): пояснения «почему так» написаны заново, разбор по шагам взят из текстов автора дословно.
- Задача режимов 4 и 5 «Две службы доставки» (`sit_practice_two_deliveries`): по черновику из обсуждения стратегии 1+2.

Все примеры — только примеры, а не призывы или планы действий (ключи `ui.strategy.examples_disclaimer`, `ui.situation.examples_disclaimer`).

## Харро фон Зенгер (0.0.32)

Слой источника по книгам Зенгера — `data/sources/senger/`, описание и список найденного — `data/sources/senger/README.md`.
