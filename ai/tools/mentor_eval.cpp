// Проверка наставника на компьютере: mentor_eval <модель.gguf> <случаи.json> [ai_config.json]
// Печатает вывод, уверенность по каждому вопросу и время. По этим числам подбираются пороги ai_config.json.
#include <fstream>
#include <iostream>
#include <sstream>

#include "core/config.h"
#include "core/lang.h"
#include "core/log.h"
#include "mentor.h"

using namespace p36;

static std::string slurp(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string app = P36_MAIN_DIR, ai = P36_AI_DIR;
    core::Log log;
    core::ContentRepository repo;
    repo.load(slurp(app + "/data/stratagems.json"), slurp(app + "/data/situations.json"), slurp(app + "/data/strategies.json"), log);
    core::Localizer lang;
    auto words = nlohmann::json::parse(slurp(app + "/lang/ru_ru.json"));
    words.update(nlohmann::json::parse(slurp(ai + "/lang/ai_ru_ru.json")));
    lang.loadLanguage("ru_ru", words.dump(), log);
    lang.setLanguage("ru_ru");
    const auto aiCfg = nlohmann::json::parse(slurp(argc > 3 ? std::string(argv[3]) : ai + "/config/ai_config.json"));
    const auto gameText = slurp(app + "/config/game_config.json");
    const auto prompts = ai::parsePrompts(slurp(ai + "/prompts/local_mentor.json"));
    if (!prompts) { std::cerr << "prompts\n"; return 1; }
    const auto game = core::parseConfig(gameText);
    auto text = [&](const std::string& k) { return lang.tr(k); };
    ai::Mentor mentor(ai::parseMentorConfig(aiCfg, nlohmann::json::parse(gameText)), *prompts, repo,
                      constructor::MatchPolicy::fromConfig(game), text);
    ai::LlamaEngine engine(ai::parseEngineConfig(aiCfg));
    if (!engine.loadPath(argv[1])) { std::cerr << engine.error() << "\n"; return 1; }

    for (const auto& c : nlohmann::json::parse(slurp(argv[2]))) {
        const auto* sit = repo.situation(c.at("situation").get<std::string>());
        ai::CheckInput in;
        in.mode = c.value("mode", 4);
        in.situation = text(sit->text_key);
        in.goal = sit->goal_key ? text(*sit->goal_key) : "";
        if (in.mode == 5 && sit->prepared_analysis_key) in.prepared_analysis = text(*sit->prepared_analysis_key);
        if (in.mode == 4 && sit->practice_4) {
            in.reference_solution = c.value("reference", std::string());
            in.reference_explanation = text(sit->practice_4->reference_explanation_key);
        }
        in.user_solution = c.at("solution").get<std::string>();
        in.user_plan = c.value("plan", std::string());
        in.user_analysis = c.value("analysis", std::string());
        const auto r = mentor.check(engine, in);
        nlohmann::json o{{"expect", c.value("expect", "")}, {"error", r.error}, {"advice", mentor.advice(r)},
                         {"choice", mentor.choiceText(r)}, {"steps", nlohmann::json::array()},
                         {"tokens", r.stats.tokens}, {"ms", r.stats.ms}};
        for (const auto& s : r.steps) o["steps"].push_back({s.id, s.confidence});
        for (const auto& [name, v] : r.confidence) o[name] = v;
        o["plan_text"] = mentor.planText(r);
        if (r.plan) o["plan"] = mentor.levelText(*r.plan);
        if (r.choice) o["choice_level"] = mentor.levelText(*r.choice);
        if (r.analysis) o["analysis_level"] = mentor.levelText(*r.analysis);
        std::cout << o.dump() << std::endl;
    }
}
