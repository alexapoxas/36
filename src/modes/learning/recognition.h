// Режим 2 — проверка распознавания. LLM не используется (раздел 12 спецификации).
// Правило альфы (docs/alpha-decisions.md, 4; закрывает W-02 для альфы):
//   - верные стратагемы = основная + дополнительные из базы; оценка только по изученным;
//   - выбор совпал с изученными верными            → правильно;
//   - выбрана хотя бы одна изученная верная, но не все или вместе с лишней → частично;
//   - иначе                                         → неправильно.
// Если среди верных есть неизученные — флаг для строки «есть ещё одна неизученная стратагема».
#pragma once

#include <set>
#include <vector>

#include "core/model.h"
#include "core/progress.h"

namespace p36::modes::learning {

using core::StratagemId;

struct RecognitionAnswer {
    StratagemId primary = 0;
    std::vector<StratagemId> additional;
};

struct RecognitionCheck {
    core::Verdict verdict = core::Verdict::Incorrect;
    std::vector<StratagemId> correct_studied;   // верные и изученные (что показать как ответ)
    int unstudied_correct_count = 0;            // верные, но не изученные (без названий)
    std::vector<core::Confusable> relevant_confusables; // путаемые, которые игрок выбрал ошибочно
};

// Ситуация показывается, если изучена хотя бы одна из её верных стратагем.
bool isRecognitionEligible(const core::RecognitionData& data, const std::set<StratagemId>& studied);

RecognitionCheck checkRecognition(const RecognitionAnswer& answer, const core::RecognitionData& data,
                                  const std::set<StratagemId>& studied);

} // namespace p36::modes::learning
