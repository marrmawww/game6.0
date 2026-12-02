#pragma once
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <stdexcept>
#include <cctype>
#include <cstdlib>

class JsonValue {
public:
    enum Type { Null, Boolean, Number, String, Array, Object };
    Type type;
    bool booleanValue;
    double numberValue;
    std::string stringValue;
    std::vector<JsonValue> arrayValue;
    std::map<std::string, JsonValue> objectValue;

    JsonValue() : type(Null), booleanValue(false), numberValue(0) {}
    static JsonValue object() { JsonValue v; v.type=Object; return v; }
    static JsonValue array() { JsonValue v; v.type=Array; return v; }
    static JsonValue str(const std::string& s) { JsonValue v; v.type=String; v.stringValue=s; return v; }
    static JsonValue num(double n) { JsonValue v; v.type=Number; v.numberValue=n; return v; }
    static JsonValue boolean(bool b) { JsonValue v; v.type=Boolean; v.booleanValue=b; return v; }
    JsonValue& operator[](const std::string& key) { if(type!=Object) throw std::runtime_error("JSON: ожидался объект"); return objectValue[key]; }
    const JsonValue& at(const std::string& key) const { if(type!=Object) throw std::runtime_error("JSON: ожидался объект"); auto i=objectValue.find(key); if(i==objectValue.end()) throw std::runtime_error("JSON: отсутствует поле "+key); return i->second; }
    void push(const JsonValue& v) { if(type!=Array) throw std::runtime_error("JSON: ожидался массив"); arrayValue.push_back(v); }
    std::string asString() const { if(type!=String) throw std::runtime_error("JSON: ожидалась строка"); return stringValue; }
    double asNumber() const { if(type!=Number) throw std::runtime_error("JSON: ожидалось число"); return numberValue; }
    int asInt() const { double n=asNumber(); if(n < -2147483648.0 || n > 2147483647.0 || n != static_cast<int>(n)) throw std::runtime_error("JSON: ожидалось целое число"); return static_cast<int>(n); }
    bool asBool() const { if(type!=Boolean) throw std::runtime_error("JSON: ожидался bool"); return booleanValue; }

    static std::string quote(const std::string& s) {
        std::ostringstream o; o << '"';
        const char* hex="0123456789abcdef";
        for(unsigned char c:s) {
            switch(c) { case '"': o<<"\\\""; break; case '\\': o<<"\\\\"; break; case '\b': o<<"\\b"; break; case '\f': o<<"\\f"; break; case '\n': o<<"\\n"; break; case '\r': o<<"\\r"; break; case '\t': o<<"\\t"; break;
            default: if(c<0x20) o<<"\\u00"<<hex[c>>4]<<hex[c&15]; else o<<static_cast<char>(c); }
        }
        o << '"'; return o.str();
    }
    std::string dump() const {
        std::ostringstream o;
        switch(type) {
        case Null: o<<"null"; break;
        case Boolean: o<<(booleanValue?"true":"false"); break;
        case Number: o.precision(17); o<<numberValue; break;
        case String: o<<quote(stringValue); break;
        case Array:
            o<<'['; for(size_t i=0;i<arrayValue.size();++i){if(i)o<<',';o<<arrayValue[i].dump();} o<<']'; break;
        case Object:
            o<<'{'; { bool first=true; for(const auto& p:objectValue){if(!first)o<<',';first=false;o<<quote(p.first)<<':'<<p.second.dump();} } o<<'}'; break;
        }
        return o.str();
    }

    class Parser {
        const std::string& s; size_t p;
        void ws(){while(p<s.size() && std::isspace(static_cast<unsigned char>(s[p])))++p;}
        char take(){if(p>=s.size())throw std::runtime_error("JSON: неожиданный конец");return s[p++];}
        std::string parseString(){
            if(take()!='"')throw std::runtime_error("JSON: ожидалась строка");
            std::string out;
            while(p<s.size()){char c=take();if(c=='"')return out;if(c!='\\'){if(static_cast<unsigned char>(c)<0x20)throw std::runtime_error("JSON: управляющий символ");out+=c;continue;}
                char e=take();switch(e){case '"':out+='"';break;case '\\':out+='\\';break;case '/':out+='/';break;case 'b':out+='\b';break;case 'f':out+='\f';break;case 'n':out+='\n';break;case 'r':out+='\r';break;case 't':out+='\t';break;case 'u':{unsigned int cp=0;for(int i=0;i<4;++i){char h=take();cp<<=4;if(h>='0'&&h<='9')cp+=h-'0';else if(h>='a'&&h<='f')cp+=h-'a'+10;else if(h>='A'&&h<='F')cp+=h-'A'+10;else throw std::runtime_error("JSON: неверный unicode escape");} if(cp<0x80)out+=static_cast<char>(cp);else if(cp<0x800){out+=static_cast<char>(0xC0|(cp>>6));out+=static_cast<char>(0x80|(cp&63));}else{out+=static_cast<char>(0xE0|(cp>>12));out+=static_cast<char>(0x80|((cp>>6)&63));out+=static_cast<char>(0x80|(cp&63));}break;}default:throw std::runtime_error("JSON: неверный escape");}
            } throw std::runtime_error("JSON: незакрытая строка");
        }
        JsonValue value(){
            ws(); if(p>=s.size())throw std::runtime_error("JSON: отсутствует значение"); char c=s[p];
            if(c=='"')return JsonValue::str(parseString());
            if(c=='{'){++p;JsonValue v=JsonValue::object();ws();if(p<s.size()&&s[p]=='}'){++p;return v;}for(;;){ws();std::string k=parseString();ws();if(take()!=':')throw std::runtime_error("JSON: ожидалось ':'");if(v.objectValue.count(k))throw std::runtime_error("JSON: повтор ключа");v[k]=value();ws();char d=take();if(d=='}')break;if(d!=',')throw std::runtime_error("JSON: ожидалась ','");}return v;}
            if(c=='['){++p;JsonValue v=JsonValue::array();ws();if(p<s.size()&&s[p]==']'){++p;return v;}for(;;){v.push(value());ws();char d=take();if(d==']')break;if(d!=',')throw std::runtime_error("JSON: ожидалась ','");}return v;}
            if(s.compare(p,4,"true")==0){p+=4;return JsonValue::boolean(true);}if(s.compare(p,5,"false")==0){p+=5;return JsonValue::boolean(false);}if(s.compare(p,4,"null")==0){p+=4;return JsonValue();}
            size_t start=p;if(s[p]=='-')++p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))++p;if(p<s.size()&&s[p]=='.'){++p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))++p;}if(p<s.size()&&(s[p]=='e'||s[p]=='E')){++p;if(p<s.size()&&(s[p]=='+'||s[p]=='-'))++p;while(p<s.size()&&std::isdigit(static_cast<unsigned char>(s[p])))++p;}if(start==p)throw std::runtime_error("JSON: неверное значение");char* end=nullptr;double n=std::strtod(s.c_str()+start,&end);if(end!=s.c_str()+p)throw std::runtime_error("JSON: неверное число");return JsonValue::num(n);
        }
    public: explicit Parser(const std::string& x):s(x),p(0){} JsonValue parse(){JsonValue v=value();ws();if(p!=s.size())throw std::runtime_error("JSON: лишние символы после документа");return v;}
    };
    static JsonValue parse(const std::string& s) { return Parser(s).parse(); }
};
