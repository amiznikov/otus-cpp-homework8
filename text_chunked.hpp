#pragma once
#include <string>
#include <vector>
#include <functional>

namespace chunks {
	class text_chunked {
 	public:
    	text_chunked() = delete;
    	explicit text_chunked(const std::vector<std::string>& files, const size_t numb_of_chunks): m_files(files), m_numb_of_chunks(numb_of_chunks) {};
    	void get_chunk(std::function<void(std::unique_ptr<std::string>)> callback);
	private:
    	std::vector<std::string> m_files;
    	const size_t m_numb_of_chunks{};
    	size_t get_total_size() const;
		std::string separate_into_chunk(std::string& chunk);
	};
}



