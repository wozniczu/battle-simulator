// battle_cli - runs the simulation without any window.
//
//   battle_cli [--blue I,A,C] [--red I,A,C] [--seed N] [--dt S] [--max-time S]
//              [--report S] [--cell S] [--quiet]
//   battle_cli --benchmark [--units N1,N2,...] [--steps N] [--seed N] [--cell S]

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <battlesim/Battle.h>

namespace {

using battlesim::ArmyConfig;
using battlesim::Battle;
using battlesim::BattleConfig;
using battlesim::Team;
using battlesim::UnitType;

struct Options {
    BattleConfig battle{};
    float dt = Battle::kDefaultTimeStep;
    double maxTime = 600.0;
    double reportEvery = 5.0;
    bool quiet = false;
    bool benchmark = false;
    std::vector<int> benchUnits{1000, 5000};
    int benchSteps = 100;
    float cellSize = BattleConfig::kDefaultCellSize;
};

void printUsage() {
    std::cout <<
        "Usage:\n"
        "  battle_cli [options]              run one battle and print its course\n"
        "  battle_cli --benchmark [options]  measure the cost of one simulation step\n\n"
        "Battle options:\n"
        "  --blue I,A,C     blue army: infantry, archers, cavalry (default 10,10,10)\n"
        "  --red  I,A,C     red army (default 10,10,10)\n"
        "  --seed N         random seed (default 42)\n"
        "  --dt S           simulation step in seconds (default 1/60)\n"
        "  --max-time S     stop after S simulated seconds (default 600)\n"
        "  --report S       print a status line every S simulated seconds (default 5)\n"
        "  --quiet          print only the result\n\n"
        "Benchmark options:\n"
        "  --units N1,N2    total unit counts to test (default 1000,5000)\n"
        "  --steps N        steps measured per configuration (default 100)\n\n"
        "Common options:\n"
        "  --cell S         spatial grid cell size in pixels (default 200)\n";
}

/// Parses a whole string as a non-negative integer not greater than @p max.
std::uint32_t parseUnsigned(const std::string& text, std::uint32_t max) {
    const bool digitsOnly = !text.empty() && text.find_first_not_of("0123456789") == std::string::npos;
    // Ten digits always fit in 64 bits, so the conversion itself cannot overflow.
    const unsigned long long v = digitsOnly && text.size() <= 10 ? std::stoull(text) : max + 1ULL;
    if (v > max) throw std::invalid_argument("expected an integer from 0 to " + std::to_string(max) + ", got: " + text);
    return static_cast<std::uint32_t>(v);
}

int parseCount(const std::string& text) {
    return static_cast<int>(parseUnsigned(text, std::numeric_limits<int>::max()));
}

/// Parses a whole string as a finite number.
double parseNumber(const std::string& text) {
    std::size_t used = 0;
    double v = 0.0;
    try {
        v = std::stod(text, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != text.size() || !std::isfinite(v)) {
        throw std::invalid_argument("expected a number, got: " + text);
    }
    return v;
}

std::vector<int> parseIntList(const std::string& text) {
    std::vector<int> values;
    std::stringstream ss(text);
    std::string item;
    while (std::getline(ss, item, ',')) {
        values.push_back(parseCount(item));
    }
    return values;
}

ArmyConfig parseArmy(const std::string& text) {
    const auto v = parseIntList(text);
    if (v.size() != 3) throw std::invalid_argument("army must be I,A,C, got: " + text);
    return ArmyConfig{v[0], v[1], v[2]};
}

Options parseArgs(int argc, char** argv) {
    Options o;
    o.battle.blue = {10, 10, 10};
    o.battle.red = {10, 10, 10};
    o.battle.seed = 42;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&]() -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument("missing value for " + arg);
            return argv[++i];
        };
        if (arg == "--help" || arg == "-h") {
            printUsage();
            std::exit(0);
        } else if (arg == "--blue") {
            o.battle.blue = parseArmy(value());
        } else if (arg == "--red") {
            o.battle.red = parseArmy(value());
        } else if (arg == "--seed") {
            o.battle.seed = parseUnsigned(value(), std::numeric_limits<std::uint32_t>::max());
        } else if (arg == "--dt") {
            o.dt = static_cast<float>(parseNumber(value()));
            if (!(o.dt > 0.f)) throw std::invalid_argument("--dt must be > 0");
        } else if (arg == "--max-time") {
            o.maxTime = parseNumber(value());
        } else if (arg == "--report") {
            o.reportEvery = parseNumber(value());
        } else if (arg == "--quiet") {
            o.quiet = true;
        } else if (arg == "--benchmark") {
            o.benchmark = true;
        } else if (arg == "--units") {
            o.benchUnits = parseIntList(value());
        } else if (arg == "--cell") {
            o.cellSize = static_cast<float>(parseNumber(value()));
            if (!(o.cellSize > 0.f)) throw std::invalid_argument("--cell must be > 0");
            o.battle.gridCellSize = o.cellSize;
        } else if (arg == "--steps") {
            o.benchSteps = std::max(1, parseCount(value()));
        } else {
            throw std::invalid_argument("unknown option: " + arg);
        }
    }
    return o;
}

