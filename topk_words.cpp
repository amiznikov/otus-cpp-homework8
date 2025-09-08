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
#include <future>
#include <thread>
#include "text_chunked.hpp"

const size_t TOPK = 10;

using Counter = std::map<std::string, std::size_t>;

std::string tolower(const std::string &str);

void count_words(std::istream& stream, Counter&);

void print_topk(std::ostream& stream, const Counter&, const size_t k);

int counter_type = 0;

void process_futures(std::vector<std::future<Counter>>& futures, Counter& result);

int main(int argc, char *argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: topk_words [FILES...]\n";
        return EXIT_FAILURE;
    }

	auto start = std::chrono::high_resolution_clock::now();
    std::vector<std::string> files(argv + 1, argv + argc);
    std::vector<std::future<Counter>> counters_futures;

    if(files.empty()) {
        std::cerr << "No files provided\n";
        return EXIT_FAILURE;
    }
    const size_t numb_of_chunks = std::thread::hardware_concurrency();
	chunks::text_chunked processor(files, numb_of_chunks);
    //такой сложный алгоритм по разбиению всех файлов на кусочки нужен,
    //если у нас супер большие файлы и мы их не можем прочитать сразу,
    //и нам нужно время чтобы считать, чтобы это время не отнимать для подсчета слов
    //разбиваем файлы на чанки на лету
	auto future = std::async(std::launch::async,
    	[&processor](auto callback) {
        	processor.get_chunk(callback);
    	},
    	[&counters_futures](std::unique_ptr<std::string> chunk) {
    	    auto future = std::async(std::launch::async, [chunk = std::move(chunk)]() {
        	    Counter counter;

            	std::istringstream stream(*chunk);
            	count_words(stream, counter);
            	return counter;
        	});
    	    counters_futures.push_back(std::move(future));

    	}
    );
	future.wait();
	Counter result;
	process_futures(counters_futures, result);
    print_topk(std::cout, result, TOPK);
	auto end = std::chrono::high_resolution_clock::now();
	auto elapsed_ms = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
	std::cout << "Elapsed time is " << elapsed_ms.count()  << " us\n";
}

void merge_counters(const Counter& b, Counter& source) {
	counter_type++;
    for (const auto& [word, count] : b) {
        source[word] += count;
    }
}

void process_futures(std::vector<std::future<Counter>>& futures, Counter& unity)  {

	while (!futures.empty()) {
		for (auto it = futures.begin(); it != futures.end(); ) {
			if (it->wait_for(std::chrono::milliseconds(10)) == std::future_status::ready) {
				Counter result = it->get();
				merge_counters(result, unity);
				it = futures.erase(it);
			} else {
				++it;
			}
		}
	}

}

std::string tolower(const std::string &str) {
    std::string lower_str;
    std::transform(std::cbegin(str), std::cend(str),
                   std::back_inserter(lower_str),
                   [](unsigned char ch) { return std::tolower(ch); });
    return lower_str;
};

void count_words(std::istream& stream, Counter& counter) {
    std::for_each(std::istream_iterator<std::string>(stream),
                  std::istream_iterator<std::string>(),
                  [&counter](const std::string &s) { ++counter[tolower(s)]; });    
}

void print_topk(std::ostream& stream, const Counter& counter, const size_t k) {
    std::vector<Counter::const_iterator> words;
    words.reserve(counter.size());
    for (auto it = std::cbegin(counter); it != std::cend(counter); ++it) {
        words.push_back(it);
    }

    std::partial_sort(
        std::begin(words), std::begin(words) + k, std::end(words),
        [](auto lhs, auto &rhs) { return lhs->second > rhs->second; });

    std::for_each(
        std::begin(words), std::begin(words) + k,
        [&stream](const Counter::const_iterator &pair) {
            stream << std::setw(4) << pair->second << " " << pair->first
                      << '\n';
        });
}