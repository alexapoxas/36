#include "recognition.h"

#include <algorithm>

namespace p36::modes::learning {

namespace {

std::set<StratagemId> correctSet(const core::RecognitionData& d) {
    std::set<StratagemId> s(d.additional.begin(), d.additional.end());
    s.insert(d.primary);
    return s;
}

} // namespace

bool isRecognitionEligible(const core::RecognitionData& data, const std::set<StratagemId>& studied) {
    for (auto id : correctSet(data))
        if (studied.count(id)) return true;
    return false;
}

RecognitionCheck checkRecognition(const RecognitionAnswer& answer, const core::RecognitionData& data,
                                  const std::set<StratagemId>& studied) {
    RecognitionCheck r;
    const auto correct = correctSet(data);
    std::set<StratagemId> correctStudied;
    for (auto id : correct) {
        if (studied.count(id)) correctStudied.insert(id);
        else ++r.unstudied_correct_count;
    }
    // Порядок показа: основная первой.
    if (correctStudied.count(data.primary)) r.correct_studied.push_back(data.primary);
    for (auto id : data.additional)
        if (correctStudied.count(id) && id != data.primary) r.correct_studied.push_back(id);

    std::set<StratagemId> chosen(answer.additional.begin(), answer.additional.end());
    if (answer.primary) chosen.insert(answer.primary);

    int hits = 0, wrong = 0;
    for (auto id : chosen) {
        if (correctStudied.count(id)) ++hits;
        else ++wrong;
    }
    if (hits == static_cast<int>(correctStudied.size()) && wrong == 0 && hits > 0) r.verdict = core::Verdict::Correct;
    else if (hits > 0) r.verdict = core::Verdict::PartiallyCorrect;
    else r.verdict = core::Verdict::Incorrect;

    for (const auto& c : data.confusable)
        if (chosen.count(c.stratagem_id) && !correct.count(c.stratagem_id)) r.relevant_confusables.push_back(c);
    return r;
}

} // namespace p36::modes::learning
