/* 
 * File:   UciGet.hpp
 * Author: Alex Ivnov
 *
 * Created on July 2, 2018, 13:21
 */

#pragma once
#include "types.h"     //common definitions for log plugins
#include "utils.hpp"     //ExecCmd
#include <algorithm>     //std::min

#include <json-c/json.h>
//using std::string;
#include <fstream>
#include <sstream>

using std::fstream;
using std::stringstream;

class jsoncfg{
    fstream file_;
    json_object *cfg;
public:
    
    class CfgException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "jsoncfg";
        }
    };
    
    jsoncfg(string const & f):
        file_(f)
    {
        stringstream ss; ss << file_.rdbuf();
        cfg = json_tokener_parse(ss.str().c_str());
    }
    
    ~jsoncfg(){
        json_object_put(cfg);
        file_.close();
    }
    
    string GetString(string const & key)         //throwing
    {
        json_object *obj;
        if(!json_object_object_get_ex(cfg, key.c_str(), &obj))
            throw CfgException("key not found: ", key);
        return json_object_get_string(obj);
    }
    
    s64 GetInt(string const & key)              //throwing
    {
        json_object *obj;
        if(!json_object_object_get_ex(cfg, key.c_str(), &obj))
            throw CfgException("key not found: ", key);
        errno = 0;
        s64 val = json_object_get_int64(obj);
        if(errno)
            throw CfgException("not int at key ", key);
        
        return val;
    }
    
    string GetString(string const & key, string  const & def)    //not throwing
    {
        json_object *obj;
        if(!json_object_object_get_ex(cfg, key.c_str(), &obj)){
            WARN << "jsoncfg: no config " << key << ", using " << def;
            return def;
        }
        return json_object_get_string(obj);
    }
    
    s64 GetInt(string const & key, s64 def)             //not throwing
    {
        json_object *obj;
        if(!json_object_object_get_ex(cfg, key.c_str(), &obj)){
            WARN << "jsoncfg: no config " << key << ", using " << def;
            return def;
        }
        errno = 0;
        s64 val = json_object_get_int64(obj);
        if(errno){
            WARN << "jsoncfg: not an int " << key << ", using " << def;
            return def;
        }
        return val;
    }
    
    void SetString(string const & key, string const & val)      //throwing
    {
        json_object_object_add(cfg, key.c_str(), json_object_new_string(val.c_str()));
    }
    
    void SetInt(string const & key, s64 val)            //throwing
    {
        json_object_object_add(cfg, key.c_str(), json_object_new_int64(val));
    }
    
    void commit(){
        const char* json = json_object_to_json_string(cfg);
        file_ << json;
    }
};
