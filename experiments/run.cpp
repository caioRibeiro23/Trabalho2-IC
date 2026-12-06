#include "instance.hpp"
#include "search.hpp"
#include "validation.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

struct Job {
    fs::path file;
    unsigned long long seed = 0;
};

struct Row {
    std::string name;
    unsigned long long seed = 0;
    double cost = 0.0;
    double seconds = 0.0;
    bool ok = false;
    std::string error;
};

namespace {

constexpr int kWorkers = 4;
constexpr unsigned long long kFirstSeed = 1;
constexpr unsigned long long kLastSeed = 10;
constexpr int kMaxErrorRetries = 3;
const char* kRunsFile = "resultados/execucoes.csv";
const char* kSummaryFile = "resultados/resumo.csv";
const char* kBksFile = "resultados/bks.csv";

SearchConfig default_config() {
    SearchConfig config;
    config.temperature = 100.0;
    config.alpha = 0.95;
    config.minimum_temperature = 0.1;
    config.sa_max_iterations = 200;
    config.tabu_tenure = 5;
    config.tabu_max_iterations = 200;
    config.stagnant_limit = 40;
    config.max_cycles = 6;
    config.max_execution_time = 60.0;
    return config;
}

std::string quote(const std::string& text) {
    std::string out = "\"";
    for (char c : text) {
        if (c == '"') {
            out += "\"\"";
        } else if (c != '\n' && c != '\r') {
            out += c;
        }
    }
    out += '"';
    return out;
}

struct Progress {
    std::unordered_set<std::string> done_ok;
    std::unordered_map<std::string, int> error_attempts;
};

Progress load_progress() {
    Progress progress;
    std::ifstream in(kRunsFile);
    std::string line;
    std::getline(in, line);

    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream stream(line);
        std::string name;
        std::string seed;
        std::string cost;
        std::string time;
        std::string status;
        std::getline(stream, name, ',');
        std::getline(stream, seed, ',');
        std::getline(stream, cost, ',');
        std::getline(stream, time, ',');
        std::getline(stream, status, ',');

        if (!name.empty() && !seed.empty() && !status.empty()) {
            const std::string key = name + "#" + seed;
            if (status == "ok") {
                progress.done_ok.insert(key);
            } else if (status == "erro") {
                ++progress.error_attempts[key];
            }
        }
    }
    return progress;
}

std::mutex jobs_mutex;
std::vector<Job> jobs;
std::size_t next_job = 0;

bool pop_job(Job& job) {
    std::lock_guard<std::mutex> lock(jobs_mutex);
    if (next_job >= jobs.size()) {
        return false;
    }
    job = jobs[next_job];
    ++next_job;
    return true;
}

std::mutex out_mutex;

void write_row(std::ofstream& out, const Row& row) {
    std::lock_guard<std::mutex> lock(out_mutex);
    out << row.name << ',' << row.seed << ',';
    if (row.ok) {
        out << std::fixed << std::setprecision(4)
            << row.cost << ',' << row.seconds << ",ok,\n";
    } else {
        out << ",," << "erro," << quote(row.error) << '\n';
    }
    out.flush();
}

void worker(std::ofstream& out) {
    const SearchConfig config = default_config();
    Job job;

    while (pop_job(job)) {
        Row row;
        row.name = job.file.filename().string();
        row.seed = job.seed;

        try {
            Instance instance = read_instance(job.file.string());
            std::mt19937_64 rng(job.seed);

            const auto start = std::chrono::steady_clock::now();
            Solution result = solve(instance, config, rng);
            validate_solution(instance, result);
            const auto end = std::chrono::steady_clock::now();

            row.ok = true;
            row.cost = result.cost;
            row.seconds = std::chrono::duration<double>(end - start).count();
        } catch (const std::exception& error) {
            row.ok = false;
            row.error = error.what();
        }

        write_row(out, row);

        std::lock_guard<std::mutex> lock(out_mutex);
        std::cout << row.name << " semente " << row.seed
                  << (row.ok ? " ok" : " erro") << '\n';
    }
}

std::unordered_map<std::string, double> load_bks() {
    std::unordered_map<std::string, double> bks;
    std::ifstream in(kBksFile);
    std::string line;
    std::getline(in, line);

    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream stream(line);
        std::string name;
        std::string cost;
        std::getline(stream, name, ',');
        std::getline(stream, cost, ',');
        if (!name.empty() && !cost.empty()) {
            bks[name] = std::stod(cost);
        }
    }
    return bks;
}

