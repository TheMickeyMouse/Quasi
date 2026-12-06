#pragma once
#include <cstdio>

#include "Utils/Func.h"
#include "Utils/Str.h"

namespace Quasi::Text {
    enum ConsoleColor : u32;

    struct StringWriter {
    private:
        FnRef<void(Str)> writer;

        StringWriter(FnRef<void(Str)> customWriter) : writer(customWriter) {}
    public:
        static StringWriter FromWriter(FnRef<void(Str)> writer);
        static StringWriter WriteTo(String& string);
        static StringWriter WriteToFile(std::FILE* file);
        static StringWriter WriteToConsole();
        static StringWriter WriteToError();
        static StringWriter NoWrite();

        static void StringWriteCallback(void* s, Str str);
        static void FileWriteCallback(void* file, Str str);

        usize Write(Str str);
        usize Write(char c);
        usize WriteRepeat(char c, usize n);
        usize SetColor(ConsoleColor col);

        usize operator()(Str str) { return Write(str); }
        usize operator()(char c)  { return Write(c); }

        template <class... Ts>
        usize Write(Str fmt, const Ts& ...args);

        template <class T>
        StringWriter& operator<<(const T& obj);
        StringWriter& operator<<(Str s)          { Write(s); return *this; }
        StringWriter& operator<<(char c)         { Write(c); return *this; }
        StringWriter& operator<<(const char s[]) { Write(s); return *this; }
    };
}
