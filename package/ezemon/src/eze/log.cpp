/**
 * @file log.c
 * @brief implementation of logging
 * @details class is responsible for logging
 * @author Alex Ivanov
 *
 */
#include "log.hpp"

#ifdef EZE_USE_JSON
#include "json.hpp"
using json = nlohmann::json;
#endif

logstream* logstream::me;
ostream* logstream::stream;
void* logstream::facility;

bool logstream::allowed(u8 lvl) { return lvl & me->lvl_; };

#ifdef EZE_LOG_EMBEDDED
// no need in external dl
#include "logrotate.hpp"

void logstream::start(const string facil, const string args){
    logrotate* lr = new logrotate(facil);
    logstream::facility = lr;
    
    stream = lr->stream();
    me = new logstream();
    me->lvl_ = 255;
    me->verbosity_ = 2;
    
    //assigning callbacks
#ifdef EZE_MULTITHREADED
    lr->start_cb([](string p){me->mut_.unlock();});
    lr->stop_cb([](string p){me->mut_.lock();});
#endif
    
    //parse args and setup logrotate
    //interim=3600&maxsize=1024000&maxfiles=5&level=3&verbosity=2
#ifdef EZE_USE_JSON
    //if we have options to parse
    if(args.size()>0){
        json opts = json::parse(args);
        
        try {
            int tmp = opts["interim"];
            lr->rottime(tmp);
        }catch(...){
            lr->rottime(3600);
        };
        
        try {
            int tmp = opts["maxsize"];
            lr->maxsize(tmp);
        }catch(...){
            lr->maxsize(128000);
        };
        
        try {
            int tmp = opts["maxfiles"];
            lr->maxfiles(tmp);
        }catch(...){
            lr->maxfiles(5);
        };
        
        try {
            int tmp = opts["level"];
            me->lvl_ = tmp;
        }catch(...){
            me->lvl_ = 255;
        };
        
        try {
            int tmp = opts["verbosity"];
            me->verbosity_ = tmp;
        }catch(...){
            me->verbosity_ = 2;
        };
    }
#endif
    
#ifdef EZE_MULTITHREADED
    me->mut_.unlock();
#endif
}

void logstream::stop(){
    me->level(0);
    delete me;
    
    me = nullptr;
    stream = nullptr;
    logrotate* lr = (logrotate*) facility;
    delete lr;
}

void logstream::periodic(){
    stream->flush();
    logrotate* lr = (logrotate*) facility;
    lr->check();
}

//------------------------------------------------------------------------------
#else
// setup external dl

#endif
