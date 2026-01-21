#include "log_stream.h"
#include <chrono>
#include <ctime>
#include <string>
#include <sstream>
#include <iomanip>
#include <thread>
#include <csignal>
#include <iostream>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <sys/timeb.h>

int gettimeofday(struct timeval* tp, void* tzp) {
    if (!tp) return -1;

    struct _timeb timebuffer;
    _ftime_s(&timebuffer); 

    tp->tv_sec = (long)timebuffer.time;
    tp->tv_usec = timebuffer.millitm * 1000;
    return 0;
}
#else
#include <sys/time.h>
#endif

// Logger -------------------------
Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    if (asyncThread_.joinable()) {
        asyncOutput_ = false;
        log_cv_.notify_all(); // 唤醒异步线程以便它可以退出
        asyncThread_.join();
    }
    
    if (logFile_.is_open()) {
        logFile_.close();
    }
}

void Logger::setLogFile(const std::string& filename) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (logFile_.is_open()) logFile_.close();
    logFile_.open(filename, std::ios::app);
}

void Logger::setConsoleOutput(bool enable) {
    consoleOutput_ = enable;
}

void Logger::logFlush() {
    if (!logBuffer_.empty()) {
        if(!logFile_.is_open()) {
            logFile_.open("async_log.txt", std::ios::app);
        }

        for(const auto& message : logBuffer_) {
            logFile_ << message;
        }
        logBuffer_.clear();

        logFile_.flush();
    }
}

void Logger::crashHandler(int signum) {
    Logger::getInstance().logFlush();
    std::exit(signum);
}

void Logger::setupCrashHandlers() {
    signal(SIGSEGV, Logger::crashHandler);  // 段错误
    signal(SIGABRT, Logger::crashHandler);  // abort()
    signal(SIGFPE,  Logger::crashHandler);  // 浮点错误
    signal(SIGILL,  Logger::crashHandler);  // 非法指令
#ifndef _WIN32
    signal(SIGBUS, Logger::crashHandler);  // 总线错误
#endif 
    signal(SIGINT,  Logger::crashHandler);  // Ctrl+C
    signal(SIGTERM, Logger::crashHandler);  // kill 默认
}

void Logger::asyncThreadFunction() {
    asyncThreadIsRunning_ = true;
    while (asyncOutput_) {
        std::unique_lock<std::mutex> lock(mutex_);
        bool result = log_cv_.wait_for(lock, std::chrono::seconds(3), [this] {
            return !logBuffer_.empty();
        });
        // 不论结果是超时还是有数据，都会尝试写入日志
        logFlush();
    }
}

bool Logger::setAsyncOutput(bool enable) {
    if(enable) {
        if(asyncThreadIsRunning_) {
            return true;
        } else {
            asyncOutput_ = true;
            asyncThread_ = std::thread(&Logger::asyncThreadFunction, this);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } else {
        // Disable async logging
        asyncOutput_ = false;
        return true;
    }

    return true;
}

void Logger::write(LogLevel level, const std::string& message) {
    if(level > output_level_) {
        return;
    }

    std::string line = "[" + getTimestamp() + "][" + levelToString(level) + "] " + message;
    std::string color_line;
    switch (level) {
        case LogLevel::WARNING: 
            color_line = "\033[33m" + line + "\033[0m"; 
            break;
        case LogLevel::ERR:
            color_line = "\033[31m" + line +  "\033[0m"; 
            break;
        case LogLevel::DEBUG: 
            color_line = "\033[32m" + line +  "\033[0m"; 
            break;
        case LogLevel::FATAL: 
            color_line = "\033[41;97m" + line + "\033[0m"; 
            break;
        case LogLevel::INFO: 
        default: 
            color_line = line; 
            break;
    }
    color_line += NEWLINE_SIGN;
    line += NEWLINE_SIGN;

    if (consoleOutput_) std::cout << color_line;
    if (asyncOutput_) {
        std::lock_guard<std::mutex> lock(mutex_);
        logBuffer_.push_back(line);
        if(logBuffer_.size() > 1000) {
            // 如果缓冲区超过1000条日志，唤醒异步线程处理
            log_cv_.notify_one();
        }
    } else {
        logFile_ << line;
    }
}

// std::string Logger::getTimestamp() {
//     using namespace std::chrono;
//     auto now = system_clock::now();
//     auto now_time_t = system_clock::to_time_t(now);
//     auto us = duration_cast<microseconds>(now.time_since_epoch()).count() % 1000000;

//     std::tm tm{};
//     localtime_r(&now_time_t, &tm);
//     char buf[64];
//     std::snprintf(buf, sizeof(buf),
//                   "%04d-%02d-%02d %02d:%02d:%02d.%06ld",
//                   tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
//                   tm.tm_hour, tm.tm_min, tm.tm_sec, us);
//     return std::string(buf);
// }
std::string Logger::getTimestamp() {
    struct timeval tv;
    gettimeofday(&tv, nullptr);

    struct tm tm;
#ifdef _WIN32
    time_t now = time(NULL);
    localtime_s(&tm, &now);
#else
    localtime_r(&tv.tv_sec, &tm);
#endif
    char buf[64];
    snprintf(buf, sizeof(buf),
             "%04d-%02d-%02d %02d:%02d:%02d.%06ld",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
             tm.tm_hour, tm.tm_min, tm.tm_sec, (long)tv.tv_usec);
    return std::string(buf);
}


std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARN";
        case LogLevel::ERR: return "ERROR";
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::FATAL: return "FATAL";
        default: return "UNKNOWN";
    }
}

void Logger::setOutputLevel(LogLevel level) {
        output_level_ = level;
}

void Logger::setOutputLevel(std::string levelStr) {
    if (levelStr == "INFO") {
        output_level_ = LogLevel::INFO;
    } else if (levelStr == "DEBUG") {
        output_level_ = LogLevel::DEBUG;
    } else if (levelStr == "ERROR") {
        output_level_ = LogLevel::ERR;
    } else if (levelStr == "WARNING") {
        output_level_ = LogLevel::WARNING;
    } else {
        output_level_ = LogLevel::INFO; // 默认级别
    }
}

// LoggerStream ---------------------
LoggerStream::LoggerStream(LogLevel level) : level_(level) {}

LoggerStream::~LoggerStream() {
    Logger::getInstance().write(level_, stream_.str());
}

