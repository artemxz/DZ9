// Read files and prints top k word by frequency

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <vector>
#include <chrono>

#include <thread>
#include <unordered_map>

const size_t TOPK = 10;

using Counter = std::unordered_map<std::string, std::size_t>;
std::string tolower(const std::string& str);


void count_words(std::istream& stream, Counter&);
void print_topk(std::ostream& stream, const Counter&, const size_t k);


int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "RU");

    if (argc < 2) {
        std::cerr << "Использование: topk_words [ФАЙЛЫ...]\n";
        return EXIT_FAILURE;
    }

    auto start = std::chrono::high_resolution_clock::now();

    unsigned int max_threads = std::min(8u, std::thread::hardware_concurrency());

    std::cout << "Создаём " << max_threads << " потоков из "
        << std::thread::hardware_concurrency() << " доступных\n";

    int num_files = argc - 1;
    int files_per_thread = (num_files + max_threads - 1) / max_threads;

    std::vector<Counter> local_dicts(max_threads);

    std::vector<std::thread> threads;
    for (unsigned int t = 0; t < max_threads; ++t) {
        int start_file = t * files_per_thread + 1;
        int end_file = std::min(start_file + files_per_thread, argc);

        if (start_file >= argc) break;

        threads.emplace_back([&, t, start_file, end_file]() {
            for (int i = start_file; i < end_file; ++i) {
                std::ifstream input{ argv[i] };
                if (!input.is_open()) {
                    std::cerr << "Не удалось открыть файл: " << argv[i] << "\n";
                    return;
                }
                count_words(input, local_dicts[t]);
            }
            });
    }

    for (auto& t : threads) {
        t.join();
    }
    Counter final_dict = std::move(local_dicts[0]);
    for (size_t i = 1; i < local_dicts.size(); ++i) {
        for (const auto& pair : local_dicts[i]) {
            final_dict[pair.first] += pair.second;
        }
    }
    print_topk(std::cout, final_dict, TOPK);

    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "Время выполнения: " << elapsed.count() << " мкс\n";

    return 0;

}

/*
int main(int argc, char *argv[]) {
    setlocale(LC_ALL,"RU");

    if (argc < 2) {
        std::cerr << "Использование: topk_words [ФАЙЛЫ...]\n";
        return EXIT_FAILURE;
    }

    auto start = std::chrono::high_resolution_clock::now();
    Counter freq_dict;
    for (int i = 1; i < argc; ++i) {
        std::ifstream input{argv[i]};
        if (!input.is_open()) {
            std::cerr << "Не удалось открыть файл " << argv[i] << '\n';
            return EXIT_FAILURE;
        }
        count_words(input, freq_dict);
    }

    print_topk(std::cout, freq_dict, TOPK);
    auto end = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
    std::cout << "Время выполнения: " << elapsed.count() << " мкс\n";

    return 0;
}*/


std::string tolower(const std::string& str) {
    std::string lower_str;
    std::transform(std::cbegin(str), std::cend(str),
        std::back_inserter(lower_str),
        [](unsigned char ch) { return std::tolower(ch); });
    return lower_str;
};

void count_words(std::istream& stream, Counter& counter) {
    std::for_each(std::istream_iterator<std::string>(stream),
        std::istream_iterator<std::string>(),
        [&counter](const std::string& s) { ++counter[tolower(s)]; });
}


void print_topk(std::ostream& stream, const Counter& counter, const size_t k) {
    std::vector<Counter::const_iterator> words;
    words.reserve(counter.size());
    for (auto it = std::cbegin(counter); it != std::cend(counter); ++it) {
        words.push_back(it);
    }

    size_t actual_k = std::min(k, words.size());
    std::partial_sort(
        std::begin(words), std::begin(words) + actual_k, std::end(words),
        [](auto lhs, auto& rhs) { return lhs->second > rhs->second; });

    std::for_each(
        std::begin(words), std::begin(words) + actual_k,
        [&stream](const Counter::const_iterator& pair) {
            stream << std::setw(4) << pair->second << " " << pair->first << '\n';
        });
}
