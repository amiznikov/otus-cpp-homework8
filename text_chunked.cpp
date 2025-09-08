//
// Created by Артем Мызников on 01.09.2025.
//
#include <functional>
#include <fstream>
#include <iostream>
#include <string>
#include "text_chunked.hpp"

using namespace chunks;

std::string text_chunked::separate_into_chunk(std::string& chunk) {
    if (chunk.empty()) {
        return "";
    }

    const std::string separators = " \t\n\r\v\f.,!?;:()[]{}\"'`-—–/\\|";

    // Ищем последний разделитель
    size_t lastSeparator = chunk.find_last_of(separators);

    if (lastSeparator == std::string::npos) {
        return "";
    }
    const int last_pos = lastSeparator + 1;
    const std::string remainder = chunk.substr(last_pos);
    chunk = chunk.substr(0, last_pos);
    chunk.resize(last_pos);
    return remainder;
}


void text_chunked::get_chunk(std::function<void(std::unique_ptr<std::string>)> callback) {
    //я рассчитываю что будет только текстовый файл с английскими буквами
    //т.е я рассчитываю что 1 байт === 1 символ
    size_t total_size = get_total_size();
    size_t chunk_size = total_size / m_numb_of_chunks;
    std::string current_chunk{};
    current_chunk.resize(chunk_size);
    int chunk_position = 0;
    int callback_parsers = 0;

    for (const auto& file : m_files) {
        std::ifstream input{file};
        if (!input.is_open()) {
            std::cerr << "Failed to open file " << file << '\n';
            continue;
        }
        while(!input.eof() || input.bad()) {
            const size_t to_read = chunk_size - chunk_position;
            if(input.read(&current_chunk[chunk_position], to_read)) {
                chunk_position = 0;
                std::string remainder = separate_into_chunk(current_chunk);
                callback(std::make_unique<std::string>(current_chunk));
                total_size -= current_chunk.size();
                if(total_size - chunk_size < chunk_size) {
                    chunk_size = total_size;
                }

                current_chunk.clear();
                current_chunk = remainder;
                chunk_position = remainder.size();
                current_chunk.resize(chunk_size);
            } else {
                size_t real_length = current_chunk.find('\0');
                if (real_length == std::string::npos) {
                    real_length = 0;
                }
                chunk_position = real_length;
                input.close();
                break;
            }
        }
    }
}

size_t text_chunked::get_total_size() const {
    size_t total_size = 0;
    for (const auto& file : m_files) {
        std::error_code ec;
        auto size = std::filesystem::file_size(file, ec);
        if (!ec) {
            total_size += size;
        }
    }
    return total_size;
}