struct Survivors {
    std::array<int, 3> blue{};
    std::array<int, 3> red{};
};

Survivors countSurvivors(const Battle& battle) {
    Survivors s;
    battle.forEachUnit([&](const battlesim::Unit& u) {
        if (!u.isAlive()) return;
        auto& side = u.team() == Team::Blue ? s.blue : s.red;
        ++side[static_cast<std::size_t>(u.type())];
    });
    return s;
}

void printStatus(const Battle& battle, std::size_t blueTotal, std::size_t redTotal) {
    char line[160];
    std::snprintf(line, sizeof line, "t=%7.2fs  Blue %4zu/%-4zu  Red %4zu/%-4zu  arrows in flight %zu",
                  battle.elapsedTime(), battle.aliveCount(Team::Blue), blueTotal,
                  battle.aliveCount(Team::Red), redTotal, battle.arrows().size());
    std::cout << line << '\n';
}

int runBattle(const Options& o) {
    Battle battle(o.battle);
    const auto blueTotal = static_cast<std::size_t>(o.battle.blue.total());
    const auto redTotal = static_cast<std::size_t>(o.battle.red.total());

    if (!o.quiet) {
        std::cout << "Blue (I,A,C) = " << o.battle.blue.infantry << ',' << o.battle.blue.archers << ','
                  << o.battle.blue.cavalry << "   Red (I,A,C) = " << o.battle.red.infantry << ','
                  << o.battle.red.archers << ',' << o.battle.red.cavalry << "   seed = " << o.battle.seed
                  << "   dt = " << o.dt << " s\n";
        printStatus(battle, blueTotal, redTotal);
    }

    double nextReport = o.reportEvery;
    while (!battle.isFinished() && battle.elapsedTime() < o.maxTime) {
        battle.step(o.dt);
        if (!o.quiet && o.reportEvery > 0.0 && battle.elapsedTime() + 1e-9 >= nextReport) {
            printStatus(battle, blueTotal, redTotal);
            nextReport += o.reportEvery;
        }
    }

    const auto s = countSurvivors(battle);
    std::cout << "Result: " << (battle.isFinished() ? battlesim::toString(battle.outcome()) : "time limit reached")
              << " after " << battle.elapsedTime() << " s (" << battle.stepCount() << " steps)\n"
              << "Survivors  Blue I/A/C: " << s.blue[0] << '/' << s.blue[1] << '/' << s.blue[2]
              << "   Red I/A/C: " << s.red[0] << '/' << s.red[1] << '/' << s.red[2] << '\n';
    return 0;
}

/// Average wall-clock time of one step, in milliseconds.
double measureStepMs(const BattleConfig& cfg, int steps) {
    Battle battle(cfg);
    battle.step(); // warm-up (allocations, caches)
    const auto t0 = std::chrono::steady_clock::now();
    int done = 0;
    for (; done < steps && !battle.isFinished(); ++done) battle.step();
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count() / std::max(done, 1);
}

int runBenchmark(const Options& o) {
    std::cout << "Benchmark: average time of Battle::step(), " << o.benchSteps
              << " steps per row, seed " << o.battle.seed << ".\n"
              << "Arena is scaled so that unit density stays like 300 units on 1400x800.\n\n"
              << "| units | arena | spatial grid [ms/step] | brute force [ms/step] | speed-up |\n"
              << "|------:|------:|-----------------------:|----------------------:|---------:|\n";
    for (int n : o.benchUnits) {
        BattleConfig cfg;
        cfg.seed = o.battle.seed;
        const int perTeam = n / 2;
        const int third = perTeam / 3;
        cfg.blue = {perTeam - 2 * third, third, third};
        cfg.red = cfg.blue;
        const float scale = std::max(1.f, std::sqrt(static_cast<float>(n) / 300.f));
        cfg.arena = {1400.f * scale, 800.f * scale};

        cfg.gridCellSize = o.cellSize;
        const double gridMs = measureStepMs(cfg, o.benchSteps);
        cfg.gridCellSize = std::max(cfg.arena.width, cfg.arena.height); // one cell = O(n^2)
        const double bruteMs = measureStepMs(cfg, o.benchSteps);

        char line[200];
        std::snprintf(line, sizeof line, "| %5d | %.0fx%.0f | %22.3f | %21.3f | %7.1fx |", n,
                      static_cast<double>(cfg.arena.width), static_cast<double>(cfg.arena.height), gridMs,
                      bruteMs, bruteMs / gridMs);
        std::cout << line << std::endl;
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    try {
        const Options o = parseArgs(argc, argv);
        return o.benchmark ? runBenchmark(o) : runBattle(o);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n\n";
        printUsage();
        return 2;
    }
}
