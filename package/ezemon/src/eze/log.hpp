 /**
 * @file log.hpp
 * @brief definition of logging
 * @author Alex Ivanov
 */

#pragma once
#include "types.h"
#include <iostream>
#include <ctime>

#define EZE_MULTITHREADED

using std::ostream;

#ifdef EZE_MULTITHREADED
#include <mutex>
using std::mutex;
using std::lock_guard;
#endif

class LogException : public EzeException{
public:
    using EzeException::EzeException;
    string module() {
        return "log";
    }
};

class logstream{
    u8 lvl_;
    u8 verbosity_;
    
#ifdef EZE_MULTITHREADED
    mutex mut_;
#endif
    
public:
    static void* facility; //pointer to facility
    static logstream* me;  //pointer to me
    static ostream* stream;//pointer to the stream
    static bool allowed(u8 lvl);
    static void start(const string facil, const string args);
    static void stop();
    static void periodic();
    
    //levels
    enum{
        error = 1,
        warn  = 2,
        info  = 4,
        debug = 8
    };
    
    //verbosity
    enum{
        full = 2,
        location  = 1
    };
    
    logstream(){
        if(me) throw LogException("already instantiated");
    }
    
    void level(u8 lvl){ lvl_ = lvl; }
    u8 level() { return lvl_; }
    void verbosity(u8 v){ verbosity_ = v; }
    u8 verbosity() { return verbosity_; }
    
#ifdef EZE_MULTITHREADED
    mutex& get_lock() { return mut_; }
#endif
    
};

//------------------------------------------------------------------------------
//log message - created each time DEBUG etc are called
class logmessage{
#ifdef EZE_MULTITHREADED
    lock_guard<mutex> lock_;
#endif
public:    
    logmessage(const char* file, int line)
#ifdef EZE_MULTITHREADED
    :lock_(logstream::me->get_lock())
#endif
    {
        logstream* log = logstream::me;
        //(*logstream::stream) << "\n";
        switch(log->verbosity()){
            case logstream::full:{
                time_t ct = time(NULL);
                char* str = ctime(&ct);
                str[strlen(str)-1] = 0;
                (*logstream::stream) << str << " ";
            }
            case logstream::location:
                (*logstream::stream) << file << " " << line << " ";
        }
    }
    
    ~logmessage(){
        (*logstream::stream) << "\n";
        logstream::stream->flush(); //!! optional
    }
    
    std::ostream& stream(){
        return (*logstream::stream);
    }
};

//-----------------------------------------------------------------------------
//log macros
#define DEBUG if(logstream::allowed(logstream::debug)) logmessage(__FILE__, __LINE__).stream()
#define INFO  if(logstream::allowed(logstream::info))  logmessage(__FILE__, __LINE__).stream()
#define WARN  if(logstream::allowed(logstream::warn))  logmessage(__FILE__, __LINE__).stream()
#define ERROR if(logstream::allowed(logstream::error)) logmessage(__FILE__, __LINE__).stream()
