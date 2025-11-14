/**
 * @file ezetypes.h
 * @brief main types used by eZeSpot
 * @details unsigned and signed types with fixed number of bits
 * @author Alex Ivanov
 *
 */

#pragma once
#include "types.h"

#include <map>
using std::map;

//------------------------------------------------------------------------------
// URL class & utilities
class url{
public:
    class URLException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "url";
        }
    };
    
    enum flags{
        noport = 1, /*do not check port*/
        noqueries = 2 /*do not parse queries*/
    };
    
private:
    string data;
    u16 port_;
    u16 proto_pos, proto_len;
    u16 host_pos, host_len;
    u16 port_pos, port_len;
    u16 target_pos, target_len;
    u16 query_pos,query_len;
    
    map<string,string> params;
    bool valid_;
    
    enum{
        uri_max_size = 32768
    };
    enum{
        stage_proto,
        stage_host,
        stage_port,
        stage_target,
        stage_query1,
        stage_query2
    };
    enum{
        err_proto,
        err_host,
        err_port
    };
    
    //--------------------------------------------------------------------------
    //conversions
    const char DEC2HEX[16 + 1] = "0123456789ABCDEF";
    inline bool escape(char c){
        if ( isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~' )
            return false;
        return true;
    }
    
    const u8 HEX2DEC[256] = {
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
          0,   1,   2,   3,   4,   5,   6,   7,   8,   9, 255, 255, 255, 255, 255, 255,
        255,  10,  11,  12,  13,  14,  15, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255,  10,  11,  12,  13,  14,  15, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    };
    
    ezeres getport(u8 flags){
        if ((flags & noport) == 0){
            if(port_len == 0){
                if((proto_len == 0) || (proto() == "http")) port_ = 80;
                else if(proto() == "https") port_ = 443;
                else if(proto() == "ftp") port_ = 21;
                else
                    return -err_port;
                return EZE_OK;
            }
            try{
                port_ = stoul(data.substr(port_pos,port_len));
                return EZE_OK;
            }catch(...){
                return -err_port;
            }
        }else{
            port_ = 80;
            return EZE_OK;
        }
    }
    
public:
    url(){
        proto_pos = proto_len = 0;
        host_pos = host_len = 0;
        port_pos = port_len = 0;
        target_pos = target_len = 0;
        query_pos = query_len = 0;
    }
    
    url(string s, u8 flags = 0):data(s){
        proto_pos = proto_len = 0;
        host_pos = host_len = 0;
        port_pos = port_len = 0;
        target_pos = target_len = 0;
        query_pos = query_len = 0;
        
        if (parse(flags) == EZE_OK)
            valid_ =true;
        else
            valid_ = false;
    }
    
    bool valid(){return valid_;}
    
    //--------------------------------------------------------------------------
    //conversions
    string encode(string& val){
        string res; res.reserve(val.size()*3);
        for( char c : val ){
            if(escape(c)){
                res += '%';
                res += DEC2HEX[c >> 4];
                res += DEC2HEX[c & 0x0f];
            }else{
                res += c;
            }
        }
        return res;
    }
    
    string decode(string val){
        string res; res.reserve(val.size());
        for( u32 i=0; i<val.size(); i++ ){
            if(val[i] == '%'){
                char v0 = HEX2DEC[(u32)val[++i]];
                char v1 = HEX2DEC[(u32)val[++i]];
                if(v0 > 15 || v1 > 15)
                    throw URLException("decoding : %", val[i-2], val[i-1]);
                res += (v0 << 4) + v1; 
            }else
                res+= val[i];
        }
        return res;
    }
    
    bool inc_pos_(u16& pos){
        if(pos >= data.size()-1)
            return true;
        pos++;
        return false;
    }
    
    //--------------------------------------------------------------------------
    //parser
    ezeres parse(u8 flags = 0){
        u16 pos=0; u8 stage = stage_proto;
        u16 cnt=0;
        u16 key_pos, key_len, val_pos;
        while((pos < uri_max_size) && data[pos]){
            switch(stage){
                //--------------------------------------------------------------
                //PROTO
                case stage_proto:
                    //search for :// or / or end of the string
                    if(data[pos] == ':'){
                        if(inc_pos_(pos))
                            return -err_proto;
                        
                        if(data[pos] == '/'){
                            if(inc_pos_(pos))
                                return -err_proto;
                            
                            if(data[pos] == '/'){
                                //we have proto
                                proto_len = cnt;
                                cnt = 0;
                                pos++;
                                host_pos = pos;
                                stage = stage_host;
                            }else{
                                //error
                                return -err_proto;
                            }
                        }else{
                            //it must be port, before it was a host
                            port_pos = pos;
                            host_len = cnt;
                            cnt = 0;
                            stage = stage_port;
                        }
                    }else if(data[pos] == '/'){
                        //no proto, no port - this was a host
                        host_len = cnt;
                        cnt = 0;
                        pos++;
                        target_pos = pos;
                        stage = stage_target;
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            //we have only host
                            host_len = cnt;
                            return getport(flags);
                        }
                    }
                    break;
                    
                //--------------------------------------------------------------
                //HOST
                case stage_host:
                    //search for : or /
                    if(data[pos] == ':'){
                        host_len = cnt;
                        cnt = 0;
                        pos++;
                        port_pos = pos;
                        stage = stage_port;
                    }else if(data[pos] == '/'){
                        host_len = cnt;
                        cnt = 0;
                        pos++;
                        target_pos = pos;
                        stage = stage_target;
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            //we have only host and proto
                            host_len = cnt;
                            return getport(flags);
                        }
                    }
                    break;
                
                //--------------------------------------------------------------
                //port
                case stage_port:
                    //search for /
                    if(data[pos] == '/'){
                        port_len = cnt;
                        cnt = 0;
                        pos++;
                        target_pos = pos;
                        stage = stage_target;
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            //we have host, proto, port
                            port_len = cnt;
                            return getport(flags);
                        }
                    }
                    break;
                
                //--------------------------------------------------------------
                //target
                case stage_target:
                    //search for ?
                    if(data[pos] == '?'){
                        target_len = cnt;
                        cnt = 0;
                        pos++;
                        query_pos = pos;
                        query_len = data.size()-pos;
                        if ((flags & noqueries) == 0){
                            key_pos = pos;
                            stage = stage_query1;
                        }else{
                            return getport(flags);
                        }
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            target_len = cnt;
                            return getport(flags);
                        }
                    }
                    break;
                
                //--------------------------------------------------------------
                //query1
                case stage_query1:
                    //search for ?
                    if(data[pos] == '='){
                        key_len  = cnt;
                        cnt = 0;
                        pos++;
                        val_pos = pos;
                        stage = stage_query2;
                    }else if(data[pos] == '&'){
                        //new key/value
                        params[decode(data.substr(key_pos,cnt))] = string("");
                        cnt = 0;
                        pos++;
                        key_pos = pos;
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            params[decode(data.substr(key_pos,cnt))] = string("");
                            return getport(flags);
                        }
                    }
                    break;
                
                //--------------------------------------------------------------
                //query2
                case stage_query2:
                    //search for &
                    if(data[pos] == '&'){
                        //new key/value
                        params[decode(data.substr(key_pos,key_len))] =
                            decode(data.substr(val_pos,cnt));
                        cnt = 0;
                        pos++;
                        key_pos = pos;
                        stage = stage_query1;
                    }else{
                        cnt++;
                        if(inc_pos_(pos)){
                            //this is the end of the string
                            params[decode(data.substr(key_pos,key_len))] =
                                decode(data.substr(val_pos,cnt));
                            return getport(flags);
                        }
                    }
                    break;
            }
        }
        //check for mandatory fields
        //if( host_len == 0 ) return -err_host;
        //fill default ports
        //if(port_len == 0) def_ports();
        return -err_host;
    }
    
    //--------------------------------------------------------------------------
    //get/set
    string proto(){ return data.substr(proto_pos, proto_len); }
    string host(){ return data.substr(host_pos, host_len); }
    u16 port() { return port_; }
    string portstr() { return data.substr(port_pos, port_len); }
    string target(){ return data.substr(target_pos, target_len); }
    string query(){ return data.substr(query_pos, query_len); }
    string operator [] (string key){ return params[key]; }
    map<string,string>& param(){return params;}
    
    //composing
    void proto(string& s){
        data = s + "://";
    }
    
    void host(string& s){
        data += s;
    }
    
    void port(u16 p){
        data += ":" + to_string(p);
    }
    
    void target(string s){
        data += "/" + s;
    }
    
    void query(string& s){
        data += "?" + s;
    }
    
    enum{
        add_first=1,
        add_last
    };
    
    void addparam(string key, string val = "", u8 flag = 0){
        if(flag == add_first) data += "?";
        data += encode(key);
        if(val.size()!=0)
            data += "=" + encode(val);
        if(flag != add_last) data += "&";
    }
    
    string& str(){
        return data;
    }
};


/*
//// VERIFICATION ////

void dump_url(string s){
    INFO << "\n\n\n";
    INFO << "url: " << s;
    
    url url_(s);
    INFO << "proto: " << url_.proto();
    INFO << "host: " << url_.host();
    INFO << "port: " << url_.port();
    INFO << "target: " << url_.target();
    INFO << "query: " << url_.query();
    for(auto& p: url_.param()){
        INFO << "    param: " << p.first << " " << p.second;
    }
}

string str;
str = "192.168.144.10";
dump_url(str);
str = "ftp://192.168.144.10";
dump_url(str);
str = "ftp://192.168.144.10:2221";
dump_url(str);
str = "192.168.144.10:231/12345";
dump_url(str);
str = "ftp://192.168.144.10:12312/12345";
dump_url(str);
str = "ftp://192.168.144.10/12345?par1=val1&par2";
dump_url(str);
str = "ftp://192.168.144.10/12345?par1=val1&par2=val2&par3=val3";
dump_url(str);
*/