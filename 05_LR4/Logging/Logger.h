#pragma once
#include <ctime>
#include <memory>
#include <string>

// Уровень важности записи журнала.
enum class LogLevel { Debug, Info, Warning, Error };

// Категории игровых событий, которые требуются лабораторной работой.
enum class LogCategory {
    UserAction, UnitAction, BaseEvent, CombatEvent, EnvironmentEvent, SystemEvent
};

struct LogEvent {
    std::string timestamp;
    LogLevel level;
    LogCategory category;
    std::string source;
    std::string message;
    LogEvent();
    LogEvent(LogLevel lvl, LogCategory cat, const std::string& src, const std::string& msg);
};

class ILogFormatter {
public:
    virtual ~ILogFormatter() {}
    virtual std::string format(const LogEvent& event) const = 0;
};

class TextFormatter : public ILogFormatter {
public: std::string format(const LogEvent& event) const override;
};
class JsonFormatter : public ILogFormatter {
public: std::string format(const LogEvent& event) const override;
};
class CsvFormatter : public ILogFormatter {
public: std::string format(const LogEvent& event) const override;
};

class ILogger {
public:
    virtual ~ILogger() {}
    virtual void write(const std::string& formattedEvent) = 0;
};

class ConsoleLogger : public ILogger {
public: void write(const std::string& formattedEvent) override;
};

// Поток открывается в конструкторе и гарантированно закрывается в деструкторе (RAII).
class FileLogger : public ILogger {
public:
    explicit FileLogger(const std::string& path);
    ~FileLogger();
    bool isOpen() const;
    void write(const std::string& formattedEvent) override;
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
    FileLogger(const FileLogger&);
    FileLogger& operator=(const FileLogger&);
};

class NullLogger : public ILogger {
public: void write(const std::string&) override {}
};

// Прокси выбирает получателя и форматтер без изменения игрового кода.
class LoggingProxy : public ILogger {
public:
    enum Mode { Console, File, Disabled };
    enum Format { Text, Json, Csv };
    LoggingProxy();
    void setMode(Mode mode, const std::string& filePath = "game.log");
    void setFormat(Format format);
    Mode getMode() const { return mode_; }
    Format getFormat() const { return format_; }
    void log(const LogEvent& event);
    void write(const std::string& formattedEvent) override;
    int getCount() const { return count_; }
private:
    Mode mode_;
    Format format_;
    int count_;
    std::unique_ptr<ILogger> logger_;
    std::unique_ptr<ILogFormatter> formatter_;
};

LoggingProxy& globalLogger();
void configureLog(LoggingProxy::Mode mode, LoggingProxy::Format format,
                  const std::string& path = "game.log");
void logEvent(LogLevel level, LogCategory category, const std::string& source,
              const std::string& message);

// Совместимость со старыми вызовами логирования из ЛР2/ЛР3.
void openLog(const std::string& path);
void closeLog();
void setConsoleLog(bool enabled);
void logMessage(const std::string& tag, const std::string& message);
int getLogCount();
std::string toText(double value);