void write_summary() {
    struct Stats {
        double best = 0.0;
        double sum = 0.0;
        double time_sum = 0.0;
        int count = 0;
        std::vector<double> costs;
    };

    std::ifstream in(kRunsFile);
    std::string line;
    std::getline(in, line);

    std::vector<std::pair<std::string, Stats>> order;
    std::unordered_set<std::string> seen;

    while (std::getline(in, line)) {
        std::stringstream stream(line);
        std::string name;
        std::string seed;
        std::string cost_text;
        std::string time_text;
        std::string status;
        std::getline(stream, name, ',');
        std::getline(stream, seed, ',');
        std::getline(stream, cost_text, ',');
        std::getline(stream, time_text, ',');
        std::getline(stream, status, ',');

        if (status != "ok") {
            continue;
        }

        if (!seen.count(name)) {
            seen.insert(name);
            order.push_back({name, Stats{}});
        }

        Stats& stats = order.back().first == name
            ? order.back().second
            : [&]() -> Stats& {
                  for (auto& item : order) {
                      if (item.first == name) {
                          return item.second;
                      }
                  }
                  return order.back().second;
              }();

        const double cost = std::stod(cost_text);
        const double seconds = std::stod(time_text);
        if (stats.count == 0 || cost < stats.best) {
            stats.best = cost;
        }
        stats.sum += cost;
        stats.time_sum += seconds;
        stats.costs.push_back(cost);
        ++stats.count;
    }

    const auto bks = load_bks();

    std::ofstream out(kSummaryFile);
    out << "instancia,execucoes,melhor_custo,custo_medio,desvio_padrao,tempo_medio_s,bks,gap\n";
    out << std::fixed << std::setprecision(4);

    for (const auto& item : order) {
        const Stats& stats = item.second;
        const double mean = stats.sum / stats.count;
        double variance = 0.0;
        if (stats.count > 1) {
            for (double cost : stats.costs) {
                const double delta = cost - mean;
                variance += delta * delta;
            }
            variance /= static_cast<double>(stats.count - 1);
        }

        out << item.first << ','
            << stats.count << ','
            << stats.best << ','
            << mean << ','
            << std::sqrt(variance) << ','
            << (stats.time_sum / stats.count) << ',';

        const auto reference = bks.find(item.first);
        if (reference != bks.end() && reference->second != 0.0) {
            out << reference->second << ','
                << ((stats.best - reference->second) / reference->second);
        }
        out << '\n';
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: f_cvrp_experiments <pasta-das-instancias>\n";
        return 1;
    }

    const fs::path folder = argv[1];
    if (!fs::is_directory(folder)) {
        std::cerr << "Pasta invalida: " << folder << '\n';
        return 1;
    }

    fs::create_directories("resultados");
    const auto progress = load_progress();
    const bool file_exists = fs::exists(kRunsFile);

    for (const fs::directory_entry& entry : fs::directory_iterator(folder)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        for (unsigned long long seed = kFirstSeed; seed <= kLastSeed; ++seed) {
            const std::string key =
                entry.path().filename().string() + "#" + std::to_string(seed);
            const auto attempts = progress.error_attempts.find(key);
            const int error_tries = attempts == progress.error_attempts.end()
                ? 0
                : attempts->second;
            if (!progress.done_ok.count(key) && error_tries < kMaxErrorRetries) {
                jobs.push_back(Job{entry.path(), seed});
            }
        }
    }

    std::cout << "Execucoes pendentes: " << jobs.size() << '\n';

    std::ofstream out(kRunsFile, std::ios::app);
    if (!file_exists) {
        out << "instancia,semente,custo,tempo_s,status,erro\n";
        out.flush();
    }

    std::vector<std::thread> threads;
    const int workers = std::min(kWorkers, static_cast<int>(jobs.size()));
    for (int i = 0; i < workers; ++i) {
        threads.emplace_back(worker, std::ref(out));
    }
    for (std::thread& thread : threads) {
        thread.join();
    }
    out.close();

    write_summary();
    std::cout << "Resumo em " << kSummaryFile << '\n';
    return 0;
}