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

//using std::string;

class uci{
    string base;
    
public:
    
    class UciException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "uci";
        }
    };
    
    uci(string b){ base=b; };
    string GetString(string key)                //throwing
    {
        string res = ExecCmd(string("uci get ") + base + '.' + key);
        if(res.find("Entry not found") != string::npos)
            throw UciException("key not found: ", key);
        size_t len = std::min(res.find('\r'),res.find('\n'));
        return res.substr(0,len);
    };
    s64 GetInt(string key)                      //throwing
    {
        string tmp = GetString(key);
        try{
            return stol(tmp);
        }
        catch(...){ }
        
        throw UciException("not int at key ", key);
    };
    string GetString(string key, string def)    //not throwing
    {
        string res = ExecCmd(string("uci get ") + base + '.' + key);
        if(res.find("Entry not found") != string::npos){
            WARN << "uci: no config " << base << '.' << key << ", using " << def;
            return def;
        }
        size_t len = std::min(res.find('\r'),res.find('\n'));
        return res.substr(0,len);
    };
    s64 GetInt(string key, s64 def)             //not throwing
    {
        string res = ExecCmd(string("uci get ") + base + '.' + key);
        if(res.find("Entry not found") != string::npos){
            WARN << "uci: no config " << base << '.' << key << ", using " << def;
            return def;
        }
        try{
            return stol(res);
        }
        catch(...){
            WARN << "uci key " << key << ": error converting to int " << res << ", using " << def;
            return def;
        }
    };
    void SetString(string key, string val)      //throwing
    {
        ExecCmd(string("uci set ") + base + '.' + key + "='" + val + "'");
    };
    void SetInt(string key, s64 val)            //throwing
    {
        ExecCmd(string("uci set ") + base + '.' + key + "=" + std::to_string(val));
    };
    void commit(){
        ExecCmd("uci commit");
    };
};
