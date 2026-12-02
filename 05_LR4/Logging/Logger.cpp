#include "Logger.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstdio>

namespace {
std::string levelName(LogLevel level) {
    switch (level) { case LogLevel::Debug: return "DEBUG"; case LogLevel::Warning: return "WARNING";
    case LogLevel::Error: return "ERROR"; default: return "INFO"; }
}
std::string categoryName(LogCategory category) {
    switch (category) {
    case LogCategory::UserAction: return "USER_ACTION";
    case LogCategory::UnitAction: return "UNIT_ACTION";
    case LogCategory::BaseEvent: return "BASE_EVENT";
    case LogCategory::CombatEvent: return "COMBAT_EVENT";
    case LogCategory::EnvironmentEvent: return "ENVIRONMENT_EVENT";
    default: return "SYSTEM_EVENT";
    }
}
std::string escapeJson(const std::string& s) {
    std::ostringstream out;
    for (size_t i=0;i<s.size();++i) {
        const unsigned char c=static_cast<unsigned char>(s[i]);
        if (c=='"') out << "\\\""; else if (c=='\\') out << "\\\\";
        else if (c=='\n') out << "\\n"; else if (c=='\r') out << "\\r";
        else if (c=='\t') out << "\\t"; else if (c<32) { out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << (int)c << std::dec; }
        else out << s[i];
    }
    return out.str();
}
std::string escapeCsv(const std::string& s) {
    std::string r="\"";
    for (size_t i=0;i<s.size();++i) { if (s[i]=='\"') r += "\"\""; else r += s[i]; }
    return r + "\"";
}
LogCategory categoryFromTag(const std::string& tag) {
    if (tag=="User" || tag=="Command" || tag=="Facade") return LogCategory::UserAction;
    if (tag=="Unit" || tag=="Observer") return LogCategory::UnitAction;
    if (tag=="Base") return LogCategory::BaseEvent;
    if (tag=="Game" ) return LogCategory::UnitAction;
    if (tag=="Combat" || tag=="Battle") return LogCategory::CombatEvent;
    if (tag=="Terrain" || tag=="Proxy" || tag=="Neutral" || tag=="Environment" || tag.find("Strategy:")==0) return LogCategory::EnvironmentEvent;
    return LogCategory::SystemEvent;
}
}

LogEvent::LogEvent() : level(LogLevel::Info), category(LogCategory::SystemEvent) {}
LogEvent::LogEvent(LogLevel lvl, LogCategory cat, const std::string& src, const std::string& msg)
    : level(lvl), category(cat), source(src), message(msg) {
    std::time_t now=std::time(NULL); std::tm tmv;
#ifdef _WIN32
    localtime_s(&tmv,&now);
#else
    localtime_r(&now,&tmv);
#endif
    char buffer[32]; std::strftime(buffer,sizeof(buffer),"%Y-%m-%d %H:%M:%S",&tmv); timestamp=buffer;
}
std::string TextFormatter::format(const LogEvent& e) const {
    return "["+e.timestamp+"] ["+levelName(e.level)+"] ["+categoryName(e.category)+"] ["+e.source+"] "+e.message;
}
std::string JsonFormatter::format(const LogEvent& e) const {
    return std::string("{\"timestamp\":\"")+escapeJson(e.timestamp)+"\",\"level\":\""+levelName(e.level)+"\",\"category\":\""+categoryName(e.category)+"\",\"source\":\""+escapeJson(e.source)+"\",\"message\":\""+escapeJson(e.message)+"\"}";
}
std::string CsvFormatter::format(const LogEvent& e) const {
    return escapeCsv(e.timestamp)+","+escapeCsv(levelName(e.level))+","+escapeCsv(categoryName(e.category))+","+escapeCsv(e.source)+","+escapeCsv(e.message);
}
void ConsoleLogger::write(const std::string& s) { std::cout << s << "\n"; }
class FileLogger::Impl { public: explicit Impl(const std::string& path) : file(path.c_str(),std::ios::out|std::ios::app) {} std::ofstream file; };
FileLogger::FileLogger(const std::string& path) : impl_(new Impl(path)) {}
FileLogger::~FileLogger() {}
bool FileLogger::isOpen() const { return impl_ && impl_->file.is_open(); }
void FileLogger::write(const std::string& s) { if (isOpen()) { impl_->file << s << "\n"; impl_->file.flush(); } }
LoggingProxy::LoggingProxy() : mode_(Console), format_(Text), count_(0), logger_(new ConsoleLogger()), formatter_(new TextFormatter()) {}
void LoggingProxy::setMode(Mode mode,const std::string& path) {
    mode_=mode;
    if (mode==Console) logger_.reset(new ConsoleLogger());
    else if (mode==File) logger_.reset(new FileLogger(path));
    else logger_.reset(new NullLogger());
}
void LoggingProxy::setFormat(Format f) {
    format_=f;
    if (f==Json) formatter_.reset(new JsonFormatter());
    else if (f==Csv) formatter_.reset(new CsvFormatter());
    else formatter_.reset(new TextFormatter());
}
void LoggingProxy::log(const LogEvent& e) { ++count_; if (logger_ && formatter_) logger_->write(formatter_->format(e)); }
void LoggingProxy::write(const std::string& s) { if (logger_) logger_->write(s); }
LoggingProxy& globalLogger() { static LoggingProxy proxy; return proxy; }
void configureLog(LoggingProxy::Mode m, LoggingProxy::Format f, const std::string& path) { globalLogger().setMode(m,path); globalLogger().setFormat(f); }
void logEvent(LogLevel l,LogCategory c,const std::string& s,const std::string& m) { globalLogger().log(LogEvent(l,c,s,m)); }
void openLog(const std::string& path) { globalLogger().setMode(LoggingProxy::File,path); }
void closeLog() { globalLogger().setMode(LoggingProxy::Disabled); }
void setConsoleLog(bool enabled) { globalLogger().setMode(enabled?LoggingProxy::Console:LoggingProxy::Disabled); }
void logMessage(const std::string& tag,const std::string& message) { logEvent(LogLevel::Info,categoryFromTag(tag),tag,message); }
int getLogCount() { return globalLogger().getCount(); }
std::string toText(double value) { std::ostringstream out; out.precision(3); out << value; return out.str(); }
